# Free Crypto API for C++ – CoinLore SDK

[![Conan Center](https://img.shields.io/conan/v/coinlore-crypto-api.svg)](https://conan.io/center/recipes/coinlore-crypto-api)
[![vcpkg](https://img.shields.io/vcpkg/v/coinlore-crypto-api.svg)](https://vcpkg.io/en/package/coinlore-crypto-api)
[![Tests](https://github.com/coinlore/coinlore-crypto-api-cpp/actions/workflows/tests.yml/badge.svg)](https://github.com/coinlore/coinlore-crypto-api-cpp/actions/workflows/tests.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](https://github.com/coinlore/coinlore-crypto-api-cpp/blob/main/LICENSE)
[![API v2](https://img.shields.io/badge/API-v2-orange.svg)](https://www.coinlore.com/cryptocurrency-data-api)
[![API key: not required](https://img.shields.io/badge/API%20key-not%20required-brightgreen.svg)](https://www.coinlore.com/cryptocurrency-data-api)

**Free Crypto API for C++. 15,000+ cryptocurrencies. 26 endpoints. No API key or registration required for public API access.**

The official C++ SDK for the free [CoinLore Cryptocurrency API](https://www.coinlore.com/cryptocurrency-data-api) (v2). Access live cryptocurrency prices, historical market data, market capitalization, trading volume and advanced crypto analytics for 15,000+ cryptocurrencies, with typed C++17 structs and exact decimals.

[API documentation](https://www.coinlore.com/cryptocurrency-data-api) · [MCP server for AI assistants](https://www.coinlore.com/crypto-mcp-server) · [CoinLore website](https://www.coinlore.com) · [Changelog](https://github.com/coinlore/coinlore-crypto-api-cpp/blob/main/CHANGELOG.md) · [Report an issue](https://github.com/coinlore/coinlore-crypto-api-cpp/issues)

## Installation

vcpkg:

```bash
vcpkg add port coinlore-crypto-api
```

Conan, in `conanfile.txt`:

```ini
[requires]
coinlore-crypto-api/1.0.0

[generators]
CMakeDeps
CMakeToolchain
```

Then in `CMakeLists.txt`:

```cmake
find_package(coinlore-crypto-api CONFIG REQUIRED)
target_link_libraries(your_app PRIVATE coinlore::crypto_api)
```

Or build it from source with CMake's `FetchContent`, given libcurl and nlohmann/json on the system:

```cmake
include(FetchContent)
FetchContent_Declare(coinlore_crypto_api
  GIT_REPOSITORY https://github.com/coinlore/coinlore-crypto-api-cpp.git
  GIT_TAG v1.0.0)
FetchContent_MakeAvailable(coinlore_crypto_api)
target_link_libraries(your_app PRIVATE coinlore::crypto_api)
```

Needs a C++17 compiler: GCC 9, Clang 10, Apple Clang 12 or MSVC 2019 and later. Runs on Linux, macOS and Windows.

## Quick start

```cpp
#include <coinlore/crypto_api.hpp>
#include <iostream>

int main() {
    coinlore::Client client;

    // Get Bitcoin and Ethereum prices
    auto prices = client.price({"bitcoin", "ethereum"});
    std::cout << prices.data.at("bitcoin").prices.at("USD") << "\n";  // 47749.926315789

    // Get historical Bitcoin prices: the last 30 daily candles
    auto candles = client.ohlcv(90, 30);
    std::cout << *candles.data.front().close << "\n";

    // Get technical analysis
    std::cout << client.technicals(90).data.rating << "\n";  // sell
}
```

No API key or configuration required.

Each method returns a `Response` with the API's `data` and `meta` (sync times, pagination and sources) as typed structs. Coins can be named by slug or symbol in `price`, `search`, `compare` and `convert`. Other methods take CoinLore's coin ID (Bitcoin is `90`, Ethereum `80`), which `price` and `search` return. IDs can be numbers or strings.

Prices, market caps, volumes, supplies and percentage changes arrive from the API as decimal strings and are kept exactly as `coinlore::Decimal`: `str()` gives the text, `plain()` a normalized form, and `to_double()` a double for arithmetic. Analytics such as returns, volatility and indicator values are `double`. A field the API leaves out or sends as null is an empty string, an empty container or `std::nullopt`. Times are ISO 8601 strings in UTC, or Unix seconds where the API sends them.

## Features

- **Live cryptocurrency prices**: Bitcoin, Ethereum, Solana and thousands of altcoins, in USD, BTC and 10+ fiat currencies.
- **Historical market data**: daily OHLCV candles, price history and sparklines.
- **Technical analysis**: RSI, indicators and daily technical ratings.
- **Price predictions**: short-term and long-term model-based forecasts.
- **Exchange data**: trading pairs, volumes, liquidity ratings and market information.
- **Crypto market analytics**: market dominance, the Fear & Greed Index, sectors, performance comparisons and cryptocurrency screening.
- **Decimal precision**: prices as exact `Decimal` values, as the API sends them.
- **Typed C++17 API**: structs for every response, `std::optional` for missing values, and callbacks that walk paginated routes.
- **Small dependency set**: libcurl for HTTP and nlohmann/json, both standard in vcpkg, Conan and Linux distributions.
- **Reliable requests**: automatic retries and typed exceptions.

## Endpoint coverage

| Category | Features |
| --- | --- |
| Cryptocurrency prices | Live quotes, market caps, trading volumes, prices in 10+ fiat currencies, conversion |
| Historical data | Daily OHLCV candles, intraday prices for the last 24 hours, sparklines |
| Technical analysis | RSI, MACD, moving averages and daily technical ratings |
| Price predictions | Short-term and long-term forecasts |
| Market analytics | Fear & Greed Index, market dominance, top gainers and losers |
| Research tools | Screener, coin comparisons, performance and volatility |
| Exchange data | Trading pairs, liquidity ratings, exchange information |
| Asset discovery | Search by name, symbol or contract address, sectors, asset directory |

## Use cases

- Trading bots and quantitative research
- Low-latency services and backends that serve crypto prices
- Desktop apps and games built with Qt, Unreal Engine or ImGui
- Embedded dashboards and price tickers
- Cryptocurrency price alerts and market monitoring
- Discord and Telegram crypto bots
- AI agents and cryptocurrency research applications
- Cryptocurrency screeners and market research tools

## AI assistants (MCP)

Working with an AI assistant or agent instead of code? The free [CoinLore MCP server](https://www.coinlore.com/crypto-mcp-server) connects Claude, Cursor, VS Code and other Model Context Protocol clients to the same market data, with 27 read-only tools and no API key. Add this server URL to your client:

```
https://mcp.coinlore.com/mcp
```

See the [MCP server documentation](https://www.coinlore.com/crypto-mcp-server) for setup in each client.

## Examples

```cpp
// Prices by slug, symbol or ID, in several currencies
client.price({"bitcoin", "eth", 90}, {"usd", "eur"}, {"change_24h"});

// Full quotes: price, market cap, volume, supply and 1h/24h/7d changes
for (const auto& quote : client.ticker({90, 80}).data) {
    std::cout << quote.symbol << " " << *quote.price_usd << "\n";
}

// Find a coin by name or token contract address
client.search("solana");
client.search("0xdac17f958d2ee523a2206206994597c13d831ec7");

// Every coin's quote, 100 per request. Return false from the callback to stop early.
client.each_ticker([](const coinlore::Quote& quote) {
    std::cout << quote.rank.value_or(0) << " " << quote.symbol << "\n";
});

// Daily candles, newest first, and the last 24 hours of prices
client.ohlcv(90, 30);
client.history(90, "30m");

// Chart-ready price series
auto series = client.sparklines({"bitcoin"}, "7d");

// Coin details, markets, technicals, forecast and liquidity
client.coin_info(90);
client.markets(90);
client.technicals(90);   // daily rating: strong_buy ... strong_sell
client.forecast(90);     // model projections, not guaranteed prices
client.liquidity(90);    // rating and data quality

// Compare coins and convert amounts
client.compare({90, "ethereum"}, 90);
client.convert("bitcoin", "EUR", coinlore::Decimal("0.25"));

// Market overview
client.global_market();
client.fear_and_greed();
client.movers("24h");

// Oversold large caps with a bullish rating
coinlore::ScreenerOptions filters;
filters.max_rsi = 30;
filters.min_market_cap = 1e9;
filters.rating = "bullish";
client.each_screener_coin(filters, [](const coinlore::ScreenerRow& row) {
    std::cout << row.symbol << " RSI " << row.rsi_14.value_or(0) << "\n";
});
```

## Methods

| Method | Route |
| --- | --- |
| `price(ids, vs, include)` | `/api/v2/price/` |
| `search(query, include_market)` | `/api/v2/search/` |
| `assets()` | `/api/v2/assets/` |
| `ticker(ids, currency, currencies)` | `/api/v2/ticker/` |
| `tickers(start, limit, currency, currencies)`, `each_ticker(f, ...)` | `/api/v2/tickers/` |
| `coin_info(coin)` | `/api/v2/coin/info/` |
| `ohlcv(coin, limit)` | `/api/v2/coin/ohlcv/` |
| `history(coin, interval, limit)` | `/api/v2/coin/history/` |
| `sparklines(ids, period)` | `/api/v2/sparklines/` |
| `markets(coin)` | `/api/v2/coin/markets/` |
| `technicals(coin)` | `/api/v2/coin/technicals/` |
| `forecast(coin)` | `/api/v2/coin/forecast/` |
| `liquidity(coin)` | `/api/v2/coin/liquidity/` |
| `performance(coin)` | `/api/v2/performance/` |
| `social_stats(coin)` | `/api/v2/coin/social_stats/` |
| `compare(ids, days)` | `/api/v2/compare/` |
| `currencies()` | `/api/v2/currencies/` |
| `convert(from, to, amount)` | `/api/v2/convert/` |
| `sectors()` | `/api/v2/sectors/` |
| `sector(id, start, limit)`, `each_sector_coin(id, f)` | `/api/v2/sector/` |
| `exchanges()` | `/api/v2/exchanges/` |
| `exchange(id)` | `/api/v2/exchange/` |
| `global_market()` | `/api/v2/global/` |
| `fear_and_greed()` | `/api/v2/fear-and-greed/` |
| `movers(sort)` | `/api/v2/movers/` |
| `screener(options)`, `each_screener_coin(options, f)` | `/api/v2/screener/` |

`social_stats`, `compare` and `exchange` return their data as `nlohmann::json`. `get(path, params)` calls any v2 route, including ones added after this release. `get_csv(path, params)` returns CSV text from routes that support it (`price`, `tickers`, `coin/ohlcv`, `coin/history`):

```cpp
nlohmann::json info = client.get("coin/info", {{"id", 90}});
std::string csv = client.get_csv("coin/ohlcv", {{"coin", 90}, {"limit", 365}});
```

## Errors

Every exception derives from `coinlore::Error`, a `std::runtime_error`.

```cpp
try {
    client.forecast(12345);
} catch (const coinlore::NotFoundError& e) {
    std::cout << e.code() << "\n";   // coin_not_found or forecast_not_available
} catch (const coinlore::Error& e) {
    std::cout << "Request failed: " << e.what() << "\n";
}
```

| Exception | When |
| --- | --- |
| `InvalidParameterError` | HTTP 400, a missing or invalid parameter |
| `NotFoundError` | HTTP 404: unknown coin, exchange or sector, or no data such as `technicals_not_available` |
| `RateLimitError` | HTTP 429 |
| `DataUnavailableError` | HTTP 503, data temporarily unavailable |
| `ServerError` | Other HTTP 5xx |
| `ApiError` | Base of the above; has `status()`, `code()`, `api_message()` and `body()` |
| `ConnectionError` | The API could not be reached or did not answer in time; `is_timeout()` tells which |
| `Error` | Base of every exception here |

Network errors and HTTP 429, 502, 503 and 504 responses are retried twice with backoff, following `Retry-After` when sent. Other errors are thrown at once.

## Data freshness and fair use

Prices are refreshed every few minutes, not tick by tick, and responses can be cached briefly on the way to you. Quote responses include `meta.synced_at`, the time of the price snapshot they come from. Daily data such as OHLCV candles, technical ratings and forecasts update once a day.

The public API has no monthly request quotas. Fair-use and rate limits may apply: keep to around one request per second, cache results you reuse, and avoid polling the same route more often than the data changes. Requests that hit a rate limit throw `RateLimitError` after the automatic retries.

## Options

```cpp
coinlore::Options options;
options.base_url = "https://api.coinlore.net";        // the default
options.timeout = std::chrono::seconds(10);           // per attempt
options.max_retries = 2;                              // 0 disables retries
options.user_agent = "my-app/1.0";
coinlore::Client client(options);
```

Requests go to the official API host, `https://api.coinlore.net`. Change `base_url` only to route requests through your own proxy or mirror.

Calls are blocking. A `Client` holds no connections, so one client can be shared between threads, and each call can run on its own thread or in `std::async`. `options.transport` replaces libcurl with another HTTP client, such as your framework's.

## Development

```bash
cmake -S . -B build -G Ninja -DCOINLORE_WARNINGS_AS_ERRORS=ON
cmake --build build
ctest --test-dir build --output-on-failure              # unit tests
COINLORE_LIVE=1 ctest --test-dir build -R live -V       # calls the real API
conan create . --build=missing                          # builds and tests the Conan package
```

`ports/coinlore-crypto-api/` holds the vcpkg port. `conanfile.py` is the Conan recipe for building from this checkout, and `conan-center/recipes/coinlore-crypto-api/` the Conan Center recipe, which downloads the tagged release.

## License

MIT
