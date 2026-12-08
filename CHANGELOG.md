# Changelog

## 1.0.0

First release, for the CoinLore API v2. Conan and vcpkg package `coinlore-crypto-api`, CMake target `coinlore::crypto_api`.

- `coinlore::Client` with a method for every v2 route, including forecasts, liquidity, technicals, screener, compare, sectors and fear and greed.
- Typed structs for every response, with prices, volumes and supplies as exact `Decimal` values.
- C++17, with libcurl for HTTP and nlohmann/json for JSON. A custom `Transport` can replace libcurl.
- Typed exceptions for API error codes, retries for temporary failures, and callbacks that walk paginated routes.
