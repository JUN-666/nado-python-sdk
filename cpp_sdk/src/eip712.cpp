#include "nado/eip712.hpp"
#include "nado/keccak256.hpp"
#include "nado/types.hpp"
#include <iostream>
#include <algorithm>
#include <cstring>

// BigInt support (minimal for encoding)
// Since we have string inputs for large ints, we need to convert them to 32-byte big endian.
// I will implement a helper `encodeUint256(string)` and `encodeInt256(string)`.

namespace nado {

namespace {

// Type Hashes
const std::string EIP712DOMAIN_TYPE = "EIP712Domain(string name,string version,uint256 chainId,address verifyingContract)";
const std::string ORDER_TYPE = "Order(bytes32 sender,int128 priceX18,int128 amount,uint64 expiration,uint64 nonce,uint128 appendix)";
const std::string CANCELLATION_TYPE = "Cancellation(bytes32 sender,uint32[] productIds,bytes32[] digests,uint64 nonce)";
const std::string WITHDRAW_COLLATERAL_TYPE = "WithdrawCollateral(bytes32 sender,uint32 productId,uint128 amount,uint64 nonce)";

std::vector<uint8_t> keccak(const std::string& s) {
    std::string h = Keccak256::hash(s);
    return std::vector<uint8_t>(h.begin(), h.end());
}

std::vector<uint8_t> keccak(const std::vector<uint8_t>& d) {
    return Keccak256::hash(d);
}

// Helper to pad to 32 bytes
// std::vector<uint8_t> pad32(const std::vector<uint8_t>& data) {
//     std::vector<uint8_t> res(32, 0);
//     if (data.size() > 32) {
//         // Truncate? Or error. Assume fit.
//         // For bytes32, it should be 32.
//         std::memcpy(res.data(), data.data(), 32);
//     } else {
//         // Right aligned?
//         // uint/int are big endian, padded to left.
//         // bytesN are left aligned, right padded.
//         std::memcpy(res.data() + (32 - data.size()), data.data(), data.size());
//     }
//     return res;
// }

// For numbers passed as strings.
// Supports hex (0x) or decimal.
// Outputs 32 bytes big endian.
// Handles negative numbers (Two's complement).
std::vector<uint8_t> encodeInt(const std::string& valStr, bool isSigned = false) {
    // This is a simplified parser. For full robustness use GMP or similar.
    // Assuming the test values fit in __int128_t for now or just implementing basic parsing.

    // Check if hex
    bool isHex = valStr.size() >= 2 && valStr[0] == '0' && (valStr[1] == 'x' || valStr[1] == 'X');

    // Very basic parsing into a fixed size buffer.

    unsigned __int128 val = 0;
    bool negative = false;

    std::string s = valStr;
    if (!isHex && s[0] == '-') {
        negative = true;
        s = s.substr(1);
    }

    if (isHex) {
        // Hex string to int
        for (size_t i = 2; i < s.length(); ++i) {
            char c = s[i];
            int v = 0;
            if (c >= '0' && c <= '9') v = c - '0';
            else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
            val = (val << 4) | v;
        }
    } else {
        // Decimal
        for (char c : s) {
            val = val * 10 + (c - '0');
        }
    }

    if (negative && isSigned) {
        // Two's complement for 128 bits
        val = (~val) + 1;
    }

    std::vector<uint8_t> out(32);
    // Write big endian
    for (int i = 0; i < 32; ++i) {
        out[31 - i] = (uint8_t)(val & 0xFF);
        val >>= 8;
    }

    // Sign extension if negative
    if (negative) {
         // For int128, the upper 128 bits should be 0xFF if negative.
         // Our `val` logic above only inverted the 128-bit value.
         // So the lower 16 bytes are correct (Two's complement of 128 bits).
         // The upper 16 bytes need to be filled with 1s.
         for (int i = 0; i < 16; ++i) {
             out[i] = 0xFF;
         }
    }

    return out;
}

std::vector<uint8_t> encodeAddress(const std::string& addr) {
    std::vector<uint8_t> bytes = fromHex(addr);
    // Address is 20 bytes. EVM ABI pads to 32 bytes (left padded / right aligned).
    std::vector<uint8_t> out(32, 0);
    if (bytes.size() > 20) {
         // Should not happen for valid address
    }
    size_t offset = 32 - bytes.size();
    std::memcpy(out.data() + offset, bytes.data(), bytes.size());
    return out;
}

std::vector<uint8_t> encodeBytes32(const std::string& hex) {
    std::vector<uint8_t> bytes = fromHex(hex);
    // Bytes32 is 32 bytes.
    // If input is smaller, it's usually right-padded for "bytesN".
    // BUT "bytes32" is exactly 32 bytes.
    std::vector<uint8_t> out(32, 0);
    std::memcpy(out.data(), bytes.data(), std::min(bytes.size(), (size_t)32));
    return out;
}

std::vector<uint8_t> encodeUint32Array(const std::vector<uint32_t>& arr) {
    std::vector<uint8_t> packed;
    for (uint32_t val : arr) {
        // ABI encode each element as 32 bytes
        std::vector<uint8_t> itemEncoded = encodeInt(std::to_string(val));
        packed.insert(packed.end(), itemEncoded.begin(), itemEncoded.end());
    }
    return keccak(packed);
}

std::vector<uint8_t> encodeBytes32Array(const std::vector<Bytes32>& arr) {
    std::vector<uint8_t> packed;
    for (const auto& val : arr) {
        // val is array<uint8, 32>
        // ABI encode: padded to 32 bytes (it is already 32 bytes)
        packed.insert(packed.end(), val.begin(), val.end());
    }
    return keccak(packed);
}

} // namespace

std::vector<uint8_t> EIP712::encodeData(const EIP712Domain& domain) {
    std::vector<uint8_t> encoded;

    // typeHash
    std::vector<uint8_t> typeHash = keccak(EIP712DOMAIN_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    // name (string -> keccak)
    std::vector<uint8_t> nameHash = keccak(domain.name);
    encoded.insert(encoded.end(), nameHash.begin(), nameHash.end());

    // version (string -> keccak)
    std::vector<uint8_t> versionHash = keccak(domain.version);
    encoded.insert(encoded.end(), versionHash.begin(), versionHash.end());

    // chainId (uint256)
    std::vector<uint8_t> chainIdEncoded = encodeInt(std::to_string(domain.chainId));
    encoded.insert(encoded.end(), chainIdEncoded.begin(), chainIdEncoded.end());

    // verifyingContract (address)
    std::vector<uint8_t> contractEncoded = encodeAddress(domain.verifyingContract);
    encoded.insert(encoded.end(), contractEncoded.begin(), contractEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const EIP712Domain& domain) {
    std::vector<uint8_t> encoded = encodeData(domain);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::encodeData(const Order& order) {
    std::vector<uint8_t> encoded;

    // typeHash
    std::vector<uint8_t> typeHash = keccak(ORDER_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    // sender (bytes32) - Wait, in types.py it says "sender": "bytes32".
    // In Python SDK, sender is passed as address sometimes but converted to bytes32?
    // Let's check `get_nado_eip712_type` in `types.py`.
    // {"name": "sender", "type": "bytes32"}
    // And in `test_place_trigger_order.py`:
    // sender = subaccount_to_bytes32(signer.address, "default")
    // So it is indeed a bytes32 (32 bytes), not an address type (20 bytes).
    // The C++ struct has `sender` as string. It should be treated as bytes32.
    // bytes32 is usually left-aligned if it was a short string, but here it is likely a hex representation of 32 bytes.
    // EIP712 encoding for bytes32 is just the 32 bytes.
    std::vector<uint8_t> senderEncoded = encodeBytes32(order.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    // priceX18 (int128)
    std::vector<uint8_t> priceEncoded = encodeInt(order.priceX18, true);
    encoded.insert(encoded.end(), priceEncoded.begin(), priceEncoded.end());

    // amount (int128)
    std::vector<uint8_t> amountEncoded = encodeInt(order.amount, true);
    encoded.insert(encoded.end(), amountEncoded.begin(), amountEncoded.end());

    // expiration (uint64)
    std::vector<uint8_t> expEncoded = encodeInt(std::to_string(order.expiration));
    encoded.insert(encoded.end(), expEncoded.begin(), expEncoded.end());

    // nonce (uint64)
    std::vector<uint8_t> nonceEncoded = encodeInt(std::to_string(order.nonce));
    encoded.insert(encoded.end(), nonceEncoded.begin(), nonceEncoded.end());

    // appendix (uint128)
    std::vector<uint8_t> appEncoded = encodeInt(order.appendix);
    encoded.insert(encoded.end(), appEncoded.begin(), appEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const Order& order) {
    std::vector<uint8_t> encoded = encodeData(order);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::getTypedDataHash(const EIP712Domain& domain, const Order& order) {
    std::vector<uint8_t> domainSeparator = hashStruct(domain);
    // std::cout << "DEBUG C++ DomainSeparator: " << toHex(domainSeparator) << std::endl;

    std::vector<uint8_t> structHash = hashStruct(order);
    // std::cout << "DEBUG C++ StructHash: " << toHex(structHash) << std::endl;

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

std::vector<uint8_t> EIP712::encodeData(const WithdrawCollateral& withdraw) {
    std::vector<uint8_t> encoded;

    // typeHash
    std::vector<uint8_t> typeHash = keccak(WITHDRAW_COLLATERAL_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    // sender (bytes32)
    std::vector<uint8_t> senderEncoded = encodeBytes32(withdraw.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    // productId (uint32) - Encoded as uint256 (32 bytes)
    std::vector<uint8_t> pIdEncoded = encodeInt(std::to_string(withdraw.productId));
    encoded.insert(encoded.end(), pIdEncoded.begin(), pIdEncoded.end());

    // amount (uint128)
    std::vector<uint8_t> amountEncoded = encodeInt(withdraw.amount);
    encoded.insert(encoded.end(), amountEncoded.begin(), amountEncoded.end());

    // nonce (uint64)
    std::vector<uint8_t> nonceEncoded = encodeInt(std::to_string(withdraw.nonce));
    encoded.insert(encoded.end(), nonceEncoded.begin(), nonceEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const WithdrawCollateral& withdraw) {
    std::vector<uint8_t> encoded = encodeData(withdraw);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::getTypedDataHash(const EIP712Domain& domain, const WithdrawCollateral& withdraw) {
    std::vector<uint8_t> domainSeparator = hashStruct(domain);
    std::vector<uint8_t> structHash = hashStruct(withdraw);

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

std::vector<uint8_t> EIP712::encodeData(const CancelOrders& cancel) {
    std::vector<uint8_t> encoded;

    // typeHash
    std::vector<uint8_t> typeHash = keccak(CANCELLATION_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    // sender (bytes32)
    std::vector<uint8_t> senderEncoded = encodeBytes32(cancel.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    // productIds (uint32[])
    std::vector<uint8_t> pIdsEncoded = encodeUint32Array(cancel.productIds);
    encoded.insert(encoded.end(), pIdsEncoded.begin(), pIdsEncoded.end());

    // digests (bytes32[])
    std::vector<uint8_t> digestsEncoded = encodeBytes32Array(cancel.digests);
    encoded.insert(encoded.end(), digestsEncoded.begin(), digestsEncoded.end());

    // nonce (uint64)
    std::vector<uint8_t> nonceEncoded = encodeInt(std::to_string(cancel.nonce));
    encoded.insert(encoded.end(), nonceEncoded.begin(), nonceEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const CancelOrders& cancel) {
    std::vector<uint8_t> encoded = encodeData(cancel);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::getTypedDataHash(const EIP712Domain& domain, const CancelOrders& cancel) {
    std::vector<uint8_t> domainSeparator = hashStruct(domain);
    std::vector<uint8_t> structHash = hashStruct(cancel);

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

} // namespace nado
