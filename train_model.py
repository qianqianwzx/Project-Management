import argparse
import csv
import hashlib
import json
import math
import os
import shutil
import sys
from collections import deque
from pathlib import Path


CLASSES = ["red_light", "yellow_light", "green_light"]
IMAGE_SUFFIXES = {".jpg", ".jpeg", ".png", ".bmp", ".webp"}

# Qt QTextEdit does not render ANSI color/progress control sequences cleanly.
os.environ.setdefault("NO_COLOR", "1")
os.environ.setdefault("YOLO_VERBOSE", "False")
os.environ.setdefault("ULTRALYTICS_DISABLE_PROGRESS", "1")
os.environ.setdefault("TQDM_DISABLE", "1")
os.environ.setdefault("PYTHONUTF8", "1")


def log(message: str) -> None:
    print(message, flush=True)


def fail(message: str, code: int = 2) -> int:
    print(f"ERROR: {message}", file=sys.stderr, flush=True)
    return code


def image_files(directory: Path):
    if not directory.exists():
        return []
    return sorted(p for p in directory.iterdir() if p.is_file() and p.suffix.lower() in IMAGE_SUFFIXES)


def label_files(directory: Path):
    if not directory.exists():
        return []
    return sorted(p for p in directory.iterdir() if p.is_file() and p.suffix.lower() == ".txt")


def has_labeled_images(image_dir: Path, label_dir: Path) -> bool:
    if not image_dir.exists() or not label_dir.exists():
        return False
    image_stems = {p.stem for p in image_files(image_dir)}
    return any(label.stem in image_stems for label in label_files(label_dir))


def resolve_split(raw_path: str, split_name: str):
    """Return (image_dir, label_dir) for common layouts produced by this app."""
    if not raw_path:
        return None

    path = Path(raw_path).expanduser().resolve()
    if not path.exists():
        raise FileNotFoundError(f"{split_name} path does not exist: {path}")

    # If the GUI points at the top-level data/labels directory but data/train exists,
    # prefer the train split because that is the real training set layout in this app.
    if split_name == "train" and path.name.lower() == "labels":
        sibling_train = path.parent / "train"
        if has_labeled_images(sibling_train, sibling_train / "labels"):
            log(f"train path points to root labels; using sibling split: {sibling_train}")
            return sibling_train, sibling_train / "labels"

    if path.name.lower() == "labels":
        image_dir = path.parent
        label_dir = path
        if has_labeled_images(image_dir, label_dir):
            return image_dir, label_dir

    if (path / "labels").is_dir() and has_labeled_images(path, path / "labels"):
        return path, path / "labels"

    if path.name.lower() == "images":
        label_dir = path.parent / "labels"
        if has_labeled_images(path, label_dir):
            return path, label_dir

    nested_split = path / split_name
    if nested_split.is_dir():
        resolved = resolve_split(str(nested_split), split_name)
        if resolved:
            return resolved

    raise ValueError(
        f"Could not resolve {split_name} data from {path}. "
        "Expected an image directory with a labels subdirectory, a labels directory, "
        "or a dataset root containing train/val splits."
    )


def infer_val_split(train_image_dir: Path, train_label_dir: Path):
    candidates = []
    if train_image_dir.name.lower() == "train":
        candidates.append(train_image_dir.parent / "val")
    if train_label_dir.name.lower() == "labels" and train_label_dir.parent.name.lower() == "train":
        candidates.append(train_label_dir.parent.parent / "val")

    for candidate in candidates:
        try:
            resolved = resolve_split(str(candidate), "val")
        except (FileNotFoundError, ValueError):
            continue
        if resolved:
            return resolved
    return None


def link_or_copy(src: Path, dst: Path) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    if dst.exists():
        return
    try:
        os.link(src, dst)
    except OSError:
        shutil.copy2(src, dst)


def collect_labeled_pairs(image_dir: Path, label_dir: Path):
    pairs = []
    for image in image_files(image_dir):
        label = label_dir / f"{image.stem}.txt"
        if label.exists():
            pairs.append((image, label))
    return pairs


def image_looks_readable(path: Path) -> bool:
    if path.stat().st_size <= 0:
        return False
    try:
        from PIL import Image
        with Image.open(path) as image:
            image.verify()
        return True
    except ImportError:
        return True
    except Exception:
        return False


def parse_yolo_box(parts):
    if len(parts) != 5:
        return None
    try:
        cls = int(parts[0])
        xc, yc, ww, hh = (float(value) for value in parts[1:])
    except Exception:
        return None

    if cls not in {0, 1, 2}:
        return None
    if not all(math.isfinite(value) for value in (xc, yc, ww, hh)):
        return None
    if not (0.0 <= xc <= 1.0 and 0.0 <= yc <= 1.0):
        return None
    if not (0.0 < ww <= 1.0 and 0.0 < hh <= 1.0):
        return None

    left = xc - ww / 2.0
    right = xc + ww / 2.0
    top = yc - hh / 2.0
    bottom = yc + hh / 2.0
    if right <= 0.0 or bottom <= 0.0 or left >= 1.0 or top >= 1.0:
        return None

    return cls, xc, yc, ww, hh


def box_to_line(box) -> str:
    cls, xc, yc, ww, hh = box
    return f"{cls} {xc:.6f} {yc:.6f} {ww:.6f} {hh:.6f}"


def color_hit(cls: int, r: int, g: int, b: int) -> bool:
    if cls == 0:
        return r >= 120 and r - g >= 35 and r - b >= 35
    if cls == 1:
        return r >= 130 and g >= 95 and b <= 150 and r - b >= 35 and g - b >= 25
    if cls == 2:
        return g >= 95 and g - r >= 25 and g - b >= 20
    return False


def largest_component(mask, width: int, height: int):
    visited = set()
    best = None

    for start in mask:
        if start in visited:
            continue
        queue = deque([start])
        visited.add(start)
        count = 0
        min_x = max_x = start[0]
        min_y = max_y = start[1]

        while queue:
            x, y = queue.popleft()
            count += 1
            min_x = min(min_x, x)
            max_x = max(max_x, x)
            min_y = min(min_y, y)
            max_y = max(max_y, y)
            for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                point = (nx, ny)
                if nx < 0 or ny < 0 or nx >= width or ny >= height or point in visited or point not in mask:
                    continue
                visited.add(point)
                queue.append(point)

        if best is None or count > best["count"]:
            best = {"count": count, "bbox": (min_x, min_y, max_x, max_y)}

    return best


def refine_box_with_image(box, image):
    """Use red/yellow/green pixels inside a label to correct oversized or mislabeled boxes."""
    cls, xc, yc, ww, hh = box
    image_w, image_h = image.size
    left = max(0, int(round((xc - ww / 2.0) * image_w)))
    top = max(0, int(round((yc - hh / 2.0) * image_h)))
    right = min(image_w, int(round((xc + ww / 2.0) * image_w)))
    bottom = min(image_h, int(round((yc + hh / 2.0) * image_h)))
    if right - left < 4 or bottom - top < 4:
        return None, "too_small"

    crop = image.crop((left, top, right, bottom)).convert("RGB")
    crop_w, crop_h = crop.size
    area_ratio = ww * hh
    oversized = ww > 0.18 or hh > 0.28 or area_ratio > 0.035
    masks = []

    pixels = crop.load()
    for candidate_cls in range(len(CLASSES)):
        mask = set()
        for y in range(crop_h):
            for x in range(crop_w):
                if color_hit(candidate_cls, *pixels[x, y]):
                    mask.add((x, y))
        component = largest_component(mask, crop_w, crop_h) if mask else None
        if component:
            masks.append((candidate_cls, component))

    if not masks:
        return (box if not oversized else None), ("no_color" if oversized else "kept_without_color")

    best_cls, best_component = max(masks, key=lambda item: item[1]["count"])
    min_pixels = max(8, int((right - left) * (bottom - top) * 0.0004))
    if best_component["count"] < min_pixels:
        return (box if not oversized else None), ("weak_color" if oversized else "kept_weak_color")

    min_x, min_y, max_x, max_y = best_component["bbox"]
    pad = max(3, round(max(max_x - min_x + 1, max_y - min_y + 1) * 0.22))
    refined_left = max(0, left + min_x - pad)
    refined_top = max(0, top + min_y - pad)
    refined_right = min(image_w, left + max_x + 1 + pad)
    refined_bottom = min(image_h, top + max_y + 1 + pad)
    refined_w = refined_right - refined_left
    refined_h = refined_bottom - refined_top
    if refined_w < 4 or refined_h < 4:
        return None, "refined_too_small"

    refined = (
        best_cls,
        (refined_left + refined_w / 2.0) / image_w,
        (refined_top + refined_h / 2.0) / image_h,
        refined_w / image_w,
        refined_h / image_h,
    )

    changed_class = best_cls != cls
    changed_box = oversized or refined[3] < ww * 0.75 or refined[4] < hh * 0.75
    reason = "refined_and_relabelled" if changed_class and changed_box else "relabelled" if changed_class else "refined" if changed_box else "kept"
    return refined, reason


def remap_label_file(src: Path, dst: Path, image_path: Path):
    kept_lines = []
    dropped = 0
    refined = 0
    relabelled = 0

    image = None
    try:
        from PIL import Image
        image = Image.open(image_path).convert("RGB")
    except Exception:
        image = None

    for raw in src.read_text(encoding="utf-8", errors="ignore").splitlines():
        line = raw.strip()
        if not line:
            continue
        parsed = parse_yolo_box(line.split())
        if parsed is None:
            dropped += 1
            continue
        if image is not None:
            corrected, reason = refine_box_with_image(parsed, image)
            if corrected is None:
                dropped += 1
                continue
            if "refined" in reason:
                refined += 1
            if "relabelled" in reason:
                relabelled += 1
            parsed = corrected
        kept_lines.append(box_to_line(parsed))

    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_text(("\n".join(kept_lines) + "\n") if kept_lines else "", encoding="utf-8")
    return len(kept_lines), dropped, refined, relabelled


def split_train_val_pairs(pairs, ratio: float = 0.15):
    total = len(pairs)
    if total < 10:
        return pairs, []

    target_val = max(1, round(total * ratio))
    target_val = min(target_val, max(1, total - 1))
    ranked = sorted(
        pairs,
        key=lambda pair: hashlib.sha1(pair[0].stem.encode("utf-8")).hexdigest(),
    )
    val_pairs = ranked[:target_val]
    val_stems = {image.stem for image, _ in val_pairs}
    train_pairs = [pair for pair in pairs if pair[0].stem not in val_stems]
    if not train_pairs or not val_pairs:
        return pairs, []
    return train_pairs, val_pairs


def prepare_split(pairs, prepared_root: Path, split_name: str):
    dst_images = prepared_root / "images" / split_name
    dst_labels = prepared_root / "labels" / split_name
    count = 0
    total_boxes = 0
    dropped_boxes = 0
    refined_boxes = 0
    relabelled_boxes = 0
    skipped_bad_images = 0
    skipped_empty_labels = 0

    for image, label in pairs:
        if not image_looks_readable(image):
            skipped_bad_images += 1
            continue
        dst_label = dst_labels / label.name
        kept, dropped, refined, relabelled = remap_label_file(label, dst_label, image)
        dropped_boxes += dropped
        refined_boxes += refined
        relabelled_boxes += relabelled
        total_boxes += kept
        if kept == 0:
            skipped_empty_labels += 1
            if dst_label.exists():
                dst_label.unlink()
            continue
        link_or_copy(image, dst_images / image.name)
        count += 1

    return {
        "images": count,
        "boxes": total_boxes,
        "dropped_boxes": dropped_boxes,
        "refined_boxes": refined_boxes,
        "relabelled_boxes": relabelled_boxes,
        "skipped_bad_images": skipped_bad_images,
        "skipped_empty_labels": skipped_empty_labels,
    }


def write_dataset_yaml(path: Path, prepared_root: Path) -> None:
    lines = [
        f"path: {prepared_root.as_posix()}",
        "train: images/train",
        "val: images/val",
        "names:",
    ]
    lines.extend(f"  {index}: {name}" for index, name in enumerate(CLASSES))
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def scalar(value, default=0.0) -> float:
    try:
        if hasattr(value, "item"):
            return float(value.item())
        return float(value)
    except Exception:
        return default


def extract_metrics(metrics_obj) -> dict:
    box = getattr(metrics_obj, "box", None)
    results = getattr(metrics_obj, "results_dict", {}) or {}

    precision = scalar(getattr(box, "mp", results.get("metrics/precision(B)", 0.0)))
    recall = scalar(getattr(box, "mr", results.get("metrics/recall(B)", 0.0)))
    map50 = scalar(getattr(box, "map50", results.get("metrics/mAP50(B)", 0.0)))
    loss = scalar(
        results.get("val/box_loss", results.get("train/box_loss", results.get("loss", 0.0)))
    )

    return {
        "precision": round(precision, 4),
        "recall": round(recall, 4),
        "mAP50": round(map50, 4),
        "loss": round(loss, 4),
    }


def enrich_metrics_from_results_csv(metrics: dict, results_csv: Path) -> dict:
    if not results_csv.exists():
        return metrics

    try:
        with results_csv.open("r", encoding="utf-8", newline="") as file:
            rows = list(csv.DictReader(file))
    except Exception:
        return metrics
    if not rows:
        return metrics

    last = rows[-1]

    def read_number(name: str):
        value = last.get(name, "")
        try:
            return float(str(value).strip())
        except Exception:
            return None

    val_losses = [
        read_number("val/box_loss"),
        read_number("val/cls_loss"),
        read_number("val/dfl_loss"),
    ]
    available_losses = [value for value in val_losses if value is not None]
    if available_losses:
        metrics["loss"] = round(sum(available_losses), 4)
        metrics["box_loss"] = round(available_losses[0], 4)

    precision = read_number("metrics/precision(B)")
    recall = read_number("metrics/recall(B)")
    map50 = read_number("metrics/mAP50(B)")
    if precision is not None:
        metrics["precision"] = round(precision, 4)
    if recall is not None:
        metrics["recall"] = round(recall, 4)
    if map50 is not None:
        metrics["mAP50"] = round(map50, 4)
    return metrics


def detect_training_device():
    try:
        import torch
    except Exception:
        return "cpu", False, "cpu"

    if torch.cuda.is_available():
        name = torch.cuda.get_device_name(0)
        return 0, True, name

    mps_backend = getattr(getattr(torch, "backends", None), "mps", None)
    if mps_backend and mps_backend.is_available():
        return "mps", False, "mps"

    return "cpu", False, "cpu"


def suggest_workers(device) -> int:
    cpu_count = os.cpu_count() or 4
    if device == "cpu":
        return max(1, min(4, cpu_count // 2 or 1))
    return max(2, min(8, cpu_count - 1))


def suggest_cache_mode(pairs, device):
    total_bytes = sum(image.stat().st_size for image, _ in pairs)
    if total_bytes <= 512 * 1024 * 1024:
        return True
    if device != "cpu" and total_bytes <= 2 * 1024 * 1024 * 1024:
        return "disk"
    return False


def suggest_patience(epochs: int) -> int:
    if epochs <= 10:
        return epochs
    return max(8, min(20, epochs // 3))


def suggest_close_mosaic(epochs: int) -> int:
    return max(3, min(10, epochs // 4 or 3))


def add_progress_callbacks(model, epochs: int) -> None:
    last_finished_epoch = {"value": -1}

    def on_train_epoch_start(trainer):
        epoch = int(getattr(trainer, "epoch", 0)) + 1
        log(f"epoch {epoch}/{epochs} started")

    def on_fit_epoch_end(trainer):
        epoch = int(getattr(trainer, "epoch", 0)) + 1
        if last_finished_epoch["value"] == epoch:
            return
        last_finished_epoch["value"] = epoch
        metrics = getattr(trainer, "metrics", {}) or {}
        precision = scalar(metrics.get("metrics/precision(B)", 0.0))
        recall = scalar(metrics.get("metrics/recall(B)", 0.0))
        map50 = scalar(metrics.get("metrics/mAP50(B)", 0.0))
        log(f"epoch {epoch}/{epochs} finished precision={precision:.4f} recall={recall:.4f} mAP50={map50:.4f}")

    model.add_callback("on_train_epoch_start", on_train_epoch_start)
    model.add_callback("on_fit_epoch_end", on_fit_epoch_end)


def main() -> int:
    parser = argparse.ArgumentParser(description="Train a YOLO detector for traffic-light detection")
    parser.add_argument("--train", default="")
    parser.add_argument("--val", default="")
    parser.add_argument("--epochs", type=int, default=20)
    parser.add_argument("--batch", type=int, default=8)
    parser.add_argument("--img-size", type=int, default=640)
    parser.add_argument("--lr", type=float, default=0.001)
    parser.add_argument("--output", required=True)
    parser.add_argument(
        "--model",
        default="auto",
        help="Model path/name. auto prefers local pretrained weights and falls back to yolov8n.yaml.",
    )
    args = parser.parse_args()

    output = Path(args.output).expanduser().resolve()
    output.mkdir(parents=True, exist_ok=True)
    project_root = Path(__file__).resolve().parents[1]
    device, amp_enabled, device_name = detect_training_device()
    if args.model == "auto":
        preferred_candidates = ("yolov8n.pt", "yolov8s.pt") if device == "cpu" else ("yolov8s.pt", "yolov8n.pt")
        for candidate in preferred_candidates:
            local_pretrained = project_root / candidate
            if local_pretrained.exists():
                args.model = str(local_pretrained)
                log(f"using local pretrained weights: {args.model}")
                break
        else:
            args.model = "yolov8n.yaml"
            log("local pretrained weights not found; using yolov8n.yaml from scratch")

    if sys.version_info < (3, 8):
        return fail(
            "Ultralytics YOLO requires a newer Python on current releases. "
            f"Current Python is {sys.version.split()[0]}. Install Python 3.10/3.11, "
            "install ultralytics, then set the GUI Python path to that python.exe."
        )

    try:
        from ultralytics import YOLO
    except Exception as exc:
        return fail(
            "Could not import ultralytics. Install dependencies with: "
            "python -m pip install ultralytics. "
            f"Original error: {exc}"
        )

    try:
        train_image_dir, train_label_dir = resolve_split(args.train, "train")
    except Exception as exc:
        return fail(str(exc))

    val_split = None
    if args.val:
        try:
            val_split = resolve_split(args.val, "val")
        except Exception as exc:
            log(f"WARNING: validation path is not usable: {exc}")
    else:
        val_split = infer_val_split(train_image_dir, train_label_dir)

    if val_split is None:
        val_image_dir, val_label_dir = None, None
    else:
        val_image_dir, val_label_dir = val_split

    prepared_root = output / "yolo_dataset"
    source_train_pairs = collect_labeled_pairs(train_image_dir, train_label_dir)
    if val_image_dir and val_label_dir:
        train_pairs = source_train_pairs
        val_pairs = collect_labeled_pairs(val_image_dir, val_label_dir)
        val_strategy = "explicit"
    else:
        train_pairs, val_pairs = split_train_val_pairs(source_train_pairs)
        if val_pairs:
            val_strategy = "auto_split"
            log("validation split not provided; reserving 15% of labeled training images for validation")
        else:
            val_strategy = "train_as_val"
            val_pairs = source_train_pairs
            train_pairs = source_train_pairs
            log("validation split not found and dataset is too small to split safely; using train split for validation")

    train_stats = prepare_split(train_pairs, prepared_root, "train")
    val_stats = prepare_split(val_pairs, prepared_root, "val")
    if train_stats["images"] == 0:
        return fail(
            "no usable training labels remained after filtering to red/yellow/green classes. "
            "Remove traffic_light/all_off-only labels or relabel the dataset."
        )
    if val_stats["images"] == 0:
        return fail(
            "no usable validation labels remained after filtering to red/yellow/green classes. "
            "Remove traffic_light/all_off-only labels or relabel the dataset."
        )

    dataset_yaml = output / "dataset.yaml"
    write_dataset_yaml(dataset_yaml, prepared_root)
    workers = suggest_workers(device)
    cache_mode = suggest_cache_mode(train_pairs, device)
    patience = suggest_patience(args.epochs)
    close_mosaic = suggest_close_mosaic(args.epochs)
    use_cos_lr = args.epochs >= 20

    log("YOLO training started")
    log(f"model={args.model}")
    log(f"device={device} ({device_name}) amp={amp_enabled}")
    log(f"workers={workers} cache={cache_mode} patience={patience} cos_lr={use_cos_lr} close_mosaic={close_mosaic}")
    log(f"train_images={train_image_dir}")
    log(f"train_labels={train_label_dir}")
    if val_image_dir and val_label_dir:
        log(f"val_images={val_image_dir}")
        log(f"val_labels={val_label_dir}")
    else:
        log("val_images=auto-generated from training data")
        log("val_labels=auto-generated from training data")
    log(f"val_strategy={val_strategy}")
    log(f"train_count={train_stats['images']} val_count={val_stats['images']}")
    log(f"train_boxes={train_stats['boxes']} val_boxes={val_stats['boxes']}")
    log(f"dropped_dirty_boxes train={train_stats['dropped_boxes']} val={val_stats['dropped_boxes']}")
    log(f"auto_refined_boxes train={train_stats['refined_boxes']} val={val_stats['refined_boxes']}")
    log(f"auto_relabelled_boxes train={train_stats['relabelled_boxes']} val={val_stats['relabelled_boxes']}")
    log(f"skipped_dirty_images train={train_stats['skipped_bad_images']} val={val_stats['skipped_bad_images']}")
    log(f"skipped_empty_label_images train={train_stats['skipped_empty_labels']} val={val_stats['skipped_empty_labels']}")
    if train_stats["boxes"] > 0:
        refined_ratio = train_stats["refined_boxes"] / train_stats["boxes"]
        relabelled_ratio = train_stats["relabelled_boxes"] / train_stats["boxes"]
        if refined_ratio > 0.20 or relabelled_ratio > 0.10:
            log(
                "WARNING: many labels were automatically corrected. "
                f"refined_ratio={refined_ratio:.2%} relabelled_ratio={relabelled_ratio:.2%}. "
                "Review labels manually for best accuracy."
            )
    log(f"dataset_yaml={dataset_yaml}")

    data_report = {
        "train": train_stats,
        "val": val_stats,
        "warning": "High refined/relabelled counts mean the original dataset labels are noisy.",
    }
    (output / "data_report.json").write_text(json.dumps(data_report, indent=2), encoding="utf-8")

    try:
        model = YOLO(args.model)
    except Exception as exc:
        if args.model.endswith(".pt"):
            fallback_model = args.model[:-3] + ".yaml"
            log(f"WARNING: could not load pretrained weights {args.model}: {exc}")
            log(f"falling back to training from scratch with {fallback_model}")
            model = YOLO(fallback_model)
        else:
            raise
    add_progress_callbacks(model, args.epochs)
    model.train(
        data=str(dataset_yaml),
        epochs=args.epochs,
        batch=args.batch,
        imgsz=args.img_size,
        lr0=args.lr,
        device=device,
        workers=workers,
        cache=cache_mode,
        amp=amp_enabled,
        patience=patience,
        cos_lr=use_cos_lr,
        close_mosaic=close_mosaic,
        deterministic=False,
        project=str(output),
        name="ultralytics",
        exist_ok=True,
        verbose=False,
        plots=False,
    )

    metrics_obj = model.val(
        data=str(dataset_yaml),
        imgsz=args.img_size,
        batch=args.batch,
        device=device,
        workers=workers,
        verbose=False,
        plots=False,
    )
    metrics = extract_metrics(metrics_obj)
    metrics = enrich_metrics_from_results_csv(metrics, output / "ultralytics" / "results.csv")
    (output / "metrics.json").write_text(json.dumps(metrics, indent=2), encoding="utf-8")

    weights_dir = output / "ultralytics" / "weights"
    best_weight = weights_dir / "best.pt"
    last_weight = weights_dir / "last.pt"
    selected_weight = best_weight if best_weight.exists() else last_weight
    if not selected_weight.exists():
        return fail(f"training finished but no YOLO weights were found under {weights_dir}")

    final_model = output / "best_model.pt"
    shutil.copy2(selected_weight, final_model)

    metadata = {
        "task": "traffic_light_detection",
        "format": "ultralytics-yolo",
        "model": args.model,
        "weights": str(final_model),
        "classes": CLASSES,
        "img_size": args.img_size,
        "batch": args.batch,
        "lr": args.lr,
        "device": str(device),
        "device_name": device_name,
        "workers": workers,
        "cache": cache_mode,
        "patience": patience,
        "val_strategy": val_strategy,
        "data_stats": {"train": train_stats, "val": val_stats},
        "filtered_legacy_boxes": {
            "train": train_stats["dropped_boxes"],
            "val": val_stats["dropped_boxes"],
        },
        "metrics": metrics,
    }
    (output / "best_model.json").write_text(json.dumps(metadata, indent=2), encoding="utf-8")
    log(f"YOLO training finished model={final_model}")
    log(f"metrics={json.dumps(metrics, ensure_ascii=False)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
