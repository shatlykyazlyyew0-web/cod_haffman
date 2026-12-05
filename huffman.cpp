#include "huffman.h"

#include <array>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace huffman {

namespace {

struct Node {
    uint64_t freq;
    int symbol;  // байт-символ; для внутренних узлов — kNoSymbol
    int left;
    int right;
};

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

std::vector<Node> build_tree(const std::array<uint64_t, 256>& freq) {
    std::vector<Node> tree;
    // Куча: пара (частота, индекс узла). Индекс делает порядок детерминированным.
    std::priority_queue<std::pair<uint64_t, int>,
                        std::vector<std::pair<uint64_t, int>>,
                        std::greater<>>
        heap;

    for (int symbol = 0; symbol < 256; ++symbol) {
        if (freq[symbol] == 0) {
            continue;
        }
        tree.push_back({freq[symbol], symbol, kNoChild, kNoChild});
        heap.push({freq[symbol], static_cast<int>(tree.size() - 1)});
    }

    if (tree.empty()) {
        return tree;  // пустой входной файл
    }

    if (heap.size() == 1) {
        // Единственный символ: добавляем фиктивного родителя,
        // чтобы код состоял хотя бы из одного бита.
        tree.push_back({tree[0].freq, kNoSymbol, 0, kNoChild});
        return tree;
    }

    while (heap.size() > 1) {
        const auto left_item = heap.top();
        heap.pop();
        const auto right_item = heap.top();
        heap.pop();

        tree.push_back({left_item.first + right_item.first, kNoSymbol,
                        left_item.second, right_item.second});
        heap.push({left_item.first + right_item.first,
                   static_cast<int>(tree.size() - 1)});
    }

    return tree;
}

void collect_codes(const std::vector<Node>& tree, int node_index,
                   std::vector<bool>& path,
                   std::array<std::vector<bool>, 256>& codes) {
    const Node& node = tree[node_index];

    if (node.left == kNoChild && node.right == kNoChild) {
        codes[node.symbol] = path;
        return;
    }

    if (node.left != kNoChild) {
        path.push_back(false);
        collect_codes(tree, node.left, path, codes);
        path.pop_back();
    }
    if (node.right != kNoChild) {
        path.push_back(true);
        collect_codes(tree, node.right, path, codes);
        path.pop_back();
    }
}

void write_header(std::ofstream& out, uint64_t original_size,
                  const std::array<uint64_t, 256>& freq) {
    out.write(reinterpret_cast<const char*>(&original_size), sizeof(original_size));

    uint16_t unique_count = 0;
    for (uint64_t f : freq) {
        if (f > 0) {
            ++unique_count;
        }
    }
    out.write(reinterpret_cast<const char*>(&unique_count), sizeof(unique_count));

    for (int symbol = 0; symbol < 256; ++symbol) {
        if (freq[symbol] == 0) {
            continue;
        }
        const auto byte = static_cast<uint8_t>(symbol);
        const auto count = static_cast<uint32_t>(freq[symbol]);
        out.put(static_cast<char>(byte));
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    }
}

uint64_t file_size(const std::string& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        return 0;
    }
    return static_cast<uint64_t>(in.tellg());
}

}  // namespace

void encode(const std::string& input_path, const std::string& output_path) {
    std::ifstream in(input_path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("не удалось открыть файл: " + input_path);
    }

    uint64_t original_size = 0;
    const auto freq = count_frequencies(in, original_size);
    in.close();

    const auto tree = build_tree(freq);
    std::array<std::vector<bool>, 256> codes;
    if (!tree.empty()) {
        std::vector<bool> path;
        collect_codes(tree, static_cast<int>(tree.size() - 1), path, codes);
    }

    std::ofstream out(output_path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("не удалось создать файл: " + output_path);
    }
    write_header(out, original_size, freq);

    BitWriter writer(out);
    in.open(input_path, std::ios::binary);
    char ch;
    while (in.get(ch)) {
        for (bool bit : codes[static_cast<uint8_t>(ch)]) {
            writer.write_bit(bit);
        }
    }
    writer.flush();
    in.close();
    out.close();

    const uint64_t compressed_size = file_size(output_path);
    std::cout << "Кодирование завершено: " << original_size << " -> "
              << compressed_size << " байт";
    if (original_size > 0) {
        std::cout << " (" << (100.0 * compressed_size / original_size) << "%)";
    }
    std::cout << "\n";
}

void decode(const std::string& input_path, const std::string& output_path) {
    std::ifstream in(input_path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("не удалось открыть файл: " + input_path);
    }

    uint64_t original_size = 0;
    in.read(reinterpret_cast<char*>(&original_size), sizeof(original_size));
    uint16_t unique_count = 0;
    in.read(reinterpret_cast<char*>(&unique_count), sizeof(unique_count));
    if (!in) {
        throw std::runtime_error("повреждённый заголовок файла");
    }

    std::array<uint64_t, 256> freq{};
    for (uint16_t i = 0; i < unique_count; ++i) {
        const int symbol = in.get();
        if (symbol == EOF) {
            throw std::runtime_error("повреждённая таблица частот");
        }
        uint32_t count = 0;
        in.read(reinterpret_cast<char*>(&count), sizeof(count));
        if (!in) {
            throw std::runtime_error("повреждённая таблица частот");
        }
        freq[static_cast<uint8_t>(symbol)] = count;
    }

    const auto tree = build_tree(freq);
    if (original_size > 0 && tree.empty()) {
        throw std::runtime_error("повреждённые данные: таблица символов пуста");
    }

    std::ofstream out(output_path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("не удалось создать файл: " + output_path);
    }

    BitReader reader(in);
    int node_index = static_cast<int>(tree.size()) - 1;
    for (uint64_t i = 0; i < original_size; ++i) {
        while (tree[node_index].left != kNoChild || tree[node_index].right != kNoChild) {
            const bool bit = reader.read_bit();
            node_index = bit ? tree[node_index].right : tree[node_index].left;
            if (node_index == kNoChild) {
                throw std::runtime_error("повреждённый битовый поток");
            }
        }
        out.put(static_cast<char>(tree[node_index].symbol));
        node_index = static_cast<int>(tree.size()) - 1;
    }
    out.close();

    std::cout << "Декодирование завершено: восстановлено " << original_size << " байт\n";
}

}  // namespace huffman
