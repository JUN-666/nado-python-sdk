#ifndef NADO_SIGNER_HPP
#define NADO_SIGNER_HPP

#include <string>
#include <vector>
#include <cstdint>

namespace nado {

// Helper to sign a 32-byte digest
// Returns (r, s, v) signature in hex string "0x..."
std::string sign(const std::vector<uint8_t>& digest, const std::string& privateKey);

} // namespace nado

#endif // NADO_SIGNER_HPP
