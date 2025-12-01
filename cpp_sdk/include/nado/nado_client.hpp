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

    // Liquidate Subaccount
    std::string liquidateSubaccount(const LiquidateSubaccount& liq, const std::string& verifyingContract);

    // Mint NLP
    std::string mintNlp(const MintNlp& mint, const std::string& verifyingContract);

    // Burn NLP
    std::string burnNlp(const BurnNlp& burn, const std::string& verifyingContract);

    // Link Signer
    std::string linkSigner(const LinkSigner& link, const std::string& verifyingContract);

    // Transfer Quote
    std::string transferQuote(const TransferQuote& transfer, const std::string& verifyingContract);

    // Sign Stream Authentication (returns signature only, as this is for WS)
    std::string signStreamAuth(const StreamAuthentication& auth);

private:
    std::string baseUrl;
    std::string privateKey;
    uint64_t chainId;
    HttpClient httpClient;
};

} // namespace nado

#endif // NADO_CLIENT_HPP
