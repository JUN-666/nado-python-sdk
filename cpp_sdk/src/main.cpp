#include "nado/eip712.hpp"
#include "nado/types.hpp"
#include "nado/keccak256.hpp"
#include "nado/signer.hpp"
#include "nado/nado_client.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>

void printHex(const std::string& label, const std::vector<uint8_t>& data) {
    std::cout << label << ": " << nado::toHex(data) << std::endl;
}

int main() {
    // 1. Setup Data
    nado::EIP712Domain domain;
    domain.name = "Nado";
    domain.version = "0.0.1";
    domain.chainId = 1337;
    domain.verifyingContract = "0xCcCCccccCCCCcCCCCCCcCcCccCcCCCcCcccccccC";

    nado::Order order;
    order.sender = "0x1111111111111111111111111111111111111111111111111111111111111111";
    order.priceX18 = "1000000000000000000"; // 1.0 * 10^18
    order.amount = "500000000000000000";   // 0.5 * 10^18
    order.expiration = 1700000000;
    order.nonce = 1;
    order.appendix = "0";

    // 2. Hash
    std::vector<uint8_t> digest = nado::EIP712::getTypedDataHash(domain, order);
    printHex("EIP712 Digest", digest);

    // 3. Sign (Optional test with dummy private key)
    // Private Key for testing (random)
    std::string pk = "0x4c0883a69102937d6231471b5dbb6204fe5129617082792ae468d01a3f362318";
    std::string sig = nado::sign(digest, pk);
    std::cout << "Signature: " << sig << std::endl;

    // 4. Test Cancellation
    nado::CancelOrders cancel;
    cancel.sender = order.sender;
    cancel.productIds = {1, 2, 3};

    // Helper to convert vector to array
    auto toBytes32 = [](const std::vector<uint8_t>& v) {
        nado::Bytes32 arr;
        std::copy(v.begin(), v.begin() + std::min(v.size(), arr.size()), arr.begin());
        return arr;
    };

    cancel.digests = {toBytes32(nado::fromHex(order.sender)), toBytes32(nado::fromHex(order.sender))};
    cancel.nonce = 2;

    std::vector<uint8_t> cancelDigest = nado::EIP712::getTypedDataHash(domain, cancel);
    printHex("Cancel EIP712 Digest", cancelDigest);
    std::string cancelSig = nado::sign(cancelDigest, pk);
    std::cout << "Cancel Signature: " << cancelSig << std::endl;

    // 5. Test NadoClient Compilation (Mock)
    std::cout << "Testing NadoClient compilation..." << std::endl;
    nado::NadoClient client("https://mock-api.nado.test", pk, 1337);
    // Since we can't connect, just ensure it links.
    // std::string ob = client.getOrderbook("BTC-PERP", 1);

    // Call new methods to ensure linking
    // client.cancelOrders(cancel, domain.verifyingContract);

    // 6. Test TransferQuote Hashing
    nado::TransferQuote tq;
    tq.sender = order.sender;
    tq.recipient = "0x2222222222222222222222222222222222222222222222222222222222222222";
    tq.amount = "1000000";
    tq.nonce = 3;
    std::vector<uint8_t> tqDigest = nado::EIP712::getTypedDataHash(domain, tq);
    printHex("TransferQuote Digest", tqDigest);
    // client.transferQuote(tq, domain.verifyingContract);

    return 0;
}
