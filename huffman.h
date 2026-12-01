#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <string>

namespace huffman {

void encode(const std::string& input_path, const std::string& output_path);
void decode(const std::string& input_path, const std::string& output_path);

}  // namespace huffman

#endif
