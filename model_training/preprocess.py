import tensorflow as tf

IMG_SIZE = (224, 224)

def preprocess_image(image):
    """
    Resize and normalize a single image tensor.
    """
    image = tf.image.resize(image, IMG_SIZE)
    image = image / 255.0  # normalize pixel values to [0,1]
    return image

def augment_image(image):
    """
    Apply random augmentation on the image.
    """
    image = tf.image.random_flip_left_right(image)
    image = tf.image.random_flip_up_down(image)
    image = tf.image.random_brightness(image, max_delta=0.1)
    return image

def preprocess_dataset(dataset, augment=False):
    """
    Preprocess tf.data.Dataset by applying resizing, normalization, and optional augmentation.
    
    Args:
        dataset: tf.data.Dataset yielding (image, label) pairs
        augment: bool, whether to apply augmentation

    Returns:
        Preprocessed tf.data.Dataset
    """
    if augment:
        dataset = dataset.map(lambda x, y: (augment_image(preprocess_image(x)), y),
                              num_parallel_calls=tf.data.AUTOTUNE)
    else:
        dataset = dataset.map(lambda x, y: (preprocess_image(x), y),
                              num_parallel_calls=tf.data.AUTOTUNE)
    return dataset.prefetch(buffer_size=tf.data.AUTOTUNE)
