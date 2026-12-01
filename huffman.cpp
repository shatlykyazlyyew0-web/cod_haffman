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

class BitWriter {
public:
    explicit BitWriter(std::ofstream& out) : out_(out) {}

    void write_bit(bool bit) {
        buffer_ = static_cast<uint8_t>((buffer_ << 1) | (bit ? 1 : 0));
        if (++bits_in_buffer_ == 8) {
            flush_byte();
        }
    }

    void flush() {
        if (bits_in_buffer_ > 0) {
            buffer_ = static_cast<uint8_t>(buffer_ << (8 - bits_in_buffer_));
            flush_byte();
        }
    }

private:
    void flush_byte() {
        out_.put(static_cast<char>(buffer_));
        buffer_ = 0;
        bits_in_buffer_ = 0;
    }

    std::ofstream& out_;
    uint8_t buffer_ = 0;
    int bits_in_buffer_ = 0;
};

class BitReader {
public:
    explicit BitReader(std::ifstream& in) : in_(in) {}

    bool read_bit() {
        if (bits_left_ == 0) {
            const int ch = in_.get();
            if (ch == EOF) {
                throw std::runtime_error("неожиданный конец сжатого файла");
            }
            buffer_ = static_cast<uint8_t>(ch);
            bits_left_ = 8;
        }
        --bits_left_;
        return ((buffer_ >> bits_left_) & 1) != 0;
    }

private:
    std::ifstream& in_;
    uint8_t buffer_ = 0;
    int bits_left_ = 0;
};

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
