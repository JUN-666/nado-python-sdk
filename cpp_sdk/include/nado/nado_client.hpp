#ifndef NADO_CLIENT_HPP
#define NADO_CLIENT_HPP

#include "nado/types.hpp"
#include "nado/http_client.hpp"
#include "nado/signer.hpp"
#include "nado/eip712.hpp"
#include <string>

namespace nado {

class NadoClient {
public:
    NadoClient(const std::string& baseUrl, const std::string& privateKey, uint64_t chainId);

    // Get Orderbook (Snapshot)
    // Returns JSON string for now as we don't have a JSON parser library in the minimal environment
    // or we can implement a basic parser for the Orderbook struct.
    std::string getOrderbook(const std::string& tickerId, int depth);

    // Place Order
    std::string placeOrder(const Order& order, const std::string& verifyingContract);

    // Cancel Orders
    std::string cancelOrders(const CancelOrders& cancel, const std::string& verifyingContract);

    // Withdraw Collateral
    std::string withdrawCollateral(const WithdrawCollateral& withdraw, const std::string& verifyingContract);

private:
    std::string baseUrl;
    std::string privateKey;
    uint64_t chainId;
    HttpClient httpClient;
};

} // namespace nado

#endif // NADO_CLIENT_HPP
