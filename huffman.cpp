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

}  // namespace

void encode(const std::string& input_path, const std::string& output_path) {
    (void)output_path;
    std::ifstream in(input_path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("не удалось открыть файл: " + input_path);
    }
    // TODO: кодирование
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
