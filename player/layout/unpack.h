// Opens the container of a layout file (.fml): blocks compressed with zlib's deflate and encrypted with AES.
#pragma once
#include <cstdint>
#include <span>
#include <string>
#include <vector>
using Bytes = std::vector<uint8_t>;
// Empty if it is not a layout or is damaged; why then says what is wrong.
Bytes pack_layout(std::span<const uint8_t> data);
uint32_t layout_checksum(const uint8_t *p, size_t n);
Bytes unpack_layout(std::span<const uint8_t> file, std::string &why);
bool inflate(std::span<const uint8_t> from, Bytes &to, size_t size);       // raw deflate data, without zlib's header
