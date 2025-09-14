import tensorflow as tf
import os

def export_tflite(saved_model_dir='model_saved', tflite_filename='model.tflite'):
    """
    Convert and save the Keras model as TensorFlow Lite model.
    
    Args:
        saved_model_dir (str): Directory of the saved Keras model (.keras or .h5)
        tflite_filename (str): Output filename for the TFLite model
    """
    # Load Keras model
    print(f"Loading model from {saved_model_dir}...")
    model = tf.keras.models.load_model(saved_model_dir)

    # Convert to TFLite model
    print("Converting model to TensorFlow Lite format...")
    converter = tf.lite.TFLiteConverter.from_keras_model(model)
    tflite_model = converter.convert()

    # Save the TFLite model
    with open(tflite_filename, 'wb') as f:
        f.write(tflite_model)
    print(f"TensorFlow Lite model saved at: {tflite_filename}")

if __name__ == '__main__':
    # Adjust path if your saved model has specific filename or folder
    export_tflite(saved_model_dir='model_saved/my_model.keras', tflite_filename='model.tflite')
