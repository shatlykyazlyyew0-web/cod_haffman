#include "huffman.h"

#include <iostream>
#include <string>

namespace {

void print_usage(const char* program) {
    std::cerr << "Использование:\n"
              << "  " << program << " encode <входной файл> <сжатый файл>\n"
              << "  " << program << " decode <сжатый файл> <восстановленный файл>\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 4) {
        print_usage(argv[0]);
        return 1;
    }

    const std::string mode = argv[1];
    const std::string input_path = argv[2];
    const std::string output_path = argv[3];

    try {
        if (mode == "encode") {
            huffman::encode(input_path, output_path);
        } else if (mode == "decode") {
            huffman::decode(input_path, output_path);
        } else {
            std::cerr << "Неизвестный режим: " << mode << "\n";
            print_usage(argv[0]);
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
