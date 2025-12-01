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
    static std::vector<uint8_t> hashStruct(const LiquidateSubaccount& liq);
    static std::vector<uint8_t> hashStruct(const MintNlp& mint);
    static std::vector<uint8_t> hashStruct(const BurnNlp& burn);
    static std::vector<uint8_t> hashStruct(const LinkSigner& link);
    static std::vector<uint8_t> hashStruct(const TransferQuote& transfer);
    static std::vector<uint8_t> hashStruct(const StreamAuthentication& auth);

    // Combine domain separator and struct hash to get the final digest to sign
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const Order& order);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const CancelOrders& cancel);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const WithdrawCollateral& withdraw);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const LiquidateSubaccount& liq);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const MintNlp& mint);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const BurnNlp& burn);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const LinkSigner& link);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const TransferQuote& transfer);
    static std::vector<uint8_t> getTypedDataHash(const EIP712Domain& domain, const StreamAuthentication& auth);

private:
    static std::vector<uint8_t> encodeData(const EIP712Domain& domain);
    static std::vector<uint8_t> encodeData(const Order& order);
    static std::vector<uint8_t> encodeData(const CancelOrders& cancel);
    static std::vector<uint8_t> encodeData(const WithdrawCollateral& withdraw);
    static std::vector<uint8_t> encodeData(const LiquidateSubaccount& liq);
    static std::vector<uint8_t> encodeData(const MintNlp& mint);
    static std::vector<uint8_t> encodeData(const BurnNlp& burn);
    static std::vector<uint8_t> encodeData(const LinkSigner& link);
    static std::vector<uint8_t> encodeData(const TransferQuote& transfer);
    static std::vector<uint8_t> encodeData(const StreamAuthentication& auth);
};

} // namespace nado

#endif // NADO_EIP712_HPP
