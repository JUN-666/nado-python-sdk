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

} // namespace nado
