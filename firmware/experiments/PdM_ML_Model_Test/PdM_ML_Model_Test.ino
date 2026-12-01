#include <TensorFlowLite_ESP32.h>
#include "model_data.h"

#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/version.h"

// Memory allocation
constexpr int kTensorArenaSize = 10 * 1024;
uint8_t tensor_arena[kTensorArenaSize];

const tflite::Model* model = tflite::GetModel(model_tflite);
tflite::AllOpsResolver resolver;
tflite::MicroInterpreter* interpreter;
TfLiteTensor* input;
TfLiteTensor* output;

void setup() {
  Serial.begin(115200);
  delay(2000);

  // Load model
  static tflite::MicroInterpreter static_interpreter(model, resolver, tensor_arena, kTensorArenaSize);
  interpreter = &static_interpreter;

  if (interpreter->AllocateTensors() != kTfLiteOk) {
    Serial.println("Tensor allocation failed");
    while (1);
  }

  input = interpreter->input(0);
  output = interpreter->output(0);

  Serial.println("TinyML model loaded successfully\n");
}

void loop() {
  // --- Dummy input data ---
  float temperature = random(25, 60);  // °C
  float vibration = random(0, 300) / 100.0;  // g
  float current = random(1, 5);  // A

  input->data.f[0] = temperature;
  input->data.f[1] = vibration;
  input->data.f[2] = current;

  // Run inference
  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("Invoke failed!");
    return;
  }

  float prediction = output->data.f[0];

  Serial.print("Temp: ");
  Serial.print(temperature);
  Serial.print("  Vib: ");
  Serial.print(vibration);
  Serial.print("  Curr: ");
  Serial.print(current);
  Serial.print("  -> Prediction: ");
  Serial.println(prediction > 0.5 ? "⚠️ Failure" : "✅ Normal");

  delay(1000); // 1 reading per second
}
