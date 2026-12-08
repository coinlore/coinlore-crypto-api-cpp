#pragma once

/// @file
/// Client for the free CoinLore cryptocurrency API v2. https://www.coinlore.com/cryptocurrency-data-api

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "coinlore/decimal.hpp"
#include "coinlore/errors.hpp"
#include "coinlore/models.hpp"

#define COINLORE_CRYPTO_API_VERSION "1.0.0"

namespace coinlore {

/// This library's version, sent in the User-Agent header.
inline constexpr const char* version = COINLORE_CRYPTO_API_VERSION;

/// The official API host.
inline constexpr const char* default_base_url = "https://api.coinlore.net";

/// A coin, exchange or sector identifier: a number such as 90, or text such as "bitcoin" or "btc".
class Id {
 public:
  Id(std::string value) : value_(std::move(value)) {}  // NOLINT(google-explicit-constructor)
  Id(const char* value) : value_(value ? value : "") {}  // NOLINT(google-explicit-constructor)
  template <class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>, int> = 0>
  Id(T value) : value_(std::to_string(value)) {}  // NOLINT(google-explicit-constructor)

  const std::string& str() const noexcept { return value_; }

 private:
  std::string value_;
};

/// A query parameter value. Lists are joined with commas, numbers never use exponents, and empty values are left out.
class Param {
 public:
  Param() = default;
  Param(std::nullopt_t) {}  // NOLINT(google-explicit-constructor)
  Param(std::string value);  // NOLINT(google-explicit-constructor)
  Param(const char* value);  // NOLINT(google-explicit-constructor)
  template <class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>, int> = 0>
  Param(T value) : value_(std::to_string(value)) {}  // NOLINT(google-explicit-constructor)
  Param(bool value);  // NOLINT(google-explicit-constructor)
  Param(double value);  // NOLINT(google-explicit-constructor)
  Param(const Decimal& value);  // NOLINT(google-explicit-constructor)
  Param(const Id& value);  // NOLINT(google-explicit-constructor)
  Param(const std::vector<Id>& values);  // NOLINT(google-explicit-constructor)
  Param(const std::vector<std::string>& values);  // NOLINT(google-explicit-constructor)
  template <class T>
  Param(const std::optional<T>& value) {  // NOLINT(google-explicit-constructor)
    if (value) *this = Param(*value);
  }

  /// The text sent, or std::nullopt when the parameter is left out.
  const std::optional<std::string>& value() const noexcept { return value_; }

 private:
  std::optional<std::string> value_;
};

/// Query parameters, in order.
using Params = std::vector<std::pair<std::string, Param>>;

/// A v2 API response: the route's data and its metadata, such as sync times and pagination.
template <class Data, class Meta = nlohmann::json>
struct Response {
  /// The route's data.
  Data data;
  /// Metadata such as synced_at, pagination and sources.
  Meta meta;
};

/// An HTTP request, as given to a Transport.
struct HttpRequest {
  std::string url;
  std::vector<std::pair<std::string, std::string>> headers;
  std::chrono::milliseconds timeout{0};
};

/// An HTTP response, as returned by a Transport. Header names are lowercase.
struct HttpResponse {
  int status = 0;
  std::string body;
  std::map<std::string, std::string> headers;
};

/// Sends one HTTP GET request. Throws TransportError when no response arrives.
using Transport = std::function<HttpResponse(const HttpRequest&)>;

/// The default Transport, built on libcurl.
HttpResponse curl_transport(const HttpRequest& request);

/// Settings of a Client.
struct Options {
  /// The API host, without /api/v2. Change it only to route requests through your own proxy or mirror.
  std::string base_url = default_base_url;
  /// The timeout of each attempt.
  std::chrono::milliseconds timeout{10000};
  /// Extra attempts after a network error or an HTTP 429, 502, 503 or 504 response; 0 disables retries.
  int max_retries = 2;
  /// The first retry wait, doubled for each later attempt up to 8 seconds, with jitter. A Retry-After header takes
  /// precedence, up to 30 seconds.
  std::chrono::milliseconds retry_backoff{500};
  /// An optional key, sent as X-API-Key. The public API needs none.
  std::string api_key;
  /// Text added to the User-Agent header, such as your app's name.
  std::string user_agent;
  /// Replaces the HTTP client, for tests or another HTTP library. Empty means curl_transport.
  Transport transport;
  /// Replaces the wait between retries, for tests. Empty means std::this_thread::sleep_for.
  std::function<void(std::chrono::milliseconds)> sleep;
};

/// Filters of the screener. Bounds are inclusive; empty values leave a filter out.
struct ScreenerOptions {
  /// Minimum daily RSI(14).
  std::optional<double> min_rsi;
  /// Maximum daily RSI(14).
  std::optional<double> max_rsi;
  /// Minimum 24-hour volume in USD.
  std::optional<double> min_volume;
  /// Minimum market cap in USD.
  std::optional<double> min_market_cap;
  /// A sector ID from Client::sectors().
  std::string category;
  /// bullish, bearish, or an exact daily rating such as neutral.
  std::string rating;
  /// market_cap (default), volume, volume_change or rsi.
  std::string sort;
  /// desc (default) or asc.
  std::string order;
  /// Offset of the first result.
  int start = 0;
  /// Page size. Default 20 for one page, 100 for Client::each_screener_coin().
  std::optional<int> limit;
};

namespace detail {

template <class F, class T>
bool invoke_item(F& f, const T& item) {
  if constexpr (std::is_convertible_v<std::invoke_result_t<F&, const T&>, bool>) {
    return static_cast<bool>(f(item));
  } else {
    f(item);
    return true;
  }
}

// Fetches pages from start, following meta.next_start, until the end, a page that would not move forward, or a
// callback that returns false.
template <class Fetch, class F>
void paginate(int start, const Fetch& fetch, F& f) {
  std::optional<int> next = start;
  while (next) {
    const int current = *next;
    const auto page = fetch(current);
    for (const auto& item : page.data) {
      if (!invoke_item(f, item)) return;
    }
    const auto& next_start = page.meta.next_start;
    next = (next_start && *next_start > current) ? next_start : std::nullopt;
  }
}

std::string format_double(double value);
std::chrono::milliseconds retry_delay(int attempt, const std::string& retry_after, std::chrono::milliseconds backoff,
                                      double random);

}  // namespace detail

/// Client for the CoinLore cryptocurrency API v2. Calls are blocking; a Client holds no connections and is safe to
/// share between threads.
///
/// @code
/// coinlore::Client client;
/// auto prices = client.price({"bitcoin", "ethereum"});
/// std::cout << prices.data.at("bitcoin").prices.at("USD") << "\n";
/// @endcode
class Client {
 public:
  explicit Client(Options options = {});

  const Options& options() const noexcept { return options_; }

  // ------------------------------------------------------------------ coins and quotes

  /// Prices for up to 100 coins by ID, slug or symbol, keyed by each identifier as given. vs lists up to 10 currency
  /// codes (default USD; btc is supported); include any of market_cap, volume_24h and change_24h. Unknown
  /// identifiers are listed in meta.not_found.
  Response<std::map<std::string, PriceEntry>, PriceMeta> price(const std::vector<Id>& ids,
                                                                const std::vector<std::string>& vs = {},
                                                                const std::vector<std::string>& include = {}) const;

  /// Coins matching a name, symbol, slug or token contract address, best match first (up to 20).
  Response<std::vector<SearchResult>> search(const std::string& query, bool include_market = false) const;

  /// The asset directory.
  Response<std::vector<Asset>> assets() const;

  /// Quotes for up to 100 coin IDs, in request order. currency (such as EUR) adds price, market_cap and volume_24h
  /// in that currency; currencies adds prices for up to 10. Use one or the other.
  Response<std::vector<Quote>, QuoteMeta> ticker(const std::vector<Id>& ids, const std::string& currency = {},
                                                 const std::vector<std::string>& currencies = {}) const;

  /// One page of quotes for all coins, by rank. meta.next_start is the next page's start, empty at the end.
  Response<std::vector<Quote>, QuoteMeta> tickers(int start = 0, int limit = 100, const std::string& currency = {},
                                                  const std::vector<std::string>& currencies = {}) const;

  /// Calls f with every coin's quote, fetching pages of limit. Stops early when f returns false.
  template <class F>
  void each_ticker(F&& f, int limit = 100, const std::string& currency = {},
                   const std::vector<std::string>& currencies = {}) const {
    detail::paginate(0, [&](int start) { return tickers(start, limit, currency, currencies); }, f);
  }

  /// Coin details, links, supply, price milestones, sectors and contracts.
  Response<CoinInfo> coin_info(const Id& coin) const;

  /// Daily USD candles, newest first. limit is 1-365, default 365.
  Response<std::vector<Candle>> ohlcv(const Id& coin, std::optional<int> limit = {}) const;

  /// USD prices over the last 24 hours, oldest first. interval is 1h (default, up to 24 points) or 30m (up to 48).
  Response<std::vector<PricePoint>> history(const Id& coin, const std::string& interval = {},
                                            std::optional<int> limit = {}) const;

  /// Chart-ready USD price series for up to 20 coins. period is 24h, 7d (default), 30d, 90d or 1y.
  Sparklines sparklines(const std::vector<Id>& ids, const std::string& period = {}) const;

  /// Up to 50 markets for a coin, highest USD volume first.
  Response<std::vector<Market>> markets(const Id& coin) const;

  /// The daily technical rating, signal counts and indicators. Throws NotFoundError with code
  /// technicals_not_available when the coin has no current data.
  Response<Technicals> technicals(const Id& coin) const;

  /// Model price projections: tomorrow, 7 days and coming years. They are model output, not guaranteed prices.
  /// Throws NotFoundError with code forecast_not_available when the coin has none.
  Response<Forecast, ForecastMeta> forecast(const Id& coin) const;

  /// Liquidity rating, active exchange and pair counts, and data quality.
  Response<Liquidity, LiquidityMeta> liquidity(const Id& coin) const;

  /// 7d, 30d, 90d, 1y and YTD returns, ATH drawdown and 30-day volatility.
  Response<Performance> performance(const Id& coin) const;

  /// Reddit and Twitter statistics.
  Response<nlohmann::json> social_stats(const Id& coin) const;

  /// Compares 2 to 5 coins: returns, volatility, drawdown, correlation and a normalized chart. days is 7-365.
  Response<nlohmann::json> compare(const std::vector<Id>& ids, std::optional<int> days = {}) const;

  // ------------------------------------------------------------------ currencies

  /// Supported currency codes and their rates per USD.
  Response<std::vector<Currency>> currencies() const;

  /// Converts amount (default 1) of a coin to another coin or a fiat currency. from is a coin ID or slug; to a coin
  /// ID, slug or currency code. amount can be a Decimal, a number or decimal text.
  Response<Conversion> convert(const Id& from, const Id& to, const Param& amount = {}) const;

  // ------------------------------------------------------------------ sectors

  /// Every sector with its member count, market cap, volume and change.
  Response<std::vector<Sector>> sectors() const;

  /// One page of a sector's member quotes, by market cap. meta.sector describes the sector.
  Response<std::vector<Quote>, QuoteMeta> sector(const std::string& sector_id, int start = 0, int limit = 100) const;

  /// Calls f with every member quote of a sector. Stops early when f returns false.
  template <class F>
  void each_sector_coin(const std::string& sector_id, F&& f) const {
    detail::paginate(0, [&](int start) { return sector(sector_id, start); }, f);
  }

  // ------------------------------------------------------------------ exchanges

  /// The exchange directory.
  Response<std::vector<Exchange>> exchanges() const;

  /// Exchange details and up to 100 trading pairs.
  Response<nlohmann::json> exchange(const Id& exchange_id) const;

  // ------------------------------------------------------------------ market overview

  /// Total market cap and volume, dominance and 24-hour changes.
  Response<GlobalMarket> global_market() const;

  /// The Crypto Fear & Greed Index (0-100) from alternative.me.
  Response<FearAndGreed> fear_and_greed() const;

  /// Up to 20 biggest winners and losers. sort is 1h, 24h (default) or 7d.
  Response<Movers> movers(const std::string& sort = {}) const;

  /// Coins matching every given filter.
  Response<std::vector<ScreenerRow>, QuoteMeta> screener(const ScreenerOptions& options = {}) const;

  /// Calls f with every coin matching the filters, fetching pages of options.limit (default 100). Stops early when
  /// f returns false.
  template <class F>
  void each_screener_coin(const ScreenerOptions& options, F&& f) const {
    ScreenerOptions page = options;
    if (!page.limit) page.limit = 100;
    detail::paginate(
        options.start,
        [&](int start) {
          page.start = start;
          return screener(page);
        },
        f);
  }

  // ------------------------------------------------------------------ raw access

  /// Calls any v2 route and returns its JSON. path is relative to /api/v2/, such as coin/info. Use it for routes
  /// added after this release.
  nlohmann::json get(const std::string& path, const Params& params = {}) const;

  /// Calls a route as CSV and returns the text. Supported by price, tickers, coin/ohlcv and coin/history.
  std::string get_csv(const std::string& path, Params params = {}) const;

  /// The full URL for a route and parameters.
  std::string url(const std::string& path, const Params& params = {}) const;

 private:
  std::string request(const std::string& path, const Params& params) const;

  Options options_;
};

}  // namespace coinlore
