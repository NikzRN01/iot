#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "model_data.h"

// TensorFlow Lite Micro includes
#include "tensorflow/lite/c/common.h"
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/version.h"

// Your WiFi credentials & Blynk auth token
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";
char auth[] = "Sd3y_EBQ5i2OZz_ivJMf7tco6d0i_wNP";

// Camera config for ESP32-CAM AI Thinker module    
camera_config_t camera_config = {
  .pin_pwdn       = 32,
  .pin_reset      = -1,
  .pin_xclk       = 0,
  .pin_sscb_sda   = 26,
  .pin_sscb_scl   = 27,
  .pin_d7         = 35,
  .pin_d6         = 34,
  .pin_d5         = 39,
  .pin_d4         = 36,
  .pin_d3         = 21,
  .pin_d2         = 19,
  .pin_d1         = 18,
  .pin_d0         = 5,
  .pin_vsync      = 25,
  .pin_href       = 23,
  .pin_pclk       = 22,
  .xclk_freq_hz   = 20000000,
  .ledc_timer     = LEDC_TIMER_0,
  .ledc_channel   = LEDC_CHANNEL_0,
  .pixel_format   = PIXFORMAT_RGB565,
  .frame_size     = FRAMESIZE_QVGA,  // 320x240
  .jpeg_quality   = 10,
  .fb_count       = 1,
  .grab_mode      = CAMERA_GRAB_LATEST
};

// TensorFlow Lite globals
constexpr int kTensorArenaSize = 70 * 1024;
uint8_t tensor_arena[kTensorArenaSize];

tflite::MicroErrorReporter micro_error_reporter;
tflite::ErrorReporter* error_reporter = &micro_error_reporter;

const tflite::Model* model = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;

tflite::AllOpsResolver resolver;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("ESP32-CAM Plant Disease Detection Starting");

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nConnected to WiFi");

  // Initialize Blynk
  Blynk.begin(auth, ssid, password);

  // Initialize camera
  esp_err_t err = esp_camera_init(&camera_config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }
  Serial.println("Camera initialized");

  // Load model from model_data.h
  model = tflite::GetModel(model);
  if (model->version() != TFLITE_SCHEMA_VERSION) {
    Serial.println("Model schema version does not match!");
    return;
  }

  // Build interpreter
  interpreter = new tflite::MicroInterpreter(model, resolver, tensor_arena, kTensorArenaSize, error_reporter);

  // Allocate memory
  interpreter->AllocateTensors();

  // Get input and output tensors
  input = interpreter->input(0);
  output = interpreter->output(0);

  Serial.println("TensorFlow Lite model loaded");
}

void loop() {
  Blynk.run();

  // Capture frame from camera
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    delay(1000);
    return;
  }

  // Preprocess frame for model input here (resize, normalize)
  // For demonstration, we assume resized & normalized image is already prepared in input->data.uint8
  // TODO: Implement image preprocessing (camera frame to model input buffer)

  // Run inference
  TfLiteStatus invoke_status = interpreter->Invoke();
  if (invoke_status != kTfLiteOk) {
    Serial.println("Invoke failed");
    esp_camera_fb_return(fb);
    delay(1000);
    return;
  }

  // Process output probabilities
  int max_index = 0;
  float max_score = 0.0;
  for (int i = 0; i < output->dims->data[1]; i++) {
    float score = output->data.f[i];
    if (score > max_score) {
      max_score = score;
      max_index = i;
    }
  }

  Serial.print("Predicted class index: ");
  Serial.print(max_index);
  Serial.print(", Confidence: ");
  Serial.println(max_score);

  // Send result to Blynk LCD widget (example)
  Blynk.virtualWrite(V1, "Class: " + String(max_index) + " Confidence: " + String(max_score));

  // Return frame buffer to camera driver
  esp_camera_fb_return(fb);

  delay(5000); // Wait before next capture
}