#ifndef NADO_TYPES_HPP
#define NADO_TYPES_HPP

#include <string>
#include <vector>
#include <cstdint>
#include <array>

namespace nado {

// 32-byte hash or address
using Bytes32 = std::array<uint8_t, 32>;
using Address = std::array<uint8_t, 20>; // Although padded to 32 bytes in encoding

struct EIP712Domain {
    std::string name;
    std::string version;
    uint64_t chainId;
    std::string verifyingContract; // Hex string or Bytes32? Usually address. Let's use string for ease of parsing "0x..."
};

// Types corresponding to NadoTxType
struct Order {
    std::string sender; // Address (hex string)
    // Using __int128_t if available or strings for large numbers.
    // For simplicity in this C++17 env, I'll use __int128_t or verify support.
    // Assuming 64-bit platform, __int128 is usually available.
    // Otherwise use string or a BigInt library.
    // Let's assume input is provided as string or int64 for the test case if values fit.
    // The python code uses int128.

    // I will use std::string for large integers to be safe and convert during encoding.
    std::string priceX18;
    std::string amount;
    uint64_t expiration;
    uint64_t nonce;
    std::string appendix; // uint128
};

struct CancelOrders {
    std::string sender;
    std::vector<uint32_t> productIds;
    std::vector<Bytes32> digests;
    uint64_t nonce;
};

struct WithdrawCollateral {
    std::string sender;
    uint32_t productId;
    std::string amount; // uint128
    uint64_t nonce;
};

struct LiquidateSubaccount {
    std::string sender;
    std::string liquidatee; // bytes32
    uint32_t productId;
    bool isEncodedSpread;
    std::string amount; // int128
    uint64_t nonce;
};

struct MintNlp {
    std::string sender;
    std::string quoteAmount; // uint128
    uint64_t nonce;
};

struct BurnNlp {
    std::string sender;
    std::string nlpAmount; // uint128
    uint64_t nonce;
};

struct LinkSigner {
    std::string sender;
    std::string signer; // bytes32
    uint64_t nonce;
};

struct TransferQuote {
    std::string sender;
    std::string recipient; // bytes32
    std::string amount; // uint128
    uint64_t nonce;
};

struct StreamAuthentication {
    std::string sender;
    uint64_t expiration;
};

// Market Types
struct Liquidity {
    std::string price;
    std::string amount;
};

struct Orderbook {
    std::string ticker_id;
    uint64_t timestamp;
    std::vector<Liquidity> bids;
    std::vector<Liquidity> asks;
};

// Helper to convert hex string to bytes
std::vector<uint8_t> fromHex(const std::string& hex);
std::string toHex(const std::vector<uint8_t>& data);

} // namespace nado

#endif // NADO_TYPES_HPP
