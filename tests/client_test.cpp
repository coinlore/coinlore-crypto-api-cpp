#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <memory>
#include <regex>
#include <sstream>

#include "coinlore/crypto_api.hpp"
#include "test.hpp"

using namespace coinlore;
using namespace std::chrono_literals;

namespace {

struct Reply {
  HttpResponse response;
  std::optional<TransportError> error;
};

Reply json_reply(std::string body, int status = 200, std::map<std::string, std::string> headers = {}) {
  return {HttpResponse{status, std::move(body), std::move(headers)}, std::nullopt};
}

Reply error_reply(int status, const std::string& code) {
  return json_reply(R"({"error":{"code":")" + code + R"(","message":"Nope."}})", status);
}

Reply failure(bool timeout, bool certificate = false) {
  return {HttpResponse{}, TransportError("boom", timeout, certificate)};
}

// Answers from a queue (the last reply repeats) and records requests and waits.
struct Fake {
  std::vector<Reply> replies;
  std::vector<HttpRequest> requests;
  std::vector<std::chrono::milliseconds> sleeps;

  Client client(Options options = {}) {
    options.base_url = options.base_url == default_base_url ? "http://api.test" : options.base_url;
    options.transport = [this](const HttpRequest& request) {
      requests.push_back(request);
      const Reply& reply = replies.at(std::min(requests.size(), replies.size()) - 1);
      if (reply.error) throw *reply.error;
      return reply.response;
    };
    options.sleep = [this](std::chrono::milliseconds d) { sleeps.push_back(d); };
    return Client(options);
  }

  std::string path(std::size_t i = 0) const {
    const std::string& url = requests.at(i).url;
    const auto start = url.find("/api/");
    return url.substr(start, url.find('?') - start);
  }

  std::map<std::string, std::string> query(std::size_t i = 0) const {
    std::map<std::string, std::string> out;
    const std::string& url = requests.at(i).url;
    const auto q = url.find('?');
    if (q == std::string::npos) return out;
    std::stringstream parts(url.substr(q + 1));
    std::string part;
    while (std::getline(parts, part, '&')) {
      const auto eq = part.find('=');
      std::string value;
      const std::string raw = part.substr(eq + 1);
      for (std::size_t k = 0; k < raw.size(); ++k) {
        if (raw[k] == '%') {
          value += static_cast<char>(std::stoi(raw.substr(k + 1, 2), nullptr, 16));
          k += 2;
        } else {
          value += raw[k];
        }
      }
      out[part.substr(0, eq)] = value;
    }
    return out;
  }

  std::string header(const std::string& name, std::size_t i = 0) const {
    for (const auto& [k, v] : requests.at(i).headers)
      if (k == name) return v;
    return "";
  }
};

using Query = std::map<std::string, std::string>;

std::string read_file(const std::string& name) {
  std::ifstream in(std::string(COINLORE_SOURCE_DIR) + "/" + name);
  std::stringstream s;
  s << in.rdbuf();
  return s.str();
}

std::string first_match(const std::string& text, const std::string& pattern) {
  std::smatch m;
  if (!std::regex_search(text, m, std::regex(pattern))) return "<none>";
  return m[1];
}

}  // namespace

TEST(ticker_url_and_decimals) {
  Fake fake;
  fake.replies = {json_reply(R"({"data":[{"id":"90","symbol":"BTC","rank":1,"price_usd":"48277.551052632",
    "max_supply":null,"percent_change_1h":"-0.12","prices":{"EUR":"44000.1","GBP":null}}],
    "meta":{"synced_at":"2026-12-08T10:00:00Z"}})")};
  const auto r = fake.client().ticker({90, 80}, "", {"EUR", "GBP"});
  CHECK_EQ(fake.requests[0].url, std::string("http://api.test/api/v2/ticker/?id=90,80&currencies=EUR,GBP"));
  CHECK_EQ(r.data.size(), 1u);
  const Quote& q = r.data[0];
  CHECK_EQ(q.symbol, std::string("BTC"));
  CHECK_EQ(q.rank, std::optional<int>(1));
  CHECK_EQ(q.price_usd->str(), std::string("48277.551052632"));
  CHECK_EQ(*q.percent_change_1h, Decimal("-0.12"));
  CHECK(!q.max_supply);
  CHECK(!q.price);
  CHECK_EQ(q.prices->size(), 1u);
  CHECK_EQ(q.prices->at("EUR"), Decimal("44000.1"));
  CHECK_EQ(r.meta.synced_at, std::string("2026-12-08T10:00:00Z"));
}

TEST(routes_and_parameters) {
  struct Case {
    std::function<void(const Client&)> call;
    std::string route;
    Query query;
  };
  ScreenerOptions screener;
  screener.max_rsi = 30;
  screener.rating = "bullish";
  const std::vector<Case> cases = {
      {[](auto& c) { c.price({"btc", "eth"}, {"usd", "eur"}, {"market_cap"}); }, "price",
       {{"ids", "btc,eth"}, {"vs", "usd,eur"}, {"include", "market_cap"}}},
      {[](auto& c) { c.search("bitcoin", true); }, "search", {{"q", "bitcoin"}, {"include", "market"}}},
      {[](auto& c) { c.search("a b&c"); }, "search", {{"q", "a b&c"}}},
      {[](auto& c) { c.assets(); }, "assets", {}},
      {[](auto& c) { c.tickers(100, 50, "EUR"); }, "tickers", {{"start", "100"}, {"limit", "50"}, {"currency", "EUR"}}},
      {[](auto& c) { c.tickers(); }, "tickers", {{"start", "0"}, {"limit", "100"}}},
      {[](auto& c) { c.coin_info(90); }, "coin/info", {{"id", "90"}}},
      {[](auto& c) { c.ohlcv(90, 30); }, "coin/ohlcv", {{"coin", "90"}, {"limit", "30"}}},
      {[](auto& c) { c.ohlcv("90"); }, "coin/ohlcv", {{"coin", "90"}}},
      {[](auto& c) { c.history(90, "30m", 10); }, "coin/history", {{"id", "90"}, {"interval", "30m"}, {"limit", "10"}}},
      {[](auto& c) { c.sparklines({"bitcoin", 80}, "30d"); }, "sparklines", {{"ids", "bitcoin,80"}, {"period", "30d"}}},
      {[](auto& c) { c.markets(90); }, "coin/markets", {{"id", "90"}}},
      {[](auto& c) { c.technicals(90); }, "coin/technicals", {{"id", "90"}}},
      {[](auto& c) { c.forecast(90); }, "coin/forecast", {{"id", "90"}}},
      {[](auto& c) { c.liquidity(90); }, "coin/liquidity", {{"id", "90"}}},
      {[](auto& c) { c.performance(90); }, "performance", {{"id", "90"}}},
      {[](auto& c) { c.social_stats(90); }, "coin/social_stats", {{"id", "90"}}},
      {[](auto& c) { c.compare({90, "ethereum"}, 30); }, "compare", {{"ids", "90,ethereum"}, {"days", "30"}}},
      {[](auto& c) { c.currencies(); }, "currencies", {}},
      {[](auto& c) { c.convert("bitcoin", "EUR", Decimal("0.50")); }, "convert",
       {{"from", "bitcoin"}, {"to", "EUR"}, {"amount", "0.5"}}},
      {[](auto& c) { c.convert(90, 80, 2.5); }, "convert", {{"from", "90"}, {"to", "80"}, {"amount", "2.5"}}},
      {[](auto& c) { c.convert(90, "USD"); }, "convert", {{"from", "90"}, {"to", "USD"}}},
      {[](auto& c) { c.sectors(); }, "sectors", {}},
      {[](auto& c) { c.sector("defi", 100, 50); }, "sector", {{"id", "defi"}, {"start", "100"}, {"limit", "50"}}},
      {[](auto& c) { c.exchanges(); }, "exchanges", {}},
      {[](auto& c) { c.exchange(5); }, "exchange", {{"id", "5"}}},
      {[](auto& c) { c.global_market(); }, "global", {}},
      {[](auto& c) { c.fear_and_greed(); }, "fear-and-greed", {}},
      {[](auto& c) { c.movers("7d"); }, "movers", {{"sort", "7d"}}},
      {[&](auto& c) { c.screener(screener); }, "screener",
       {{"max_rsi", "30"}, {"rating", "bullish"}, {"start", "0"}, {"limit", "20"}}},
  };
  const std::vector<std::string> lists = {"search", "assets", "tickers", "coin/ohlcv", "coin/history",
                                          "coin/markets", "currencies", "sectors", "sector", "exchanges", "screener"};
  for (std::size_t i = 0; i < cases.size(); ++i) {
    Fake fake;
    const bool list = std::find(lists.begin(), lists.end(), cases[i].route) != lists.end();
    fake.replies = {json_reply(list ? R"({"data":[]})" : R"({"data":{}})")};
    cases[i].call(fake.client());
    CHECK_EQ(fake.path(), "/api/v2/" + cases[i].route + "/");
    CHECK_EQ(fake.query(), cases[i].query);
  }
}

TEST(price_sparklines_forecast_and_missing_meta) {
  Fake fake;
  fake.replies = {
      json_reply(R"({"data":{"btc":{"id":"90","prices":{"USD":"50000.5"},"market_cap":{"USD":"990000000000"}}},
        "meta":{"not_found":["nope"]}})"),
      json_reply(R"({"period":"24h","interval_seconds":1800,"start_at":1796641200,"currency":"usd",
        "data":{"bitcoin":{"id":"90","prices":[1.5,null,2]}}})"),
      json_reply(R"({"data":{"coin_id":"90","short_term":{"tomorrow":"50000.5","7d":"51000",
        "7d_range":{"low":"49000","high":"53000"}},"long_term":{"2030":"150000"}},"meta":{"model_version":"v3"}})"),
      json_reply(R"({"data":{"coins_count":5}})"),
  };
  const Client client = fake.client();
  const auto p = client.price({"btc", "nope"});
  CHECK_EQ(p.data.at("btc").prices.at("USD"), Decimal("50000.5"));
  CHECK_EQ(p.data.at("btc").market_cap->at("USD"), Decimal("990000000000"));
  CHECK(!p.data.at("btc").volume_24h);
  CHECK_EQ(p.meta.not_found, std::vector<std::string>{"nope"});

  const auto s = client.sparklines({"bitcoin"}, "24h");
  CHECK_EQ(s.interval_seconds, 1800);
  CHECK_EQ(s.start_at, std::int64_t{1796641200});
  const auto& prices = s.data.at("bitcoin").prices;
  CHECK_EQ(prices.size(), 3u);
  CHECK_EQ(prices[0], std::optional<double>(1.5));
  CHECK(!prices[1]);

  const auto f = client.forecast(90);
  CHECK_EQ(*f.data.short_term->tomorrow, Decimal("50000.5"));
  CHECK_EQ(*f.data.short_term->seven_days, Decimal("51000"));
  CHECK_EQ(*f.data.short_term->seven_days_range->high, Decimal("53000"));
  CHECK_EQ(f.data.long_term.at("2030"), Decimal("150000"));
  CHECK_EQ(f.meta.model_version, std::string("v3"));

  const auto g = client.global_market();
  CHECK_EQ(g.data.coins_count, 5);
  CHECK(g.meta.is_null());
}

TEST(technicals_and_performance_in_either_shape) {
  Fake fake;
  fake.replies = {
      json_reply(R"({"id":"90","rating":"sell","signals":{"bullish":2,"neutral":null,"bearish":5},
        "indicators":{"rsi_14":41.5,"macd":null}})"),
      json_reply(R"({"data":{"id":"90","returns":{"7d":1.25,"1y":null}},"meta":{"x":1}})"),
  };
  const Client client = fake.client();
  const auto t = client.technicals(90).data;
  CHECK_EQ(t.rating, std::string("sell"));
  CHECK_EQ(t.signals.bullish, 2);
  CHECK_EQ(t.signals.neutral, 0);
  CHECK_EQ(t.signals.bearish, 5);
  CHECK_EQ(t.indicators.at("rsi_14"), std::optional<double>(41.5));
  CHECK(t.indicators.count("macd") == 1 && !t.indicators.at("macd"));
  const auto p = client.performance(90);
  CHECK_EQ(p.data.returns.at("7d"), std::optional<double>(1.25));
  CHECK_EQ(p.meta["x"], 1);
}

TEST(decimal_precision_and_notation) {
  Fake fake;
  fake.replies = {json_reply(R"({"data":[{"id":"1","price_usd":"0.000000000012345678901234567",
    "total_supply":"123456789012345678901234567890.5","market_cap_usd":"n/a","volume_24h_usd":12.5}]})")};
  const Quote q = fake.client().ticker({1}).data.at(0);
  CHECK_EQ(q.price_usd->str(), std::string("0.000000000012345678901234567"));
  CHECK_EQ(q.total_supply->plain(), std::string("123456789012345678901234567890.5"));
  CHECK(!q.market_cap_usd);
  CHECK_EQ(*q.volume_24h_usd, Decimal("12.5"));
  CHECK_EQ(Decimal("1.50").plain(), std::string("1.5"));
  CHECK_EQ(Decimal("-1.5e-7").plain(), std::string("-0.00000015"));
  CHECK_EQ(Decimal("12e3").plain(), std::string("12000"));
  CHECK_EQ(Decimal("-0.000").plain(), std::string("0"));
  CHECK_EQ(Decimal("007.10"), Decimal("7.1"));
  CHECK_EQ(Decimal("0.25").to_double(), 0.25);
  CHECK(!Decimal::parse("1.2.3"));
  CHECK(!Decimal::parse(""));
  CHECK(!Decimal::parse("."));
  CHECK(!Decimal::parse("1e99999"));
  CHECK_THROWS(std::invalid_argument, Decimal("abc"));
}

TEST(numbers_without_exponents) {
  Fake fake;
  fake.replies = {json_reply(R"({"data":[]})")};
  ScreenerOptions o;
  o.min_volume = 1e21;
  o.min_rsi = 0.0000001;
  o.max_rsi = 30.5;
  o.min_market_cap = -0.0;
  fake.client().screener(o);
  const auto q = fake.query();
  CHECK_EQ(q.at("min_volume"), std::string("1000000000000000000000"));
  CHECK_EQ(q.at("min_rsi"), std::string("0.0000001"));
  CHECK_EQ(q.at("max_rsi"), std::string("30.5"));
  CHECK_EQ(q.at("min_market_cap"), std::string("0"));
  CHECK_EQ(detail::format_double(0.1), std::string("0.1"));
  CHECK_EQ(detail::format_double(123456789.125), std::string("123456789.125"));
  CHECK(!Param(std::nan("")).value());
  CHECK(!Param(std::vector<std::string>{"", ""}).value());
  CHECK_EQ(*Param(true).value(), std::string("true"));
}

TEST(headers_and_urls) {
  Fake fake;
  fake.replies = {json_reply(R"({"data":{}})")};
  Options options;
  options.base_url = "http://mirror.test/";
  options.user_agent = "my-bot/2";
  options.api_key = "secret";
  fake.client(options).global_market();
  CHECK_EQ(fake.requests[0].url, std::string("http://mirror.test/api/v2/global/"));
  CHECK_EQ(fake.header("User-Agent"), std::string("coinlore-crypto-api-cpp/") + version + " my-bot/2");
  CHECK_EQ(fake.header("X-API-Key"), std::string("secret"));
  CHECK_EQ(fake.requests[0].timeout, 10000ms);

  Fake plain;
  plain.replies = {json_reply(R"({"data":{}})")};
  plain.client().global_market();
  CHECK_EQ(plain.header("User-Agent"), std::string("coinlore-crypto-api-cpp/") + version);
  CHECK_EQ(plain.header("X-API-Key"), std::string(""));

  const Client defaults;
  CHECK_EQ(defaults.options().base_url, std::string("https://api.coinlore.net"));
  CHECK_EQ(defaults.url("/search/", {{"q", "a b&c/é"}, {"x", std::nullopt}, {"y", ""}}),
           std::string("https://api.coinlore.net/api/v2/search/?q=a%20b%26c%2F%C3%A9"));
}

TEST(csv_and_raw_calls) {
  Fake fake;
  fake.replies = {{HttpResponse{200, "time,open\r\n", {}}, std::nullopt}, json_reply(R"({"data":{"id":"90"}})")};
  const Client client = fake.client();
  CHECK_EQ(client.get_csv("coin/ohlcv", {{"coin", 90}, {"limit", 2}}), std::string("time,open\r\n"));
  CHECK_EQ(fake.query(), (Query{{"coin", "90"}, {"limit", "2"}, {"format", "csv"}}));
  CHECK_EQ(client.get("coin/info", {{"id", 90}})["data"]["id"], "90");
}

TEST(error_classes) {
  const auto expect = [](int status, const std::string& code, auto tag) {
    using Expected = decltype(tag);
    Fake fake;
    fake.replies = {error_reply(status, code)};
    try {
      fake.client().coin_info(1);
    } catch (const Expected& e) {
      CHECK_EQ(e.status(), status);
      CHECK_EQ(e.code(), code);
      CHECK_EQ(e.api_message(), std::string("Nope."));
      CHECK_EQ(std::string(e.what()), std::to_string(status) + " " + code + ": Nope.");
      return;
    }
    throw TestFailure("no exception for " + code);
  };
  expect(400, "invalid_parameter", InvalidParameterError(0, "", "", ""));
  expect(404, "coin_not_found", NotFoundError(0, "", "", ""));
  expect(404, "forecast_not_available", NotFoundError(0, "", "", ""));
  expect(405, "method_not_allowed", ApiError(0, "", "", ""));
  expect(500, "internal_error", ServerError(0, "", "", ""));

  Fake fake;
  fake.replies = {error_reply(405, "method_not_allowed")};
  try {
    fake.client().coin_info(1);
  } catch (const ServerError&) {
    throw TestFailure("405 is not a server error");
  } catch (const ApiError&) {
  }
}

TEST(non_json_error_and_invalid_json) {
  Fake fake;
  fake.replies = {{HttpResponse{502, "<html>Bad Gateway</html>", {}}, std::nullopt}};
  const auto e = CHECK_THROWS(ServerError, fake.client(Options{.max_retries = 0}).global_market());
  CHECK_EQ(e.code(), std::string(""));
  CHECK_EQ(std::string(e.what()), std::string("502: HTTP 502"));
  CHECK_EQ(e.body(), std::string("<html>Bad Gateway</html>"));

  Fake bad;
  bad.replies = {json_reply("not json")};
  const auto invalid = CHECK_THROWS(Error, bad.client().global_market());
  CHECK(std::string(invalid.what()).find("invalid JSON for global") != std::string::npos);

  Fake wrong;
  wrong.replies = {json_reply(R"({"data":{"not":"a list"}})")};
  const auto unexpected = CHECK_THROWS(Error, wrong.client().assets());
  CHECK(std::string(unexpected.what()).find("unexpected JSON for assets") != std::string::npos);
}

TEST(retries_then_succeeds) {
  Fake fake;
  fake.replies = {error_reply(503, "data_unavailable"), {HttpResponse{502, "", {}}, std::nullopt}, failure(false),
                  json_reply(R"({"data":{"coins_count":5}})")};
  CHECK_EQ(fake.client(Options{.max_retries = 3}).global_market().data.coins_count, 5);
  CHECK_EQ(fake.requests.size(), 4u);
  CHECK_EQ(fake.sleeps.size(), 3u);
}

TEST(gives_up_after_max_retries) {
  Fake fake;
  fake.replies = {error_reply(503, "data_unavailable")};
  CHECK_THROWS(DataUnavailableError, fake.client().global_market());
  CHECK_EQ(fake.requests.size(), 3u);

  Fake limited;
  limited.replies = {error_reply(429, "rate_limited")};
  CHECK_THROWS(RateLimitError, limited.client(Options{.max_retries = 0}).global_market());
  CHECK_EQ(limited.requests.size(), 1u);

  Fake missing;
  missing.replies = {error_reply(404, "coin_not_found")};
  CHECK_THROWS(NotFoundError, missing.client().ticker({999999}));
  CHECK_EQ(missing.requests.size(), 1u);
}

TEST(retry_after_and_backoff) {
  Fake fake;
  fake.replies = {json_reply("{}", 429, {{"retry-after", "3"}}), json_reply(R"({"data":{}})")};
  fake.client().global_market();
  CHECK_EQ(fake.sleeps, std::vector<std::chrono::milliseconds>{3000ms});
  CHECK_EQ(detail::retry_delay(0, " 120 ", 500ms, 0.5), 30000ms);
  CHECK_EQ(detail::retry_delay(0, "0.25", 500ms, 0.5), 250ms);
  for (int attempt = 0; attempt < 8; ++attempt) {
    const auto base = std::min(8000LL, 500LL << attempt);
    CHECK_EQ(detail::retry_delay(attempt, "Wed, 21 Oct 2026 07:28:00 GMT", 500ms, 0.0).count(), base / 2);
    CHECK_EQ(detail::retry_delay(attempt, "", 500ms, 1.0).count(), base);
  }
}

TEST(transport_failures) {
  Fake timeout;
  timeout.replies = {failure(true)};
  const auto e = CHECK_THROWS(ConnectionError, timeout.client(Options{.timeout = 100ms}).global_market());
  CHECK(e.is_timeout());
  CHECK_EQ(timeout.requests.size(), 3u);
  CHECK(std::string(e.what()).find("no response within 100ms") != std::string::npos);

  Fake certificate;
  certificate.replies = {failure(false, true)};
  const auto c = CHECK_THROWS(ConnectionError, certificate.client().global_market());
  CHECK(!c.is_timeout());
  CHECK_EQ(certificate.requests.size(), 1u);
  CHECK(std::string(c.what()).find("boom") != std::string::npos);
}

TEST(curl_transport_unreachable_host) {
  // Port 9 (discard) on localhost has nothing listening on a normal machine or CI runner. Windows takes about two
  // seconds to refuse a connection, so the timeout is generous.
  const Client client(Options{.base_url = "http://127.0.0.1:9", .timeout = 10000ms, .max_retries = 1,
                              .retry_backoff = 1ms});
  const auto e = CHECK_THROWS(ConnectionError, client.global_market());
  CHECK(!e.is_timeout());
}

TEST(each_ticker_follows_next_start) {
  Fake fake;
  fake.replies = {json_reply(R"({"data":[{"id":"1"},{"id":"2"}],"meta":{"next_start":2}})"),
                  json_reply(R"({"data":[{"id":"3"}],"meta":{"next_start":null}})")};
  std::vector<std::string> ids;
  fake.client().each_ticker([&](const Quote& q) { ids.push_back(q.id); }, 2);
  CHECK_EQ(ids, (std::vector<std::string>{"1", "2", "3"}));
  CHECK_EQ(fake.query(1), (Query{{"start", "2"}, {"limit", "2"}}));
}

TEST(paging_stops_when_stuck_early_and_on_errors) {
  Fake stuck;
  stuck.replies = {json_reply(R"({"data":[{"id":"1","rsi_14":25.5,"rating":"buy","sector_ids":["a"]}],
    "meta":{"next_start":0}})")};
  std::vector<ScreenerRow> rows;
  ScreenerOptions o;
  o.max_rsi = 30;
  stuck.client().each_screener_coin(o, [&](const ScreenerRow& r) { rows.push_back(r); });
  CHECK_EQ(rows.size(), 1u);
  CHECK_EQ(rows[0].rsi_14, std::optional<double>(25.5));
  CHECK_EQ(rows[0].rating, std::string("buy"));
  CHECK_EQ(rows[0].sector_ids, std::vector<std::string>{"a"});
  CHECK_EQ(rows[0].id, std::string("1"));
  CHECK_EQ(stuck.requests.size(), 1u);
  CHECK_EQ(stuck.query().at("limit"), std::string("100"));

  Fake early;
  early.replies = {json_reply(R"({"data":[{"id":"1"},{"id":"2"}],"meta":{"next_start":2}})")};
  int seen = 0;
  early.client().each_ticker([&](const Quote&) { return ++seen < 1; });
  CHECK_EQ(seen, 1);
  CHECK_EQ(early.requests.size(), 1u);

  Fake failing;
  failing.replies = {json_reply(R"({"data":[{"id":"1"}],"meta":{"next_start":1}})"), error_reply(404, "sector_not_found")};
  std::vector<std::string> ids;
  CHECK_THROWS(NotFoundError, failing.client().each_sector_coin("defi", [&](const Quote& q) { ids.push_back(q.id); }));
  CHECK_EQ(ids, std::vector<std::string>{"1"});
}

TEST(version_matches_every_manifest) {
  const std::string v = version;
  CHECK_EQ(first_match(read_file("CHANGELOG.md"), R"(\n## (\S+))"), v);
  CHECK_EQ(first_match(read_file("CMakeLists.txt"), R"(VERSION (\d+\.\d+\.\d+))"), v);
  CHECK_EQ(first_match(read_file("conanfile.py"), R"(\n    version = "([^"]+)\")"), v);
  CHECK_EQ(first_match(read_file("vcpkg.json"), R"("version": "([^"]+)\")"), v);
  CHECK_EQ(first_match(read_file("ports/coinlore-crypto-api/vcpkg.json"), R"("version": "([^"]+)\")"), v);
}
