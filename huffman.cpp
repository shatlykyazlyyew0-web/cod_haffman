#include "huffman.h"

#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace huffman {

namespace {

constexpr int kNoSymbol = -1;
constexpr int kNoChild = -1;

// Считает частоты встречаемости всех байтов. total_size — размер файла.
std::array<uint64_t, 256> count_frequencies(std::ifstream& in, uint64_t& total_size) {
    std::array<uint64_t, 256> freq{};
    total_size = 0;
    char ch;
    while (in.get(ch)) {
        ++freq[static_cast<uint8_t>(ch)];
        ++total_size;
    }
    return freq;
}

}  // namespace

void encode(const std::string& input_path, const std::string& output_path) {
    (void)output_path;
    std::ifstream in(input_path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("не удалось открыть файл: " + input_path);
    }

    uint64_t original_size = 0;
    const auto freq = count_frequencies(in, original_size);
    in.close();

    uint64_t unique_count = 0;
    for (uint64_t f : freq) {
        if (f > 0) {
            ++unique_count;
        }
    }
    std::cout << "Прочитано " << original_size << " байт, уникальных символов: "
              << unique_count << "\n";
    // TODO: построение дерева и запись сжатого файла
    throw std::runtime_error("кодирование ещё не реализовано");
}

void decode(const std::string& input_path, const std::string& output_path) {
    (void)output_path;
    std::ifstream in(input_path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("не удалось открыть файл: " + input_path);
    }
    // TODO: декодирование
    throw std::runtime_error("декодирование ещё не реализовано");
}

}  // namespace huffman
