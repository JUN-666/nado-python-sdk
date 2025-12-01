# Nado Protocol C++ SDK

This is a C++ SDK for the Nado Protocol, providing EIP-712 signing capabilities for Nado transactions.

## Features

- **Keccak-256 Implementation**: RFC-compliant Keccak-256 (not SHA3-256) used by Ethereum.
- **EIP-712 Encoding**: Supports encoding and hashing of Nado types:
  - `Order`
  - `CancelOrders`
  - `WithdrawCollateral`
- **Signing**: ECDSA signing using OpenSSL (demonstration of signing flow).

## Prerequisites

- C++17 compatible compiler (GCC/Clang)
- OpenSSL development libraries (`libssl-dev` or `openssl-devel`)
- CMake (optional, for building) or Make

## Directory Structure

```
cpp_sdk/
├── include/
│   └── nado/
│       ├── eip712.hpp      # EIP-712 hashing logic
│       ├── keccak256.hpp   # Keccak-256 hashing
│       ├── signer.hpp      # Signing utilities
│       ├── types.hpp       # Data structures
│       └── utils.hpp       # Helper functions (internal)
├── src/
│   ├── eip712.cpp
│   ├── keccak256.cpp
│   ├── main.cpp            # Test/Demo executable
│   ├── signer.cpp
│   └── utils.cpp
├── CMakeLists.txt          # CMake build file
└── Makefile                # Simple Makefile
```

## Building

### Using Make

```bash
cd cpp_sdk
make
./bin/nado_sdk_test
```

### Using CMake

```bash
cd cpp_sdk
mkdir build && cd build
cmake ..
make
./nado_sdk_test
```

## Usage

### Hashing an Order

```cpp
#include "nado/eip712.hpp"
#include "nado/types.hpp"

// Define Domain
nado::EIP712Domain domain;
domain.name = "Nado";
domain.version = "0.0.1";
domain.chainId = 1337;
domain.verifyingContract = "0x...";

// Define Order
nado::Order order;
order.sender = "0x...";
order.priceX18 = "1000000000000000000";
// ... set other fields

// Get Hash
std::vector<uint8_t> digest = nado::EIP712::getTypedDataHash(domain, order);
```

### Signing

```cpp
#include "nado/signer.hpp"

std::string privateKey = "0x...";
std::string signature = nado::sign(digest, privateKey);
```

## Testing

The `nado_sdk_test` executable demonstrates hashing and signing of an `Order` and a `CancelOrders` request, verifying the output format.
