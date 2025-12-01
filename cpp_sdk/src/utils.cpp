#include "nado/types.hpp"
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace nado {

std::vector<uint8_t> fromHex(const std::string& hex) {
    std::vector<uint8_t> bytes;
    size_t start = 0;
    if (hex.length() >= 2 && hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X')) {
        start = 2;
    }

    for (size_t i = start; i < hex.length(); i += 2) {
        std::string byteString = hex.substr(i, 2);
        uint8_t byte = (uint8_t)strtol(byteString.c_str(), nullptr, 16);
        bytes.push_back(byte);
    }
    return bytes;
}

std::string toHex(const std::vector<uint8_t>& data) {
    std::stringstream ss;
    ss << "0x";
    ss << std::hex << std::setfill('0');
    for (uint8_t b : data) {
        ss << std::setw(2) << (int)b;
    }
    return ss.str();
}

} // namespace nado
