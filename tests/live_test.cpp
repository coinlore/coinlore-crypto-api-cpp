// Calls the real API. Run with: COINLORE_LIVE=1 ctest --test-dir build -R live --output-on-failure

#include <algorithm>
#include <cstdlib>
#include <string>

#include "coinlore/crypto_api.hpp"
#include "test.hpp"

using namespace coinlore;

namespace {

bool enabled() {
  const char* live = std::getenv("COINLORE_LIVE");
  return live && std::string(live) == "1";
}

Client client() {
  Options options;
  if (const char* base = std::getenv("COINLORE_BASE_URL")) options.base_url = base;
  return Client(options);
}

}  // namespace

TEST(live_quotes) {
  if (!enabled()) return;
  const Client c = client();
  const Quote q = c.ticker({90}).data.at(0);
  CHECK_EQ(q.symbol, std::string("BTC"));
  CHECK_EQ(q.rank, std::optional<int>(1));
  CHECK(q.price_usd->to_double() > 0);
  const auto page = c.tickers(0, 2);
  CHECK_EQ(page.data.size(), 2u);
  CHECK_EQ(page.meta.next_start, std::optional<int>(2));
  const auto btc = c.price({"btc"}, {"usd", "eur"}, {"market_cap"}).data.at("btc");
  CHECK(btc.prices.count("EUR") == 1);
  CHECK(btc.market_cap->count("USD") == 1);
  int count = 0;
  c.each_ticker([&](const Quote&) { return ++count < 5; }, 2);
  CHECK_EQ(count, 5);
}

TEST(live_every_route) {
  if (!enabled()) return;
  const Client c = client();
  CHECK(!c.search("bitcoin", true).data.empty());
  CHECK(c.assets().data.size() > 1000);
  CHECK_EQ(c.coin_info(90).data.symbol, std::string("BTC"));
  CHECK(c.ohlcv(90, 2).data.front().close);
  CHECK_EQ(c.history(90, "", 2).data.size(), 2u);
  CHECK(c.sparklines({"bitcoin"}, "24h").data.at("bitcoin").prices.size() > 10);
  CHECK(!c.markets(90).data.empty());
  CHECK(!c.technicals(90).data.rating.empty());
  CHECK(c.forecast(90).data.short_term->tomorrow);
  CHECK(!c.liquidity(90).data.rating->rating.empty());
  CHECK(!c.performance(90).data.returns.empty());
  c.social_stats(90);
  CHECK(c.compare({90, 80}, 30).data.contains("coins"));
  const auto currencies = c.currencies().data;
  CHECK(std::any_of(currencies.begin(), currencies.end(), [](const Currency& x) { return x.code == "EUR"; }));
  CHECK(c.convert("bitcoin", "EUR", Decimal("0.5")).data.converted_amount->to_double() > 0);
  CHECK(c.global_market().data.coins_count > 0);
  const int fng = c.fear_and_greed().data.value;
  CHECK(fng >= 0 && fng <= 100);
  CHECK(!c.movers().data.winners.empty());
  ScreenerOptions o;
  o.min_market_cap = 1e9;
  o.limit = 5;
  CHECK(!c.screener(o).data.empty());
}

TEST(live_sectors_exchanges_csv_and_errors) {
  if (!enabled()) return;
  const Client c = client();
  const std::string sector = c.sectors().data.at(0).id;
  CHECK(c.sector(sector, 0, 2).meta.sector);
  const std::string exchange = c.exchanges().data.at(0).id;
  CHECK(!c.exchange(exchange).data.empty());
  const std::string csv = c.get_csv("coin/ohlcv", {{"coin", 90}, {"limit", 2}});
  CHECK_EQ(csv.rfind("time,", 0), 0u);
  const auto e = CHECK_THROWS(NotFoundError, c.coin_info(999999999));
  CHECK_EQ(e.code(), std::string("coin_not_found"));
  CHECK_THROWS(InvalidParameterError, c.ticker({"abc"}));
}
