def convert_tflite_to_cpp(tflite_file, output_cpp_file):
    with open(tflite_file, 'rb') as f:
        data = f.read()
    with open(output_cpp_file, 'w') as f:
        f.write('#include <cstdint>\n\n')
        f.write(f'const unsigned char model[] = {{\n    ')
        for i, b in enumerate(data):
            if i % 12 == 0 and i != 0:
                f.write('\n    ')
            f.write(f'0x{b:02x}, ')
        f.write('\n};\n\n')
        f.write(f'const unsigned int model_len = {len(data)};\n')

if __name__ == '__main__':
    convert_tflite_to_cpp('model.tflite', 'model_data.cpp')
