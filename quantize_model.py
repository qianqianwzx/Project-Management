import argparse
import json
import os
import shutil
import sys
import tempfile
from pathlib import Path


CLASSES = ["red_light", "yellow_light", "green_light"]
IMAGE_SUFFIXES = {".jpg", ".jpeg", ".png", ".bmp", ".webp"}

os.environ.setdefault("YOLO_AUTOINSTALL", "False")


def log(message: str) -> None:
    print(message, flush=True)


def fail(message: str, code: int = 2) -> int:
    print(f"ERROR: {message}", file=sys.stderr, flush=True)
    return code


def normalize_backend(value: str) -> str:
    key = value.strip().lower().replace("_", " ").replace("-", " ")
    if key in {"pytorch", "torch", "pt"}:
        return "PyTorch"
    if key in {"onnx runtime", "onnx", "ort"}:
        return "ONNX Runtime"
    if key in {"tensorrt", "tensor rt", "engine"}:
        return "TensorRT"
    raise ValueError(f"unsupported backend: {value}")


def resolve_source_model(raw_input: str) -> tuple[Path, dict]:
    path = Path(raw_input).expanduser().resolve()
    if not path.exists():
        raise FileNotFoundError(f"input model does not exist: {path}")

    metadata = {}
    if path.suffix.lower() == ".json":
        metadata = json.loads(path.read_text(encoding="utf-8"))
        for key in ("weights", "model_path", "exported_model", "source_model"):
            value = metadata.get(key)
            if not value:
                continue
            candidate = Path(value).expanduser()
            if not candidate.is_absolute():
                candidate = (path.parent / candidate).resolve()
            if candidate.exists() and candidate.suffix.lower() == ".pt":
                return candidate, metadata
        sibling = path.with_suffix(".pt")
        if sibling.exists():
            return sibling, metadata
        raise ValueError(f"metadata does not point to a usable .pt model: {path}")

    if path.suffix.lower() == ".pt":
        return path, metadata

    raise ValueError("quantization/export input must be a YOLO .pt model or best_model.json")


def require_ultralytics():
    try:
        from ultralytics import YOLO
    except Exception as exc:
        raise RuntimeError(
            "Could not import ultralytics. Install it with: python -m pip install ultralytics. "
            f"Original error: {exc}"
        ) from exc
    return YOLO


def normalize_method(value: str) -> str:
    key = value.strip().lower().replace("_", " ").replace("-", " ")
    if "qat" in key or "感知" in key:
        return "QAT"
    if "dynamic" in key or "动态" in key:
        return "PTQ Dynamic"
    if "post training" in key or "posttraining" in key or "训练后" in key:
        return "PTQ Static"
    return "PTQ Static"


def require_qat_supported() -> None:
    raise RuntimeError(
        "量化感知训练需要在训练阶段插入 fake-quant/observer 并重新训练模型。"
        "当前项目使用的 Ultralytics YOLO 8.4.41 未提供可直接用于 YOLO 检测模型的真实 QAT 管线，"
        "因此这里不能伪造一个 QAT 结果。请使用“训练后量化”，或后续接入真正的 QAT 训练实现。"
    )


def export_onnx(source_model: Path, output: Path, img_size: int) -> Path:
    try:
        import onnx  # noqa: F401
    except Exception as exc:
        raise RuntimeError(
            "ONNX export requires the onnx package. Install with: "
            "python -m pip install onnx onnxruntime. "
            f"Original error: {exc}"
        ) from exc

    YOLO = require_ultralytics()
    model = YOLO(str(source_model))
    log("exporting FP32 ONNX model")
    exported = Path(model.export(format="onnx", imgsz=img_size, dynamic=False, simplify=False, opset=12))
    target = output / "onnx_model.onnx"
    shutil.copy2(exported, target)
    return target


def quantize_onnx_dynamic(onnx_model: Path, output: Path) -> Path:
    try:
        from onnxruntime.quantization import QuantType, quantize_dynamic
    except Exception as exc:
        raise RuntimeError(
            "ONNX dynamic quantization requires onnxruntime. Install with: "
            "python -m pip install onnx onnxruntime. "
            f"Original error: {exc}"
        ) from exc

    target = output / "onnx_model_int8_dynamic.onnx"
    quantize_dynamic(str(onnx_model), str(target), weight_type=QuantType.QInt8)
    return target


def calibration_image_paths(calibration: str, limit: int = 100):
    if not calibration:
        return []
    root = Path(calibration).expanduser().resolve()
    if not root.exists():
        raise FileNotFoundError(f"calibration path does not exist: {root}")
    if root.is_file() and root.suffix.lower() in IMAGE_SUFFIXES:
        return [root]
    return [p for p in root.rglob("*") if p.is_file() and p.suffix.lower() in IMAGE_SUFFIXES][:limit]


def has_calibration_images(path: Path) -> bool:
    if path.is_file():
        return path.suffix.lower() in IMAGE_SUFFIXES
    if not path.is_dir():
        return False
    return any(p.is_file() and p.suffix.lower() in IMAGE_SUFFIXES for p in path.rglob("*"))


def default_calibration_dir(source_model: Path) -> Path | None:
    run_dir = source_model.parent
    candidates = [
        run_dir / "yolo_dataset" / "images" / "train",
        run_dir / "yolo_dataset" / "images" / "val",
        run_dir / "data" / "train" / "images",
        run_dir / "data" / "train",
        run_dir / "data" / "val" / "images",
        run_dir / "data" / "val",
    ]
    for candidate in candidates:
        if has_calibration_images(candidate):
            return candidate.resolve()
    return None


def resolve_calibration(raw_calibration: str, source_model: Path, method: str, backend: str, bits: int) -> str:
    if raw_calibration.strip():
        return str(Path(raw_calibration).expanduser().resolve())
    needs_calibration = (backend == "ONNX Runtime" and method == "PTQ Static") or (backend == "TensorRT" and bits <= 8)
    if not needs_calibration:
        return ""
    detected = default_calibration_dir(source_model)
    if detected:
        log(f"auto calibration={detected}")
        return str(detected)
    return ""


def quantize_onnx_static(onnx_model: Path, output: Path, calibration: str, img_size: int) -> Path:
    try:
        import numpy as np
        from PIL import Image
        import onnxruntime as ort
        from onnxruntime.quantization import CalibrationDataReader, QuantFormat, QuantType, quantize_static
    except Exception as exc:
        raise RuntimeError(
            "ONNX static INT8 quantization requires numpy, Pillow, onnx and onnxruntime. "
            "Install with: python -m pip install onnx onnxruntime pillow numpy. "
            f"Original error: {exc}"
        ) from exc

    image_paths = calibration_image_paths(calibration)
    if not image_paths:
        raise RuntimeError(
            "ONNX Runtime 静态 INT8 量化需要校准图片目录。请选择“校准数据”，"
            "或使用由本项目训练生成且包含 yolo_dataset/images/train 的模型目录。"
        )

    session = ort.InferenceSession(str(onnx_model), providers=["CPUExecutionProvider"])
    input_name = session.get_inputs()[0].name

    class YoloCalibrationReader(CalibrationDataReader):
        def __init__(self):
            self.items = iter(image_paths)

        def get_next(self):
            try:
                path = next(self.items)
            except StopIteration:
                return None
            image = Image.open(path).convert("RGB").resize((img_size, img_size))
            array = np.asarray(image, dtype=np.float32) / 255.0
            array = np.transpose(array, (2, 0, 1))[None, ...]
            return {input_name: array}

    target = output / "onnx_model_int8_static.onnx"
    quantize_static(
        str(onnx_model),
        str(target),
        YoloCalibrationReader(),
        quant_format=QuantFormat.QDQ,
        activation_type=QuantType.QUInt8,
        weight_type=QuantType.QInt8,
    )
    return target


def export_pytorch_quantized(source_model: Path, output: Path, method: str) -> Path:
    if method == "QAT":
        require_qat_supported()
    try:
        import torch
    except Exception as exc:
        raise RuntimeError(f"PyTorch quantization requires torch. Original error: {exc}") from exc

    checkpoint = torch.load(source_model, map_location="cpu", weights_only=False)
    model = checkpoint.get("model") if isinstance(checkpoint, dict) else checkpoint
    if model is None:
        raise RuntimeError("Could not locate model object inside .pt checkpoint.")

    model = model.float().cpu().eval()
    quantized = torch.quantization.quantize_dynamic(model, {torch.nn.Linear}, dtype=torch.qint8)
    target = output / "pytorch_dynamic_quantized.pt"
    torch.save(
        {
            "model": quantized,
            "source_model": str(source_model),
            "quantization": method,
            "backend": "PyTorch",
        },
        target,
    )
    return target


def export_tensorrt(source_model: Path, output: Path, method: str, img_size: int, bits: int, calibration: str) -> Path:
    if method == "QAT":
        require_qat_supported()

    YOLO = require_ultralytics()
    model = YOLO(str(source_model))

    try:
        import torch
    except Exception as exc:
        raise RuntimeError(f"TensorRT export requires PyTorch with CUDA support. Original error: {exc}") from exc
    if not torch.cuda.is_available():
        raise RuntimeError(
            "TensorRT 导出需要 NVIDIA 显卡、CUDA 和支持 CUDA 的 PyTorch。"
            "当前环境 torch.cuda.is_available()=False，所以不能生成真实 .engine。"
            "这台电脑请使用 ONNX Runtime 后端；如必须用 TensorRT，请在 NVIDIA/CUDA 环境运行。"
        )

    kwargs = {"format": "engine", "imgsz": img_size, "dynamic": False}
    if bits <= 8:
        if method == "PTQ Dynamic":
            raise RuntimeError("TensorRT INT8 uses calibration data; choose PTQ Static and provide calibration images.")
        if not calibration:
            raise RuntimeError(
                "TensorRT INT8 导出需要校准图片目录。请选择“校准数据”，"
                "或使用由本项目训练生成且包含 yolo_dataset/images/train 的模型目录。"
            )
        kwargs.update({"int8": True, "data": str(Path(calibration).expanduser().resolve())})
    else:
        kwargs.update({"half": bits <= 16})

    log("exporting real TensorRT engine")
    exported = Path(model.export(**kwargs))
    target = output / "tensorrt_model.engine"
    shutil.copy2(exported, target)
    return target


def main() -> int:
    parser = argparse.ArgumentParser(description="Export a trained YOLO traffic-light model for a real inference backend")
    parser.add_argument("--input", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--calibration", default="")
    parser.add_argument("--method", default="PTQ Static")
    parser.add_argument("--backend", default="ONNX Runtime")
    parser.add_argument("--bits", type=int, default=8)
    parser.add_argument("--img-size", type=int, default=960)
    args = parser.parse_args()

    try:
        backend = normalize_backend(args.backend)
        method = normalize_method(args.method)
        source_model, source_metadata = resolve_source_model(args.input)
        calibration = resolve_calibration(args.calibration, source_model, method, backend, args.bits)
    except Exception as exc:
        return fail(str(exc))

    output = Path(args.output).expanduser().resolve()
    output.mkdir(parents=True, exist_ok=True)

    log("model export started")
    log(f"input={source_model}")
    log(f"backend={backend}")
    log(f"method={method}")
    log(f"bits={args.bits}")
    if calibration:
        log(f"calibration={calibration}")

    try:
        if method == "QAT":
            require_qat_supported()

        if backend == "PyTorch":
            exported_model = export_pytorch_quantized(source_model, output, method)
        elif backend == "ONNX Runtime":
            onnx_model = export_onnx(source_model, output, args.img_size)
            if method == "PTQ Dynamic":
                log("running real ONNX Runtime dynamic INT8 quantization")
                exported_model = quantize_onnx_dynamic(onnx_model, output)
            elif method == "PTQ Static":
                log("running real ONNX Runtime static INT8 quantization")
                exported_model = quantize_onnx_static(onnx_model, output, calibration, args.img_size)
            else:
                require_qat_supported()
        elif backend == "TensorRT":
            exported_model = export_tensorrt(source_model, output, method, args.img_size, args.bits, calibration)
        else:
            raise RuntimeError(f"unsupported backend: {backend}")
    except Exception as exc:
        return fail(str(exc))

    manifest = {
        "task": "traffic_light_detection",
        "format": "real-backend-export",
        "backend": backend,
        "method": method,
        "bits": args.bits,
        "quantized": method in {"PTQ Dynamic", "PTQ Static"},
        "source_model": str(source_model),
        "exported_model": str(exported_model),
        "classes": source_metadata.get("classes", CLASSES),
        "img_size": args.img_size,
        "note": "This file references a real backend model. It is not a threshold-demo model.",
    }
    manifest_path = output / "exported_model.json"
    manifest_path.write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    log(f"model export finished model={exported_model}")
    log(f"manifest={manifest_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
