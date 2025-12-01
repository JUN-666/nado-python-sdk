#ifndef NADO_EIP712_HPP
#define NADO_EIP712_HPP

#include "nado/types.hpp"
#include <vector>
#include <string>

namespace nado {

class EIP712 {
public:
    static std::vector<uint8_t> hashStruct(const EIP712Domain& domain);
    static std::vector<uint8_t> hashStruct(const Order& order);
    static std::vector<uint8_t> hashStruct(const CancelOrders& cancel);
    static std::vector<uint8_t> hashStruct(const WithdrawCollateral& withdraw);

    // Combine domain separator and struct hash to get the final digest to sign
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const Order& order);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const CancelOrders& cancel);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const WithdrawCollateral& withdraw);

private:
    static std::vector<uint8_t> encodeData(const EIP712Domain& domain);
    static std::vector<uint8_t> encodeData(const Order& order);
    static std::vector<uint8_t> encodeData(const CancelOrders& cancel);
    static std::vector<uint8_t> encodeData(const WithdrawCollateral& withdraw);
};

} // namespace nado

#endif // NADO_EIP712_HPP
