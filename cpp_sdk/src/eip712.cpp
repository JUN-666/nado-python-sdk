#include "nado/eip712.hpp"
#include "nado/keccak256.hpp"
#include "nado/types.hpp"
#include <iostream>
#include <algorithm>
#include <cstring>

namespace nado {

namespace {

// Type Hashes
const std::string EIP712DOMAIN_TYPE = "EIP712Domain(string name,string version,uint256 chainId,address verifyingContract)";
const std::string ORDER_TYPE = "Order(bytes32 sender,int128 priceX18,int128 amount,uint64 expiration,uint64 nonce,uint128 appendix)";
const std::string CANCELLATION_TYPE = "Cancellation(bytes32 sender,uint32[] productIds,bytes32[] digests,uint64 nonce)";
const std::string WITHDRAW_COLLATERAL_TYPE = "WithdrawCollateral(bytes32 sender,uint32 productId,uint128 amount,uint64 nonce)";
const std::string LIQUIDATE_SUBACCOUNT_TYPE = "LiquidateSubaccount(bytes32 sender,bytes32 liquidatee,uint32 productId,bool isEncodedSpread,int128 amount,uint64 nonce)";
const std::string MINT_NLP_TYPE = "MintNlp(bytes32 sender,uint128 quoteAmount,uint64 nonce)";
const std::string BURN_NLP_TYPE = "BurnNlp(bytes32 sender,uint128 nlpAmount,uint64 nonce)";
const std::string LINK_SIGNER_TYPE = "LinkSigner(bytes32 sender,bytes32 signer,uint64 nonce)";
const std::string TRANSFER_QUOTE_TYPE = "TransferQuote(bytes32 sender,bytes32 recipient,uint128 amount,uint64 nonce)";
const std::string STREAM_AUTH_TYPE = "StreamAuthentication(bytes32 sender,uint64 expiration)";

std::vector<uint8_t> keccak(const std::string& s) {
    std::string h = Keccak256::hash(s);
    return std::vector<uint8_t>(h.begin(), h.end());
}

std::vector<uint8_t> keccak(const std::vector<uint8_t>& d) {
    return Keccak256::hash(d);
}

std::vector<uint8_t> encodeInt(const std::string& valStr, bool isSigned = false) {
    bool isHex = valStr.size() >= 2 && valStr[0] == '0' && (valStr[1] == 'x' || valStr[1] == 'X');
    unsigned __int128 val = 0;
    bool negative = false;

    std::string s = valStr;
    if (!isHex && s[0] == '-') {
        negative = true;
        s = s.substr(1);
    }

    if (isHex) {
        for (size_t i = 2; i < s.length(); ++i) {
            char c = s[i];
            int v = 0;
            if (c >= '0' && c <= '9') v = c - '0';
            else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
            val = (val << 4) | v;
        }
    } else {
        for (char c : s) {
            val = val * 10 + (c - '0');
        }
    }

    if (negative && isSigned) {
        val = (~val) + 1;
    }

    std::vector<uint8_t> out(32);
    for (int i = 0; i < 32; ++i) {
        out[31 - i] = (uint8_t)(val & 0xFF);
        val >>= 8;
    }

    if (negative) {
         for (int i = 0; i < 16; ++i) {
             out[i] = 0xFF;
         }
    }

    return out;
}

std::vector<uint8_t> encodeAddress(const std::string& addr) {
    std::vector<uint8_t> bytes = fromHex(addr);
    std::vector<uint8_t> out(32, 0);
    size_t offset = 32 - bytes.size();
    std::memcpy(out.data() + offset, bytes.data(), bytes.size());
    return out;
}

std::vector<uint8_t> encodeBytes32(const std::string& hex) {
    std::vector<uint8_t> bytes = fromHex(hex);
    std::vector<uint8_t> out(32, 0);
    std::memcpy(out.data(), bytes.data(), std::min(bytes.size(), (size_t)32));
    return out;
}

std::vector<uint8_t> encodeUint32Array(const std::vector<uint32_t>& arr) {
    std::vector<uint8_t> packed;
    for (uint32_t val : arr) {
        std::vector<uint8_t> itemEncoded = encodeInt(std::to_string(val));
        packed.insert(packed.end(), itemEncoded.begin(), itemEncoded.end());
    }
    return keccak(packed);
}

std::vector<uint8_t> encodeBytes32Array(const std::vector<Bytes32>& arr) {
    std::vector<uint8_t> packed;
    for (const auto& val : arr) {
        packed.insert(packed.end(), val.begin(), val.end());
    }
    return keccak(packed);
}

} // namespace

std::vector<uint8_t> EIP712::encodeData(const EIP712Domain& domain) {
    std::vector<uint8_t> encoded;

    std::vector<uint8_t> typeHash = keccak(EIP712DOMAIN_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> nameHash = keccak(domain.name);
    encoded.insert(encoded.end(), nameHash.begin(), nameHash.end());

    std::vector<uint8_t> versionHash = keccak(domain.version);
    encoded.insert(encoded.end(), versionHash.begin(), versionHash.end());

    std::vector<uint8_t> chainIdEncoded = encodeInt(std::to_string(domain.chainId));
    encoded.insert(encoded.end(), chainIdEncoded.begin(), chainIdEncoded.end());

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

    std::vector<uint8_t> typeHash = keccak(ORDER_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> senderEncoded = encodeBytes32(order.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    std::vector<uint8_t> priceEncoded = encodeInt(order.priceX18, true);
    encoded.insert(encoded.end(), priceEncoded.begin(), priceEncoded.end());

    std::vector<uint8_t> amountEncoded = encodeInt(order.amount, true);
    encoded.insert(encoded.end(), amountEncoded.begin(), amountEncoded.end());

    std::vector<uint8_t> expEncoded = encodeInt(std::to_string(order.expiration));
    encoded.insert(encoded.end(), expEncoded.begin(), expEncoded.end());

    std::vector<uint8_t> nonceEncoded = encodeInt(std::to_string(order.nonce));
    encoded.insert(encoded.end(), nonceEncoded.begin(), nonceEncoded.end());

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
    std::vector<uint8_t> structHash = hashStruct(order);

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

std::vector<uint8_t> EIP712::encodeData(const CancelOrders& cancel) {
    std::vector<uint8_t> encoded;

    std::vector<uint8_t> typeHash = keccak(CANCELLATION_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> senderEncoded = encodeBytes32(cancel.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    std::vector<uint8_t> pIdsEncoded = encodeUint32Array(cancel.productIds);
    encoded.insert(encoded.end(), pIdsEncoded.begin(), pIdsEncoded.end());

    std::vector<uint8_t> digestsEncoded = encodeBytes32Array(cancel.digests);
    encoded.insert(encoded.end(), digestsEncoded.begin(), digestsEncoded.end());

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

std::vector<uint8_t> EIP712::encodeData(const WithdrawCollateral& withdraw) {
    std::vector<uint8_t> encoded;

    std::vector<uint8_t> typeHash = keccak(WITHDRAW_COLLATERAL_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> senderEncoded = encodeBytes32(withdraw.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    std::vector<uint8_t> pIdEncoded = encodeInt(std::to_string(withdraw.productId));
    encoded.insert(encoded.end(), pIdEncoded.begin(), pIdEncoded.end());

    std::vector<uint8_t> amountEncoded = encodeInt(withdraw.amount);
    encoded.insert(encoded.end(), amountEncoded.begin(), amountEncoded.end());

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

std::vector<uint8_t> EIP712::encodeData(const LiquidateSubaccount& liq) {
    std::vector<uint8_t> encoded;

    std::vector<uint8_t> typeHash = keccak(LIQUIDATE_SUBACCOUNT_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> senderEncoded = encodeBytes32(liq.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    std::vector<uint8_t> liquidateeEncoded = encodeBytes32(liq.liquidatee);
    encoded.insert(encoded.end(), liquidateeEncoded.begin(), liquidateeEncoded.end());

    std::vector<uint8_t> pIdEncoded = encodeInt(std::to_string(liq.productId));
    encoded.insert(encoded.end(), pIdEncoded.begin(), pIdEncoded.end());

    std::vector<uint8_t> isSpreadEncoded = encodeInt(liq.isEncodedSpread ? "1" : "0");
    encoded.insert(encoded.end(), isSpreadEncoded.begin(), isSpreadEncoded.end());

    std::vector<uint8_t> amountEncoded = encodeInt(liq.amount, true);
    encoded.insert(encoded.end(), amountEncoded.begin(), amountEncoded.end());

    std::vector<uint8_t> nonceEncoded = encodeInt(std::to_string(liq.nonce));
    encoded.insert(encoded.end(), nonceEncoded.begin(), nonceEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const LiquidateSubaccount& liq) {
    std::vector<uint8_t> encoded = encodeData(liq);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::getTypedDataHash(const EIP712Domain& domain, const LiquidateSubaccount& liq) {
    std::vector<uint8_t> domainSeparator = hashStruct(domain);
    std::vector<uint8_t> structHash = hashStruct(liq);

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

std::vector<uint8_t> EIP712::encodeData(const MintNlp& mint) {
    std::vector<uint8_t> encoded;

    std::vector<uint8_t> typeHash = keccak(MINT_NLP_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> senderEncoded = encodeBytes32(mint.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    std::vector<uint8_t> amountEncoded = encodeInt(mint.quoteAmount);
    encoded.insert(encoded.end(), amountEncoded.begin(), amountEncoded.end());

    std::vector<uint8_t> nonceEncoded = encodeInt(std::to_string(mint.nonce));
    encoded.insert(encoded.end(), nonceEncoded.begin(), nonceEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const MintNlp& mint) {
    std::vector<uint8_t> encoded = encodeData(mint);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::getTypedDataHash(const EIP712Domain& domain, const MintNlp& mint) {
    std::vector<uint8_t> domainSeparator = hashStruct(domain);
    std::vector<uint8_t> structHash = hashStruct(mint);

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

std::vector<uint8_t> EIP712::encodeData(const BurnNlp& burn) {
    std::vector<uint8_t> encoded;

    std::vector<uint8_t> typeHash = keccak(BURN_NLP_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> senderEncoded = encodeBytes32(burn.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    std::vector<uint8_t> amountEncoded = encodeInt(burn.nlpAmount);
    encoded.insert(encoded.end(), amountEncoded.begin(), amountEncoded.end());

    std::vector<uint8_t> nonceEncoded = encodeInt(std::to_string(burn.nonce));
    encoded.insert(encoded.end(), nonceEncoded.begin(), nonceEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const BurnNlp& burn) {
    std::vector<uint8_t> encoded = encodeData(burn);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::getTypedDataHash(const EIP712Domain& domain, const BurnNlp& burn) {
    std::vector<uint8_t> domainSeparator = hashStruct(domain);
    std::vector<uint8_t> structHash = hashStruct(burn);

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

std::vector<uint8_t> EIP712::encodeData(const LinkSigner& link) {
    std::vector<uint8_t> encoded;

    std::vector<uint8_t> typeHash = keccak(LINK_SIGNER_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> senderEncoded = encodeBytes32(link.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    std::vector<uint8_t> signerEncoded = encodeBytes32(link.signer);
    encoded.insert(encoded.end(), signerEncoded.begin(), signerEncoded.end());

    std::vector<uint8_t> nonceEncoded = encodeInt(std::to_string(link.nonce));
    encoded.insert(encoded.end(), nonceEncoded.begin(), nonceEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const LinkSigner& link) {
    std::vector<uint8_t> encoded = encodeData(link);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::getTypedDataHash(const EIP712Domain& domain, const LinkSigner& link) {
    std::vector<uint8_t> domainSeparator = hashStruct(domain);
    std::vector<uint8_t> structHash = hashStruct(link);

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

std::vector<uint8_t> EIP712::encodeData(const TransferQuote& transfer) {
    std::vector<uint8_t> encoded;

    std::vector<uint8_t> typeHash = keccak(TRANSFER_QUOTE_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> senderEncoded = encodeBytes32(transfer.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    std::vector<uint8_t> recipientEncoded = encodeBytes32(transfer.recipient);
    encoded.insert(encoded.end(), recipientEncoded.begin(), recipientEncoded.end());

    std::vector<uint8_t> amountEncoded = encodeInt(transfer.amount);
    encoded.insert(encoded.end(), amountEncoded.begin(), amountEncoded.end());

    std::vector<uint8_t> nonceEncoded = encodeInt(std::to_string(transfer.nonce));
    encoded.insert(encoded.end(), nonceEncoded.begin(), nonceEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const TransferQuote& transfer) {
    std::vector<uint8_t> encoded = encodeData(transfer);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::getTypedDataHash(const EIP712Domain& domain, const TransferQuote& transfer) {
    std::vector<uint8_t> domainSeparator = hashStruct(domain);
    std::vector<uint8_t> structHash = hashStruct(transfer);

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

std::vector<uint8_t> EIP712::encodeData(const StreamAuthentication& auth) {
    std::vector<uint8_t> encoded;

    std::vector<uint8_t> typeHash = keccak(STREAM_AUTH_TYPE);
    encoded.insert(encoded.end(), typeHash.begin(), typeHash.end());

    std::vector<uint8_t> senderEncoded = encodeBytes32(auth.sender);
    encoded.insert(encoded.end(), senderEncoded.begin(), senderEncoded.end());

    std::vector<uint8_t> expirationEncoded = encodeInt(std::to_string(auth.expiration));
    encoded.insert(encoded.end(), expirationEncoded.begin(), expirationEncoded.end());

    return encoded;
}

std::vector<uint8_t> EIP712::hashStruct(const StreamAuthentication& auth) {
    std::vector<uint8_t> encoded = encodeData(auth);
    return keccak(encoded);
}

std::vector<uint8_t> EIP712::getTypedDataHash(const EIP712Domain& domain, const StreamAuthentication& auth) {
    std::vector<uint8_t> domainSeparator = hashStruct(domain);
    std::vector<uint8_t> structHash = hashStruct(auth);

    std::vector<uint8_t> packed;
    packed.push_back(0x19);
    packed.push_back(0x01);
    packed.insert(packed.end(), domainSeparator.begin(), domainSeparator.end());
    packed.insert(packed.end(), structHash.begin(), structHash.end());

    return keccak(packed);
}

} // namespace nado
