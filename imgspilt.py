import os
import shutil
import random

# Define paths relative to script location
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
original_dataset_path = os.path.join(BASE_DIR, 'PlantVillage')
split_base_path = os.path.join(BASE_DIR, 'dataset_images')

# Split ratio
train_ratio = 0.8
val_ratio = 0.1
test_ratio = 0.1

# Create directories if not already existing
for split in ['train', 'val', 'test']:
    os.makedirs(os.path.join(split_base_path, split), exist_ok=True)

# For each class folder:
for class_name in os.listdir(original_dataset_path):
    class_folder = os.path.join(original_dataset_path, class_name)
    if not os.path.isdir(class_folder):
        continue

    images = os.listdir(class_folder)
    random.shuffle(images)
    n_total = len(images)
    n_train = int(n_total * train_ratio)
    n_val = int(n_total * val_ratio)
    n_test = n_total - n_train - n_val  # Ensure all images are assigned

    # Create class folder in train/val/test
    for split in ['train', 'val', 'test']:
        os.makedirs(os.path.join(split_base_path, split, class_name), exist_ok=True)

    # Copy images to corresponding split folders
    train_imgs = images[:n_train]
    val_imgs = images[n_train:n_train + n_val]
    test_imgs = images[n_train + n_val:]

    for img in train_imgs:
        src = os.path.join(class_folder, img)
        dst = os.path.join(split_base_path, 'train', class_name, img)
        shutil.copy2(src, dst)

    for img in val_imgs:
        src = os.path.join(class_folder, img)
        dst = os.path.join(split_base_path, 'val', class_name, img)
        shutil.copy2(src, dst)

    for img in test_imgs:
        src = os.path.join(class_folder, img)
        dst = os.path.join(split_base_path, 'test', class_name, img)
        shutil.copy2(src, dst)

print("Dataset split completed.")