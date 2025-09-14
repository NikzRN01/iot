import tensorflow as tf
from tensorflow.keras import layers, models
from tensorflow.keras.applications import MobileNetV2
from tensorflow.keras.preprocessing import image_dataset_from_directory
import os

# Paths
train_dir = '../dataset_images/train'
val_dir = '../dataset_images/val'

# Model & training parameters
IMG_SIZE = (224, 224)
BATCH_SIZE = 32
EPOCHS = 10

def main():
    print("Loading training dataset...")
    train_ds = image_dataset_from_directory(
        train_dir,
        shuffle=True,
        batch_size=BATCH_SIZE,
        image_size=IMG_SIZE
    )

    print("Loading validation dataset...")
    val_ds = image_dataset_from_directory(
        val_dir,
        shuffle=True,
        batch_size=BATCH_SIZE,
        image_size=IMG_SIZE
    )

    class_names = train_ds.class_names
    num_classes = len(class_names)
    print(f"Classes found: {class_names}")

    # Scale pixel values
    normalization_layer = layers.Rescaling(1./255)
    train_ds = train_ds.map(lambda x, y: (normalization_layer(x), y))
    val_ds = val_ds.map(lambda x, y: (normalization_layer(x), y))

    # Load MobileNetV2 without top layers
    base_model = MobileNetV2(input_shape=IMG_SIZE + (3,), include_top=False, weights='imagenet')
    base_model.trainable = False  # Freeze base model initially

    # Add classification head
    model = models.Sequential([
        base_model,
        layers.GlobalAveragePooling2D(),
        layers.Dropout(0.3),
        layers.Dense(num_classes, activation='softmax')
    ])

    model.compile(optimizer='adam',
                  loss='sparse_categorical_crossentropy',
                  metrics=['accuracy'])

    print("Starting training...")
    import matplotlib.pyplot as plt
    history = model.fit(train_ds,
                       validation_data=val_ds,
                       epochs=EPOCHS)

    # Plot accuracy graph
    acc = history.history['accuracy']
    val_acc = history.history['val_accuracy']
    epochs_range = range(EPOCHS)
    plt.figure(figsize=(8, 6))
    plt.plot(epochs_range, acc, label='Training Accuracy')
    plt.plot(epochs_range, val_acc, label='Validation Accuracy')
    plt.xlabel('Epoch')
    plt.ylabel('Accuracy')
    plt.title('Training and Validation Accuracy')
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    plt.savefig('model_saved/accuracy.png')
    plt.close()

    # Save the trained Keras model
    model_save_path = 'model_saved/my_model.keras'  # or 'model_saved/my_model.h5'
    if not os.path.exists('model_saved'):
        os.makedirs('model_saved')
    model.save(model_save_path)
    print(f"Model saved at {model_save_path}")
    print("Accuracy graph saved at model_saved/accuracy.png")


if __name__ == '__main__':
    main()
