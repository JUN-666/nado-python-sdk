#include "nado/nado_client.hpp"
#include <sstream>
#include <iostream>

namespace nado {

NadoClient::NadoClient(const std::string& baseUrl, const std::string& privateKey, uint64_t chainId)
    : baseUrl(baseUrl), privateKey(privateKey), chainId(chainId) {}

std::string NadoClient::getOrderbook(const std::string& tickerId, int depth) {
    std::string url = baseUrl + "/v2/orderbook?ticker_id=" + tickerId + "&depth=" + std::to_string(depth);
    return httpClient.get(url);
}

std::string NadoClient::placeOrder(const Order& order, const std::string& verifyingContract) {
    // 1. Sign Order
    EIP712Domain domain;
    domain.name = "Nado";
    domain.version = "0.0.1";
    domain.chainId = chainId;
    domain.verifyingContract = verifyingContract;

    std::vector<uint8_t> digest = EIP712::getTypedDataHash(domain, order);
    std::string signature = sign(digest, privateKey);

    // 2. Construct JSON payload
    // Minimal JSON construction manually
    std::stringstream ss;
    ss << "{";
    ss << "\"product_id\":" << "0" << ","; // Assuming product_id from somewhere or part of order
    ss << "\"digest\":\"" << toHex(digest) << "\",";
    ss << "\"signature\":\"" << signature << "\"";
    // Add other fields needed by endpoint
    ss << "}";

    std::string url = baseUrl + "/execute";
    return httpClient.post(url, ss.str());
}

std::string NadoClient::cancelOrders(const CancelOrders& cancel, const std::string& verifyingContract) {
    EIP712Domain domain;
    domain.name = "Nado";
    domain.version = "0.0.1";
    domain.chainId = chainId;
    domain.verifyingContract = verifyingContract;

    std::vector<uint8_t> digest = EIP712::getTypedDataHash(domain, cancel);
    std::string signature = sign(digest, privateKey);

    // Construct JSON
    // { "execute_type": "cancel_orders", "cancel_orders": { ...fields..., "signature": "..." } }
    // Note: The actual JSON structure depends on the backend.
    // Python SDK `test_cancel_orders.py` usually sends `cancel_orders` struct.

    // Simplification for demo: assuming flat structure or matching python `execute` body.
    // In Python SDK, `execute` wraps the payload.
    // Let's mimic a generic payload structure.

    std::stringstream ss;
    ss << "{";
    ss << "\"type\":\"cancel_orders\",";
    ss << "\"sender\":\"" << cancel.sender << "\",";
    ss << "\"nonce\":" << cancel.nonce << ",";
    ss << "\"signature\":\"" << signature << "\"";
    ss << "}";

    std::string url = baseUrl + "/execute";
    return httpClient.post(url, ss.str());
}

std::string NadoClient::withdrawCollateral(const WithdrawCollateral& withdraw, const std::string& verifyingContract) {
    EIP712Domain domain;
    domain.name = "Nado";
    domain.version = "0.0.1";
    domain.chainId = chainId;
    domain.verifyingContract = verifyingContract;

    std::vector<uint8_t> digest = EIP712::getTypedDataHash(domain, withdraw);
    std::string signature = sign(digest, privateKey);

    std::stringstream ss;
    ss << "{";
    ss << "\"type\":\"withdraw_collateral\",";
    ss << "\"sender\":\"" << withdraw.sender << "\",";
    ss << "\"product_id\":" << withdraw.productId << ",";
    ss << "\"amount\":\"" << withdraw.amount << "\",";
    ss << "\"nonce\":" << withdraw.nonce << ",";
    ss << "\"signature\":\"" << signature << "\"";
    ss << "}";

    std::string url = baseUrl + "/execute";
    return httpClient.post(url, ss.str());
}

} // namespace nado
