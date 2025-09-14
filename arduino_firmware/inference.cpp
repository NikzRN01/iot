#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/version.h"
#include "model_data.h"

// Globals as needed (model pointer, interpreter, tensors)

bool initModel();
int runInference(const uint8_t* image_data); // image_data is preprocessed input buffer
