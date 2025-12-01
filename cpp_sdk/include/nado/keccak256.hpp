#ifndef NADO_KECCAK256_HPP
#define NADO_KECCAK256_HPP

#include <string>
#include <vector>
#include <cstdint>

namespace nado {

// Implementation of Keccak-256 (not SHA3-256)
class Keccak256 {
public:
    static std::string hash(const std::string& input);
    static std::vector<uint8_t> hash(const std::vector<uint8_t>& input);
    static std::vector<uint8_t> hash(const uint8_t* data, size_t len);
};

} // namespace nado

#endif // NADO_KECCAK256_HPP
