#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <locale>
#include <random>
#include <sstream>
#include <thread>

#include "coinlore/crypto_api.hpp"
#include "read.hpp"

namespace coinlore {

using nlohmann::json;

// ---------------------------------------------------------------------------- values

namespace detail {

bool value(const json& v, std::string& out) {
  if (v.is_string()) {
    out = v.get<std::string>();
  } else if (v.is_number()) {
    out = v.dump();
  } else {
    return false;
  }
  return true;
}

bool value(const json& v, std::optional<Decimal>& out) {
  out.reset();
  if (v.is_string()) {
    out = Decimal::parse(v.get_ref<const std::string&>());
  } else if (v.is_number()) {
    out = Decimal::parse(v.dump());
  }
  return out.has_value() || v.is_null();
}

bool value(const json& v, Decimal& out) {
  std::optional<Decimal> parsed;
  if (!value(v, parsed) || !parsed) return false;
  out = *parsed;
  return true;
}

bool value(const json& v, double& out) {
  if (v.is_number()) {
    out = v.get<double>();
    return true;
  }
  if (v.is_string()) {
    if (auto parsed = Decimal::parse(v.get_ref<const std::string&>())) {
      out = parsed->to_double();
      return true;
    }
  }
  return false;
}

bool value(const json& v, std::int64_t& out) {
  if (v.is_number_integer()) {
    out = v.get<std::int64_t>();
    return true;
  }
  double d = 0;
  if (value(v, d) && std::isfinite(d) && d == std::floor(d) && std::fabs(d) < 9.2e18) {
    out = static_cast<std::int64_t>(d);
    return true;
  }
  return false;
}

bool value(const json& v, int& out) {
  std::int64_t wide = 0;
  if (!value(v, wide) || wide < INT32_MIN || wide > INT32_MAX) return false;
  out = static_cast<int>(wide);
  return true;
}

bool value(const json& v, bool& out) {
  if (v.is_boolean()) {
    out = v.get<bool>();
    return true;
  }
  if (v.is_number_integer()) {
    out = v.get<std::int64_t>() != 0;
    return true;
  }
  return false;
}

bool value(const json& v, json& out) {
  out = v;
  return true;
}

// The shortest text that reads back as the same double, in plain notation.
std::string format_double(double v) {
  if (v == 0) return "0";
  std::string text;
  for (int precision = 1; precision <= 17; ++precision) {
    std::ostringstream os;
    os.imbue(std::locale::classic());
    os << std::setprecision(precision) << v;
    text = os.str();
    std::istringstream is(text);
    is.imbue(std::locale::classic());
    double back = 0;
    is >> back;
    if (back == v) break;
  }
  return Decimal(text).plain();
}

std::chrono::milliseconds retry_delay(int attempt, const std::string& retry_after, std::chrono::milliseconds backoff,
                                      double random) {
  if (!retry_after.empty()) {
    std::istringstream is(retry_after);
    is.imbue(std::locale::classic());
    double seconds = 0;
    if (is >> seconds && (is >> std::ws).eof() && std::isfinite(seconds)) {
      return std::chrono::milliseconds(std::llround(std::clamp(seconds, 0.0, 30.0) * 1000));
    }
    // An HTTP date or junk falls back to backoff.
  }
  const double base =
      std::min(8000.0, static_cast<double>(backoff.count()) * std::pow(2.0, std::min(attempt, 16)));
  return std::chrono::milliseconds(std::llround(base * (0.5 + random / 2)));
}

}  // namespace detail

// ---------------------------------------------------------------------------- errors

namespace {

std::string error_text(int status, const std::string& code, const std::string& message) {
  return std::to_string(status) + (code.empty() ? "" : " " + code) + ": " + message;
}

}  // namespace

ApiError::ApiError(int status, std::string code, std::string message, std::string body)
    : Error(error_text(status, code, message)),
      status_(status),
      code_(std::move(code)),
      message_(std::move(message)),
      body_(std::move(body)) {}

namespace {

[[noreturn]] void throw_api_error(int status, const std::string& body) {
  std::string code;
  std::string message = "HTTP " + std::to_string(status);
  const json parsed = json::parse(body, nullptr, false);
  if (const json* error = detail::field(parsed, "error")) {
    if (const json* c = detail::field(*error, "code"); c && c->is_string()) code = c->get<std::string>();
    if (const json* m = detail::field(*error, "message"); m && m->is_string()) message = m->get<std::string>();
  }
  switch (status) {
    case 400:
      throw InvalidParameterError(status, code, message, body);
    case 404:
      throw NotFoundError(status, code, message, body);
    case 429:
      throw RateLimitError(status, code, message, body);
    case 503:
      throw DataUnavailableError(status, code, message, body);
    default:
      if (status >= 500) throw ServerError(status, code, message, body);
      throw ApiError(status, code, message, body);
  }
}

// ---------------------------------------------------------------------------- query strings

// Percent-encodes a query component, keeping commas readable as list separators.
std::string encode(const std::string& text) {
  static const char* hex = "0123456789ABCDEF";
  std::string out;
  for (const char ch : text) {
    const auto c = static_cast<unsigned char>(ch);
    if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~' || c == ',') {
      out += ch;
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 15];
    }
  }
  return out;
}

std::string trim(const std::string& text, char ch) {
  const auto begin = text.find_first_not_of(ch);
  if (begin == std::string::npos) return "";
  return text.substr(begin, text.find_last_not_of(ch) - begin + 1);
}

template <class List>
std::optional<std::string> join(const List& values) {
  std::string out;
  for (const auto& v : values) {
    const Param param(v);
    if (!param.value()) continue;
    if (!out.empty()) out += ',';
    out += *param.value();
  }
  if (out.empty()) return std::nullopt;
  return out;
}

double random01() {
  thread_local std::mt19937_64 engine{std::random_device{}()};
  return std::uniform_real_distribution<double>(0.0, 1.0)(engine);
}

// ---------------------------------------------------------------------------- decoding

json parse(const std::string& path, const std::string& body) {
  json parsed = json::parse(body, nullptr, false);
  if (parsed.is_discarded()) throw Error("The API returned invalid JSON for " + path);
  return parsed;
}

[[noreturn]] void unexpected(const std::string& path) { throw Error("The API returned unexpected JSON for " + path); }

template <class D, class M>
Response<D, M> wrap(const std::string& path, const json& root) {
  Response<D, M> out{};
  const json* data = detail::field(root, "data");
  if (!data || !detail::value(*data, out.data)) unexpected(path);
  if (const json* meta = detail::field(root, "meta")) detail::value(*meta, out.meta);
  return out;
}

// /coin/technicals/ and /performance/ return their fields at the top level, unlike every other v2 route. Accept
// both shapes.
template <class D>
Response<D> unwrapped(const std::string& path, const json& root) {
  if (const json* data = detail::field(root, "data"); data && data->is_object()) return wrap<D, json>(path, root);
  Response<D> out{};
  if (!detail::value(root, out.data)) unexpected(path);
  out.meta = json::object();
  return out;
}

}  // namespace

// ---------------------------------------------------------------------------- Param

Param::Param(std::string value) {
  if (!value.empty()) value_ = std::move(value);
}
Param::Param(const char* value) : Param(std::string(value ? value : "")) {}
Param::Param(bool value) : value_(value ? "true" : "false") {}
Param::Param(double value) {
  if (std::isfinite(value)) value_ = detail::format_double(value);
}
Param::Param(const Decimal& value) : value_(value.plain()) {}
Param::Param(const Id& value) : Param(value.str()) {}
Param::Param(const std::vector<Id>& values) : value_(join(values)) {}
Param::Param(const std::vector<std::string>& values) : value_(join(values)) {}

// ---------------------------------------------------------------------------- Client

Client::Client(Options options) : options_(std::move(options)) {}

std::string Client::url(const std::string& path, const Params& params) const {
  std::string out = options_.base_url;
  while (!out.empty() && out.back() == '/') out.pop_back();
  out += "/api/v2/" + trim(path, '/') + "/";
  char separator = '?';
  for (const auto& [key, param] : params) {
    if (!param.value()) continue;
    out += separator + encode(key) + "=" + encode(*param.value());
    separator = '&';
  }
  return out;
}

std::string Client::request(const std::string& path, const Params& params) const {
  HttpRequest request;
  request.url = url(path, params);
  request.timeout = options_.timeout;
  std::string agent = std::string("coinlore-crypto-api-cpp/") + version;
  if (!options_.user_agent.empty()) agent += " " + options_.user_agent;
  request.headers = {{"Accept", "application/json, text/csv"}, {"User-Agent", agent}};
  if (!options_.api_key.empty()) request.headers.emplace_back("X-API-Key", options_.api_key);

  const auto wait = [this](std::chrono::milliseconds delay) {
    if (options_.sleep) {
      options_.sleep(delay);
    } else {
      std::this_thread::sleep_for(delay);
    }
  };

  for (int attempt = 0;; ++attempt) {
    HttpResponse response;
    try {
      response = options_.transport ? options_.transport(request) : curl_transport(request);
    } catch (const TransportError& e) {
      if (attempt < options_.max_retries && !e.is_certificate_error()) {
        wait(detail::retry_delay(attempt, "", options_.retry_backoff, random01()));
        continue;
      }
      const std::string reason =
          e.is_timeout() ? "no response within " + std::to_string(options_.timeout.count()) + "ms" : e.what();
      throw ConnectionError("Could not reach " + request.url + ": " + reason, e.is_timeout());
    }
    if (response.status >= 200 && response.status < 300) return response.body;
    const int s = response.status;
    if ((s == 429 || s == 502 || s == 503 || s == 504) && attempt < options_.max_retries) {
      const auto retry_after = response.headers.find("retry-after");
      wait(detail::retry_delay(attempt, retry_after == response.headers.end() ? "" : retry_after->second,
                               options_.retry_backoff, random01()));
      continue;
    }
    throw_api_error(response.status, response.body);
  }
}

json Client::get(const std::string& path, const Params& params) const { return parse(path, request(path, params)); }

std::string Client::get_csv(const std::string& path, Params params) const {
  params.emplace_back("format", "csv");
  return request(path, params);
}

Response<std::map<std::string, PriceEntry>, PriceMeta> Client::price(const std::vector<Id>& ids,
                                                                      const std::vector<std::string>& vs,
                                                                      const std::vector<std::string>& include) const {
  return wrap<std::map<std::string, PriceEntry>, PriceMeta>(
      "price", get("price", {{"ids", ids}, {"vs", vs}, {"include", include}}));
}

Response<std::vector<SearchResult>> Client::search(const std::string& query, bool include_market) const {
  return wrap<std::vector<SearchResult>, json>(
      "search", get("search", {{"q", query}, {"include", include_market ? "market" : ""}}));
}

Response<std::vector<Asset>> Client::assets() const { return wrap<std::vector<Asset>, json>("assets", get("assets")); }

Response<std::vector<Quote>, QuoteMeta> Client::ticker(const std::vector<Id>& ids, const std::string& currency,
                                                       const std::vector<std::string>& currencies) const {
  return wrap<std::vector<Quote>, QuoteMeta>(
      "ticker", get("ticker", {{"id", ids}, {"currency", currency}, {"currencies", currencies}}));
}

Response<std::vector<Quote>, QuoteMeta> Client::tickers(int start, int limit, const std::string& currency,
                                                        const std::vector<std::string>& currencies) const {
  return wrap<std::vector<Quote>, QuoteMeta>(
      "tickers",
      get("tickers", {{"start", start}, {"limit", limit}, {"currency", currency}, {"currencies", currencies}}));
}

Response<CoinInfo> Client::coin_info(const Id& coin) const {
  return wrap<CoinInfo, json>("coin/info", get("coin/info", {{"id", coin}}));
}

Response<std::vector<Candle>> Client::ohlcv(const Id& coin, std::optional<int> limit) const {
  return wrap<std::vector<Candle>, json>("coin/ohlcv", get("coin/ohlcv", {{"coin", coin}, {"limit", limit}}));
}

Response<std::vector<PricePoint>> Client::history(const Id& coin, const std::string& interval,
                                                  std::optional<int> limit) const {
  return wrap<std::vector<PricePoint>, json>(
      "coin/history", get("coin/history", {{"id", coin}, {"interval", interval}, {"limit", limit}}));
}

Sparklines Client::sparklines(const std::vector<Id>& ids, const std::string& period) const {
  Sparklines out;
  if (!detail::value(get("sparklines", {{"ids", ids}, {"period", period}}), out)) unexpected("sparklines");
  return out;
}

Response<std::vector<Market>> Client::markets(const Id& coin) const {
  return wrap<std::vector<Market>, json>("coin/markets", get("coin/markets", {{"id", coin}}));
}

Response<Technicals> Client::technicals(const Id& coin) const {
  return unwrapped<Technicals>("coin/technicals", get("coin/technicals", {{"id", coin}}));
}

Response<Forecast, ForecastMeta> Client::forecast(const Id& coin) const {
  return wrap<Forecast, ForecastMeta>("coin/forecast", get("coin/forecast", {{"id", coin}}));
}

Response<Liquidity, LiquidityMeta> Client::liquidity(const Id& coin) const {
  return wrap<Liquidity, LiquidityMeta>("coin/liquidity", get("coin/liquidity", {{"id", coin}}));
}

Response<Performance> Client::performance(const Id& coin) const {
  return unwrapped<Performance>("performance", get("performance", {{"id", coin}}));
}

Response<json> Client::social_stats(const Id& coin) const {
  return wrap<json, json>("coin/social_stats", get("coin/social_stats", {{"id", coin}}));
}

Response<json> Client::compare(const std::vector<Id>& ids, std::optional<int> days) const {
  return wrap<json, json>("compare", get("compare", {{"ids", ids}, {"days", days}}));
}

Response<std::vector<Currency>> Client::currencies() const {
  return wrap<std::vector<Currency>, json>("currencies", get("currencies"));
}

Response<Conversion> Client::convert(const Id& from, const Id& to, const Param& amount) const {
  return wrap<Conversion, json>("convert", get("convert", {{"from", from}, {"to", to}, {"amount", amount}}));
}

Response<std::vector<Sector>> Client::sectors() const {
  return wrap<std::vector<Sector>, json>("sectors", get("sectors"));
}

Response<std::vector<Quote>, QuoteMeta> Client::sector(const std::string& sector_id, int start, int limit) const {
  return wrap<std::vector<Quote>, QuoteMeta>("sector",
                                             get("sector", {{"id", sector_id}, {"start", start}, {"limit", limit}}));
}

Response<std::vector<Exchange>> Client::exchanges() const {
  return wrap<std::vector<Exchange>, json>("exchanges", get("exchanges"));
}

Response<json> Client::exchange(const Id& exchange_id) const {
  return wrap<json, json>("exchange", get("exchange", {{"id", exchange_id}}));
}

Response<GlobalMarket> Client::global_market() const { return wrap<GlobalMarket, json>("global", get("global")); }

Response<FearAndGreed> Client::fear_and_greed() const {
  return wrap<FearAndGreed, json>("fear-and-greed", get("fear-and-greed"));
}

Response<Movers> Client::movers(const std::string& sort) const {
  return wrap<Movers, json>("movers", get("movers", {{"sort", sort}}));
}

Response<std::vector<ScreenerRow>, QuoteMeta> Client::screener(const ScreenerOptions& o) const {
  return wrap<std::vector<ScreenerRow>, QuoteMeta>(
      "screener", get("screener", {{"min_rsi", o.min_rsi},
                                   {"max_rsi", o.max_rsi},
                                   {"min_volume", o.min_volume},
                                   {"min_market_cap", o.min_market_cap},
                                   {"category", o.category},
                                   {"rating", o.rating},
                                   {"sort", o.sort},
                                   {"order", o.order},
                                   {"start", o.start},
                                   {"limit", o.limit.value_or(20)}}));
}

}  // namespace coinlore
