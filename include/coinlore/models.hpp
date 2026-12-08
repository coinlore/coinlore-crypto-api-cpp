#pragma once

// Shapes of the API v2 responses, checked against the live API. Prices, volumes, supplies and percentage changes are
// decimal strings in the API and exact Decimal values here. A field the API leaves out or sends as null is empty:
// an empty string, an empty container or std::nullopt.

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "coinlore/decimal.hpp"

namespace coinlore {

/// A token contract address on a chain.
struct Contract {
  /// The chain, such as ethereum.
  std::string chain;
  /// The contract address.
  std::string address;
};
void from_json(const nlohmann::json& j, Contract& out);

/// A group of coins, such as decentralized-exchange, with its totals.
struct Sector {
  /// Sector ID.
  std::string id;
  /// Display name.
  std::string name;
  /// Member count.
  int coins = 0;
  /// Total market cap in USD.
  std::optional<double> market_cap;
  /// Total 24-hour volume in USD.
  std::optional<double> volume_24h;
  /// 24-hour change in percent.
  std::optional<double> change_24h;
};
void from_json(const nlohmann::json& j, Sector& out);

/// A coin's market data, as returned by ticker, tickers, sector and movers.
struct Quote {
  /// CoinLore's coin ID, such as "90" for Bitcoin.
  std::string id;
  /// Ticker symbol, such as BTC.
  std::string symbol;
  /// Display name.
  std::string name;
  /// URL slug, such as bitcoin.
  std::string nameid;
  /// Rank by market cap.
  std::optional<int> rank;
  /// Price in USD.
  std::optional<Decimal> price_usd;
  /// Price in BTC.
  std::optional<Decimal> price_btc;
  /// Price change over 1 hour, in percent.
  std::optional<Decimal> percent_change_1h;
  /// Price change over 24 hours, in percent.
  std::optional<Decimal> percent_change_24h;
  /// Price change over 7 days, in percent.
  std::optional<Decimal> percent_change_7d;
  /// Market cap in USD.
  std::optional<Decimal> market_cap_usd;
  /// 24-hour trading volume in USD.
  std::optional<Decimal> volume_24h_usd;
  /// Circulating supply.
  std::optional<Decimal> circulating_supply;
  /// Total supply.
  std::optional<Decimal> total_supply;
  /// Maximum supply; empty when unlimited or unknown.
  std::optional<Decimal> max_supply;
  /// Price in the requested currency.
  std::optional<Decimal> price;
  /// Market cap in the requested currency.
  std::optional<Decimal> market_cap;
  /// 24-hour volume in the requested currency.
  std::optional<Decimal> volume_24h;
  /// Prices in the requested currencies, keyed by uppercase code.
  std::optional<std::map<std::string, Decimal>> prices;
};
void from_json(const nlohmann::json& j, Quote& out);

/// A coin matching the screener filters: a Quote with technical fields.
struct ScreenerRow : Quote {
  /// 24-hour volume change in percent.
  std::optional<Decimal> volume_change_24h;
  /// The coin's sector IDs.
  std::vector<std::string> sector_ids;
  /// Daily RSI(14).
  std::optional<double> rsi_14;
  /// Daily technical rating.
  std::string rating;
  /// Unix time of the technical data.
  std::optional<std::int64_t> technical_updated_at;
};
void from_json(const nlohmann::json& j, ScreenerRow& out);

/// Metadata of quote lists. Pagination fields are set by paged routes.
struct QuoteMeta {
  /// Time of the price snapshot, ISO 8601.
  std::string synced_at;
  /// Offset of this page.
  std::optional<int> start;
  /// Page size.
  std::optional<int> limit;
  /// Total number of results.
  std::optional<int> total;
  /// Start of the next page; empty at the end.
  std::optional<int> next_start;
  /// The requested currency.
  std::string currency;
  /// The requested currency's rate per USD.
  std::optional<Decimal> rate_per_usd;
  /// The sector, for sector pages.
  std::optional<Sector> sector;
  /// Sort field, for the screener.
  std::string sort;
  /// Sort order, for the screener.
  std::string order;
};
void from_json(const nlohmann::json& j, QuoteMeta& out);

/// One coin's prices, keyed by uppercase currency code.
struct PriceEntry {
  /// CoinLore's coin ID.
  std::string id;
  /// Ticker symbol.
  std::string symbol;
  /// Display name.
  std::string name;
  /// URL slug.
  std::string nameid;
  /// Prices keyed by uppercase currency code, such as USD.
  std::map<std::string, Decimal> prices;
  /// Market caps, when include has market_cap.
  std::optional<std::map<std::string, Decimal>> market_cap;
  /// 24-hour volumes, when include has volume_24h.
  std::optional<std::map<std::string, Decimal>> volume_24h;
  /// 24-hour change in percent, when include has change_24h.
  std::optional<Decimal> percent_change_24h;
};
void from_json(const nlohmann::json& j, PriceEntry& out);

/// Metadata of price. not_found lists identifiers that matched no coin.
struct PriceMeta {
  /// Time of the price snapshot.
  std::string synced_at;
  /// The currencies returned.
  std::vector<std::string> vs;
  /// Identifiers that matched no coin.
  std::vector<std::string> not_found;
};
void from_json(const nlohmann::json& j, PriceMeta& out);

/// A coin found by search.
struct SearchResult {
  /// CoinLore's coin ID.
  std::string id;
  /// Ticker symbol.
  std::string symbol;
  /// Display name.
  std::string name;
  /// URL slug.
  std::string nameid;
  /// Rank by market cap.
  std::optional<int> rank;
  /// Logo URL.
  std::string logo;
  /// coin or token.
  std::string type;
  /// Price in USD, with include_market.
  std::optional<Decimal> price_usd;
  /// 24-hour change in percent, with include_market.
  std::optional<Decimal> percent_change_24h;
  /// Unix time of the price, with include_market.
  std::optional<std::int64_t> updated_at;
  /// Contract addresses, when found by address.
  std::vector<Contract> contracts;
};
void from_json(const nlohmann::json& j, SearchResult& out);

/// An entry of the asset directory.
struct Asset {
  /// CoinLore's coin ID.
  std::string id;
  /// Ticker symbol.
  std::string symbol;
  /// Display name.
  std::string name;
  /// URL slug.
  std::string nameid;
  /// Rank by market cap.
  std::optional<int> rank;
};
void from_json(const nlohmann::json& j, Asset& out);

/// A coin's details.
struct CoinInfo {
  /// CoinLore's coin ID.
  std::string id;
  /// Ticker symbol.
  std::string symbol;
  /// Display name.
  std::string name;
  /// URL slug.
  std::string nameid;
  /// Rank by market cap.
  std::optional<int> rank;
  /// Logo URL.
  std::string logo;
  /// Official website.
  std::string website;
  /// Twitter / X account.
  std::string twitter;
  /// Block explorer.
  std::string explorer;
  /// Token contracts.
  std::vector<Contract> contracts;
  /// All-time high in USD.
  std::optional<Decimal> ath;
  /// Date of the all-time high.
  std::string ath_date;
  /// Circulating supply.
  std::optional<Decimal> circulating_supply;
  /// Total supply.
  std::optional<Decimal> total_supply;
  /// Maximum supply.
  std::optional<Decimal> max_supply;
  /// Launch date, when known.
  std::string startdate;
  /// Platform chain for tokens, when known.
  std::string platform;
  /// The coin's sector IDs.
  std::vector<std::string> sector_ids;
  /// First recorded price in USD.
  std::optional<Decimal> first_price;
  /// Date of the first recorded price.
  std::string first_price_date;
};
void from_json(const nlohmann::json& j, CoinInfo& out);

/// A daily USD OHLCV candle.
struct Candle {
  /// The day, ISO 8601 UTC.
  std::string time;
  /// Opening price.
  std::optional<Decimal> open;
  /// Highest price.
  std::optional<Decimal> high;
  /// Lowest price.
  std::optional<Decimal> low;
  /// Closing price.
  std::optional<Decimal> close;
  /// Volume in USD.
  std::optional<Decimal> volume;
};
void from_json(const nlohmann::json& j, Candle& out);

/// A USD price at a time.
struct PricePoint {
  /// The time, ISO 8601 UTC.
  std::string time;
  /// Price in USD.
  std::optional<Decimal> price;
};
void from_json(const nlohmann::json& j, PricePoint& out);

/// A USD price series, one point per interval from Sparklines::start_at. An empty entry is a gap.
struct Sparkline {
  /// CoinLore's coin ID.
  std::string id;
  /// Prices, one per interval.
  std::vector<std::optional<double>> prices;
};
void from_json(const nlohmann::json& j, Sparkline& out);

/// The sparklines response: series keyed by each identifier as given.
struct Sparklines {
  /// The period, such as 7d.
  std::string period;
  /// Seconds between points.
  int interval_seconds = 0;
  /// Unix time of the first point.
  std::int64_t start_at = 0;
  /// Always usd.
  std::string currency;
  /// Series keyed by each identifier as given.
  std::map<std::string, Sparkline> data;
};
void from_json(const nlohmann::json& j, Sparklines& out);

/// A trading pair of a coin.
struct Market {
  /// Exchange name.
  std::string name;
  /// Base symbol.
  std::string base;
  /// Quote symbol.
  std::string quote;
  /// Price in the quote currency.
  std::optional<Decimal> price;
  /// Price in USD.
  std::optional<Decimal> price_usd;
  /// Volume in the base currency.
  std::optional<Decimal> volume;
  /// Volume in USD.
  std::optional<Decimal> volume_usd;
  /// Last update.
  std::string time;
};
void from_json(const nlohmann::json& j, Market& out);

/// Counts of bullish, neutral and bearish signals.
struct Signals {
  /// Bullish signals.
  int bullish = 0;
  /// Neutral signals.
  int neutral = 0;
  /// Bearish signals.
  int bearish = 0;
};
void from_json(const nlohmann::json& j, Signals& out);

/// A coin's daily technical rating: strong_buy, buy, neutral, sell or strong_sell.
struct Technicals {
  /// CoinLore's coin ID.
  std::string id;
  /// The interval, such as 1d.
  std::string interval;
  /// strong_buy, buy, neutral, sell or strong_sell.
  std::string rating;
  /// Signal counts.
  Signals signals;
  /// Indicators such as rsi_14, macd, sma_50, sma_200, ema_20 and adx_14.
  std::map<std::string, std::optional<double>> indicators;
  /// Unix time of the rating.
  std::optional<std::int64_t> updated_at;
};
void from_json(const nlohmann::json& j, Technicals& out);

/// A low-high price range.
struct PriceRange {
  /// Low end.
  std::optional<Decimal> low;
  /// High end.
  std::optional<Decimal> high;
};
void from_json(const nlohmann::json& j, PriceRange& out);

/// Tomorrow and 7-day projections.
struct ShortTermForecast {
  /// Projected price tomorrow.
  std::optional<Decimal> tomorrow;
  /// Projected price in 7 days.
  std::optional<Decimal> seven_days;
  /// Projected 7-day range.
  std::optional<PriceRange> seven_days_range;
};
void from_json(const nlohmann::json& j, ShortTermForecast& out);

/// CoinLore's model price projections. They are model output, not guaranteed prices.
struct Forecast {
  /// CoinLore's coin ID.
  std::string coin_id;
  /// Ticker symbol.
  std::string symbol;
  /// Always USD.
  std::string currency;
  /// Tomorrow and 7-day projections.
  std::optional<ShortTermForecast> short_term;
  /// Projections keyed by year, such as "2030".
  std::map<std::string, Decimal> long_term;
};
void from_json(const nlohmann::json& j, Forecast& out);

/// Metadata of forecast.
struct ForecastMeta {
  /// The model version.
  std::string model_version;
  /// When the forecast was made.
  std::string generated_at;
  /// The forecast disclaimer.
  std::string disclaimer;
  /// The forecast page on coinlore.com.
  std::string source_url;
};
void from_json(const nlohmann::json& j, ForecastMeta& out);

/// Liquidity rating and market counts.
struct LiquidityRating {
  /// high, medium, low, very_low or none.
  std::string rating;
  /// Exchanges with recent trades.
  int active_exchanges = 0;
  /// Pairs with recent trades.
  int active_pairs = 0;
};
void from_json(const nlohmann::json& j, LiquidityRating& out);

/// Freshness of a coin's market data.
struct DataQuality {
  /// normal, warning, stale or no_data.
  std::string status;
  /// Whether the data is stale.
  bool is_stale = false;
};
void from_json(const nlohmann::json& j, DataQuality& out);

/// A coin's liquidity rating and data quality.
struct Liquidity {
  /// CoinLore's coin ID.
  std::string coin_id;
  /// Ticker symbol.
  std::string symbol;
  /// Rating and counts.
  std::optional<LiquidityRating> rating;
  /// Data freshness.
  std::optional<DataQuality> data_quality;
};
void from_json(const nlohmann::json& j, Liquidity& out);

/// Metadata of liquidity.
struct LiquidityMeta {
  /// When the data was computed.
  std::string data_as_of;
  /// The coin page on coinlore.com.
  std::string source_url;
};
void from_json(const nlohmann::json& j, LiquidityMeta& out);

/// A coin's returns and risk measures, in percent.
struct Performance {
  /// CoinLore's coin ID.
  std::string id;
  /// Returns keyed by 7d, 30d, 90d, 1y and ytd.
  std::map<std::string, std::optional<double>> returns;
  /// Distance below the all-time high.
  std::optional<double> ath_drawdown_pct;
  /// Annualized 30-day volatility.
  std::optional<double> volatility_30d_annualized_pct;
  /// Time of the price used.
  std::string price_synced_at;
  /// Last daily close used.
  std::string closes_through;
};
void from_json(const nlohmann::json& j, Performance& out);

/// The result of convert.
struct Conversion {
  /// The source coin.
  nlohmann::json from;
  /// The target coin or currency.
  nlohmann::json to;
  /// The amount converted.
  std::optional<Decimal> amount;
  /// The result.
  std::optional<Decimal> converted_amount;
  /// Units of to per unit of from.
  std::optional<Decimal> rate;
};
void from_json(const nlohmann::json& j, Conversion& out);

/// A supported currency and its rate per USD.
struct Currency {
  /// Currency code, such as EUR.
  std::string code;
  /// Units per USD.
  std::optional<Decimal> rate_per_usd;
};
void from_json(const nlohmann::json& j, Currency& out);

/// An entry of the exchange directory.
struct Exchange {
  /// Exchange ID.
  std::string id;
  /// Display name.
  std::string name;
  /// URL slug.
  std::string name_id;
  /// 24-hour volume in USD.
  std::optional<Decimal> volume_usd;
  /// Pairs with recent trades.
  int active_pairs = 0;
  /// Website.
  std::string url;
  /// Country.
  std::string country;
};
void from_json(const nlohmann::json& j, Exchange& out);

/// Total market cap and volume, dominance and 24-hour changes.
struct GlobalMarket {
  /// Number of coins.
  int coins_count = 0;
  /// Number of active markets.
  int active_markets = 0;
  /// Total market cap in USD.
  std::optional<Decimal> total_mcap;
  /// Total 24-hour volume in USD.
  std::optional<Decimal> total_volume;
  /// Bitcoin dominance in percent.
  std::optional<Decimal> btc_d;
  /// Ethereum dominance in percent.
  std::optional<Decimal> eth_d;
  /// 24-hour market cap change in percent.
  std::optional<Decimal> mcap_change;
  /// 24-hour volume change in percent.
  std::optional<Decimal> volume_change;
  /// Average 24-hour price change in percent.
  std::optional<Decimal> avg_change_percent;
  /// All-time high of total volume.
  std::optional<Decimal> volume_ath;
  /// All-time high of total market cap.
  std::optional<Decimal> mcap_ath;
};
void from_json(const nlohmann::json& j, GlobalMarket& out);

/// The Crypto Fear & Greed Index, 0 to 100.
struct FearAndGreed {
  /// 0 (extreme fear) to 100 (extreme greed).
  int value = 0;
  /// Such as Fear or Greed.
  std::string classification;
  /// When the index was observed.
  std::string observed_at;
};
void from_json(const nlohmann::json& j, FearAndGreed& out);

/// The biggest winners and losers.
struct Movers {
  /// Biggest gainers.
  std::vector<Quote> winners;
  /// Biggest losers.
  std::vector<Quote> losers;
};
void from_json(const nlohmann::json& j, Movers& out);

}  // namespace coinlore
