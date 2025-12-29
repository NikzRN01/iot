# Plant Disease Detection (IoT)

End-to-end project for plant leaf disease classification:

- Build a dataset split from the PlantVillage folder structure
- Train a MobileNetV2-based image classifier in TensorFlow/Keras
- Export the trained model to TensorFlow Lite (`.tflite`)
- Convert the `.tflite` model into C/C++ byte arrays for microcontroller firmware
- Run/bridge inference results to Blynk on ESP32

> Note: There are **two firmware approaches** in this repo:
> 1) **ESP32-CAM on-device inference** (present, but image preprocessing is marked TODO)
> 2) **ESP32 “Blynk bridge”** that reads classification results over Serial (works as-is if another device does inference)


## Repository layout

- [imgspilt.py](imgspilt.py): Splits `PlantVillage/` into `dataset_images/{train,val,test}/`.
- dataset_images/: Train/val/test folders (created by the splitter).
- PlantVillage/: Original class-per-folder dataset input.
- model_training/: Training + export utilities
  - [model_training/train.py](model_training/train.py): Trains a MobileNetV2 transfer-learning classifier and saves `model_saved/my_model.keras`.
  - [model_training/export_tflite.py](model_training/export_tflite.py): Converts the saved Keras model to `model.tflite`.
  - [model_training/convert_tflite_to_h.py](model_training/convert_tflite_to_h.py): Converts `model.tflite` → `model_data.h`.
  - [model_training/convert_tflite_to_cpp.py](model_training/convert_tflite_to_cpp.py): Converts `model.tflite` → `model_data.cpp`.
  - [model_training/preprocess.py](model_training/preprocess.py): Optional dataset preprocessing helpers (resize/normalize/augment). `train.py` currently uses a simple Rescaling layer.
- arduino_firmware/: Arduino/ESP32 sketches
  - [arduino_firmware/PlantDiseaseESP32CAM.ino](arduino_firmware/PlantDiseaseESP32CAM.ino): ESP32-CAM + TFLite Micro inference sketch (preprocessing TODO).
  - [arduino_firmware/PlantDiseaseESP32CAM/PlantDiseaseESP32CAM.ino](arduino_firmware/PlantDiseaseESP32CAM/PlantDiseaseESP32CAM.ino): Same sketch in a folder (Arduino IDE-friendly).
  - [arduino_firmware/plantDisease/plantDisease.ino](arduino_firmware/plantDisease/plantDisease.ino): Blynk bridge sketch reading `CLS:<Label>,PCT:<int>` over Serial.
  - camera_setup.cpp / inference.cpp / wifi_blynk.cpp: helper code (some parts are stubs / not fully integrated).


## Dataset preparation

This repo expects a **class-per-folder** dataset structure (like PlantVillage):

```
PlantVillage/
  Tomato_healthy/
  Tomato_Late_blight/
  ...
```

To generate `dataset_images/` splits (80/10/10):

```bash
python imgspilt.py
```

This creates:

```
dataset_images/
  train/<class_name>/*.jpg
  val/<class_name>/*.jpg
  test/<class_name>/*.jpg
```


## Model training (TensorFlow/Keras)

Training uses `tf.keras.preprocessing.image_dataset_from_directory` on:

- `dataset_images/train`
- `dataset_images/val`

To train and save the model:

```bash
cd model_training
python train.py
```

Outputs:

- `model_training/model_saved/my_model.keras`
- `model_training/model_saved/accuracy.png`

### Notes

- Image size: `224x224`
- Base model: MobileNetV2 (`weights='imagenet'`, frozen)
- Head: GAP → Dropout → Dense(num_classes)
- Loss: sparse categorical crossentropy


## Export to TensorFlow Lite

From `model_training/`:

```bash
python export_tflite.py
```

Output:

- `model_training/model.tflite`


## Convert TFLite → C/C++ model arrays (for Arduino)

To generate firmware-friendly files:

```bash
cd model_training
python convert_tflite_to_h.py
python convert_tflite_to_cpp.py
```

Outputs:

- `model_training/model_data.h`
- `model_training/model_data.cpp`

Then copy these into your Arduino sketch folder (example):

- copy `model_training/model_data.h` → `arduino_firmware/`
- copy `model_training/model_data.cpp` → `arduino_firmware/`

So the sketch include works:

```cpp
#include "model_data.h"
```

> If `model_data.*` becomes very large, it may be hard for some tools/editors to open it.


## Firmware option A: ESP32-CAM on-device inference (TFLite Micro)

Entry point:

- [arduino_firmware/PlantDiseaseESP32CAM/PlantDiseaseESP32CAM.ino](arduino_firmware/PlantDiseaseESP32CAM/PlantDiseaseESP32CAM.ino)

What it does:

- Initializes ESP32-CAM (AI Thinker pinout)
- Connects to Wi‑Fi + Blynk
- Loads the TFLite Micro model from `model_data.h`
- Runs `interpreter->Invoke()` and sends the top class index + confidence to Blynk

Important limitation:

- The sketch currently contains a **TODO** for converting the captured camera frame into the model input tensor (resize + normalize + color conversion). Without that preprocessing, inference results will not be meaningful.


## Firmware option B: ESP32 “Blynk bridge” (Serial → Blynk)

Entry point:

- [arduino_firmware/plantDisease/plantDisease.ino](arduino_firmware/plantDisease/plantDisease.ino)

This sketch:

- Connects to Wi‑Fi and Blynk
- Reads lines from Serial and parses:

```
CLS:<Label>,PCT:<int>
```

Example:

```
CLS:Healthy,PCT:92
CLS:Tomato_Late_blight,PCT:81
```

It then updates Blynk widgets:

- `V0`: Red LED (diseased)
- `V1`: Green LED (healthy)
- `V2`: Gauge (confidence percent)
- `V3`: Terminal (logs)

This approach is useful when:

- Inference is done on a Raspberry Pi / PC, and ESP32 only displays/results over Blynk.


## Arduino IDE setup (ESP32)

Minimum items you’ll need:

- Arduino IDE
- ESP32 board support package
- Blynk library (`BlynkSimpleEsp32.h`)
- A TensorFlow Lite Micro library/tooling that provides headers under `tensorflow/lite/...`

Then:

1. Open the sketch folder you want:
   - ESP32-CAM inference: `arduino_firmware/PlantDiseaseESP32CAM/`
   - Blynk bridge: `arduino_firmware/plantDisease/`
2. Set your Wi‑Fi credentials and Blynk auth token in the sketch.
3. Build and flash to your ESP32 / ESP32-CAM.


## Security note

Wi‑Fi credentials and Blynk tokens should be treated as secrets.

- Don’t commit real credentials to Git
- Prefer using a separate header like `secrets.h` that is ignored by Git


## Troubleshooting

- **Model doesn’t fit / runs out of memory**: the ESP32 has limited RAM; reduce model size (quantization, smaller input size) and/or adjust tensor arena.
- **ESP32-CAM inference gives nonsense**: implement camera-frame → model-input preprocessing (resize/normalize and ensure tensor type matches model input).
- **Classes mismatch**: `train.py` derives class order from folder names; keep the same class order when interpreting output indices on-device.
