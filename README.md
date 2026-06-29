# Traffic Light Studio

Qt/C++ desktop GUI for traffic-light detection coursework tasks: annotation, training, quantization, and inference.

## Build

This project is configured for Qt Widgets with CMake.

In Qt Creator, open `CMakeLists.txt`, select the Qt 6 MinGW kit, configure, then build `TrafficLightStudio`.

Command-line build on this machine:

```powershell
$env:PATH='C:\Qt\Tools\mingw1310_64\bin;C:\Qt\6.8.3\mingw_64\bin;' + $env:PATH
& 'C:\Qt\Tools\CMake_64\bin\cmake.exe' -S . -B build\Desktop_Qt_6_8_3_MinGW_64_bit-Debug -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/mingw_64 -G 'MinGW Makefiles'
& 'C:\Qt\Tools\CMake_64\bin\cmake.exe' --build build\Desktop_Qt_6_8_3_MinGW_64_bit-Debug
```

Executable:

```text
build\Desktop_Qt_6_8_3_MinGW_64_bit-Debug\TrafficLightStudio.exe
```

## Features

- Annotation tool: load image dataset, create/delete/move boxes, change classes, save YOLO-format labels.
- Training GUI: choose train/validation dataset, set epochs/batch/image size/lr, start Python training with real-time logs, show metrics and model path.
- Quantization GUI: set quantization method/backend/bits/calibration data, call Python quantization script, show progress, generate quantized model file.
- Inference GUI: load quantized model in C++ and run simple color-threshold traffic-light inference, or call Python inference script, then render result boxes and a result table.

## Dataset Layout

Recommended layout:

```text
dataset/
  images/
    0001.jpg
  labels/
    0001.txt
```

Labels are saved as YOLO normalized `class x_center y_center width height`.

Class order:

```text
0 red_light
1 yellow_light
2 green_light
3 traffic_light
4 all_off
```

## Python Backend

Demo scripts are in `scripts/`:

- `train_model.py`
- `quantize_model.py`
- `infer_model.py`

The GUI calls them with `QProcess`, so stdout/stderr is displayed in real time.

On this machine, `python` and `py` were not available from the current shell. In the GUI, set `Python` to the full interpreter path, for example:

```text
C:\Users\dell\AppData\Local\Programs\Python\Python312\python.exe
```

The demo scripts are intentionally lightweight. Replace their internal logic with real YOLO/ONNX/TensorRT/PyTorch training, quantization, and inference code while keeping the CLI arguments stable.
