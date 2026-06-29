import argparse
import json
import sys
from pathlib import Path


def fail(message: str, code: int = 2) -> int:
    print(f"ERROR: {message}", file=sys.stderr, flush=True)
    return code


def normalize_backend(value: str) -> str:
    key = value.strip().lower().replace("_", " ").replace("-", " ")
    if key in {"auto", ""}:
        return "auto"
    if key in {"pytorch", "torch", "pt", "python", "cpp"}:
        return "PyTorch"
    if key in {"onnx runtime", "onnx", "ort"}:
        return "ONNX Runtime"
    if key in {"tensorrt", "tensor rt", "engine"}:
        return "TensorRT"
    raise ValueError(f"unsupported backend: {value}")


def resolve_model(raw_model: str, requested_backend: str) -> tuple[Path, str]:
    model = Path(raw_model).expanduser().resolve()
    if not model.exists():
        raise FileNotFoundError(f"model file does not exist: {model}")

    if model.suffix.lower() == ".json":
        metadata = json.loads(model.read_text(encoding="utf-8"))
        backend = normalize_backend(metadata.get("backend", requested_backend))
        value = metadata.get("exported_model") or metadata.get("weights") or metadata.get("source_model")
        if not value:
            raise ValueError(f"model manifest does not contain exported_model/weights/source_model: {model}")
        candidate = Path(value).expanduser()
        if not candidate.is_absolute():
            candidate = (model.parent / candidate).resolve()
        if not candidate.exists():
            raise FileNotFoundError(f"model referenced by manifest does not exist: {candidate}")
        return candidate, infer_backend_from_suffix(candidate, backend)

    return model, infer_backend_from_suffix(model, requested_backend)


def infer_backend_from_suffix(model: Path, requested_backend: str) -> str:
    suffix = model.suffix.lower()
    if suffix == ".pt":
        return "PyTorch"
    if suffix == ".onnx":
        return "ONNX Runtime"
    if suffix == ".engine":
        return "TensorRT"
    if suffix == ".tlq":
        raise ValueError(".tlq is not a real inference model. Export PyTorch, ONNX Runtime, or TensorRT first.")
    if requested_backend != "auto":
        return requested_backend
    raise ValueError(f"cannot infer backend from model suffix: {model}")


def detections_from_ultralytics_results(model, results):
    names = getattr(model, "names", {}) or {}
    detections = []
    if not results:
        return detections
    boxes = getattr(results[0], "boxes", None)
    if boxes is None:
        return detections
    for box in boxes:
        xyxy = box.xyxy[0].tolist()
        cls_index = int(box.cls[0].item())
        score = float(box.conf[0].item())
        label = names.get(cls_index, str(cls_index))
        x1, y1, x2, y2 = xyxy
        detections.append(
            {
                "label": label,
                "score": round(score, 4),
                "x": int(round(x1)),
                "y": int(round(y1)),
                "w": int(round(max(0.0, x2 - x1))),
                "h": int(round(max(0.0, y2 - y1))),
            }
        )
    return detections


def run_pytorch(model_path: Path, image: Path, img_size: int, conf: float, iou: float, max_det: int):
    try:
        from ultralytics import YOLO
    except Exception as exc:
        raise RuntimeError(
            "PyTorch backend requires ultralytics. Install it with: python -m pip install ultralytics. "
            f"Original error: {exc}"
        ) from exc

    model = YOLO(str(model_path))
    results = model.predict(
        source=str(image),
        imgsz=img_size,
        conf=conf,
        iou=iou,
        max_det=max_det,
        verbose=False,
    )
    return detections_from_ultralytics_results(model, results)


def run_onnx(model_path: Path, image: Path, img_size: int, conf: float, iou: float, max_det: int):
    try:
        from ultralytics import YOLO
    except Exception as exc:
        raise RuntimeError(
            "ONNX Runtime backend requires ultralytics with onnxruntime installed. "
            "Install with: python -m pip install ultralytics onnxruntime. "
            f"Original error: {exc}"
        ) from exc

    model = YOLO(str(model_path), task="detect")
    results = model.predict(
        source=str(image),
        imgsz=img_size,
        conf=conf,
        iou=iou,
        max_det=max_det,
        verbose=False,
    )
    return detections_from_ultralytics_results(model, results)


def run_tensorrt(model_path: Path, image: Path, img_size: int, conf: float, iou: float, max_det: int):
    try:
        from ultralytics import YOLO
    except Exception as exc:
        raise RuntimeError(
            "TensorRT backend requires ultralytics, TensorRT runtime, NVIDIA GPU, and CUDA. "
            f"Original error: {exc}"
        ) from exc

    model = YOLO(str(model_path), task="detect")
    results = model.predict(
        source=str(image),
        imgsz=img_size,
        conf=conf,
        iou=iou,
        max_det=max_det,
        verbose=False,
    )
    return detections_from_ultralytics_results(model, results)


def main() -> int:
    parser = argparse.ArgumentParser(description="Run traffic-light inference with a real backend")
    parser.add_argument("--model", required=True)
    parser.add_argument("--image", required=True)
    parser.add_argument("--backend", default="auto")
    parser.add_argument("--conf", type=float, default=0.25)
    parser.add_argument("--iou", type=float, default=0.45)
    parser.add_argument("--img-size", type=int, default=960)
    parser.add_argument("--max-det", type=int, default=20)
    args = parser.parse_args()

    image = Path(args.image).expanduser().resolve()
    if not image.exists():
        return fail(f"image file does not exist: {image}")

    try:
        requested_backend = normalize_backend(args.backend)
        model_path, backend = resolve_model(args.model, requested_backend)
    except Exception as exc:
        return fail(str(exc))

    print("inference started", flush=True)
    print(f"backend={backend}", flush=True)
    print(f"model={model_path}", flush=True)
    print(f"image={image}", flush=True)
    print(f"conf={args.conf} iou={args.iou} img_size={args.img_size}", flush=True)

    try:
        if backend == "PyTorch":
            detections = run_pytorch(model_path, image, args.img_size, args.conf, args.iou, args.max_det)
        elif backend == "ONNX Runtime":
            detections = run_onnx(model_path, image, args.img_size, args.conf, args.iou, args.max_det)
        elif backend == "TensorRT":
            detections = run_tensorrt(model_path, image, args.img_size, args.conf, args.iou, args.max_det)
        else:
            return fail(f"unsupported backend: {backend}")
    except Exception as exc:
        return fail(str(exc))

    print(json.dumps({"detections": detections}, ensure_ascii=False), flush=True)
    print(f"inference finished detections={len(detections)}", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
