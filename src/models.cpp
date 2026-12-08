// Generated together with include/coinlore/models.hpp.
#include "coinlore/models.hpp"

#include "read.hpp"

namespace coinlore {

void from_json(const nlohmann::json& j, Contract& out) {
  detail::read(j, "chain", out.chain);
  detail::read(j, "address", out.address);
}

void from_json(const nlohmann::json& j, Sector& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "name", out.name);
  detail::read(j, "coins", out.coins);
  detail::read(j, "market_cap", out.market_cap);
  detail::read(j, "volume_24h", out.volume_24h);
  detail::read(j, "change_24h", out.change_24h);
}

void from_json(const nlohmann::json& j, Quote& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "symbol", out.symbol);
  detail::read(j, "name", out.name);
  detail::read(j, "nameid", out.nameid);
  detail::read(j, "rank", out.rank);
  detail::read(j, "price_usd", out.price_usd);
  detail::read(j, "price_btc", out.price_btc);
  detail::read(j, "percent_change_1h", out.percent_change_1h);
  detail::read(j, "percent_change_24h", out.percent_change_24h);
  detail::read(j, "percent_change_7d", out.percent_change_7d);
  detail::read(j, "market_cap_usd", out.market_cap_usd);
  detail::read(j, "volume_24h_usd", out.volume_24h_usd);
  detail::read(j, "circulating_supply", out.circulating_supply);
  detail::read(j, "total_supply", out.total_supply);
  detail::read(j, "max_supply", out.max_supply);
  detail::read(j, "price", out.price);
  detail::read(j, "market_cap", out.market_cap);
  detail::read(j, "volume_24h", out.volume_24h);
  detail::read(j, "prices", out.prices);
}

void from_json(const nlohmann::json& j, ScreenerRow& out) {
  from_json(j, static_cast<Quote&>(out));
  detail::read(j, "volume_change_24h", out.volume_change_24h);
  detail::read(j, "sector_ids", out.sector_ids);
  detail::read(j, "rsi_14", out.rsi_14);
  detail::read(j, "rating", out.rating);
  detail::read(j, "technical_updated_at", out.technical_updated_at);
}

void from_json(const nlohmann::json& j, QuoteMeta& out) {
  detail::read(j, "synced_at", out.synced_at);
  detail::read(j, "start", out.start);
  detail::read(j, "limit", out.limit);
  detail::read(j, "total", out.total);
  detail::read(j, "next_start", out.next_start);
  detail::read(j, "currency", out.currency);
  detail::read(j, "rate_per_usd", out.rate_per_usd);
  detail::read(j, "sector", out.sector);
  detail::read(j, "sort", out.sort);
  detail::read(j, "order", out.order);
}

void from_json(const nlohmann::json& j, PriceEntry& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "symbol", out.symbol);
  detail::read(j, "name", out.name);
  detail::read(j, "nameid", out.nameid);
  detail::read(j, "prices", out.prices);
  detail::read(j, "market_cap", out.market_cap);
  detail::read(j, "volume_24h", out.volume_24h);
  detail::read(j, "percent_change_24h", out.percent_change_24h);
}

void from_json(const nlohmann::json& j, PriceMeta& out) {
  detail::read(j, "synced_at", out.synced_at);
  detail::read(j, "vs", out.vs);
  detail::read(j, "not_found", out.not_found);
}

void from_json(const nlohmann::json& j, SearchResult& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "symbol", out.symbol);
  detail::read(j, "name", out.name);
  detail::read(j, "nameid", out.nameid);
  detail::read(j, "rank", out.rank);
  detail::read(j, "logo", out.logo);
  detail::read(j, "type", out.type);
  detail::read(j, "price_usd", out.price_usd);
  detail::read(j, "percent_change_24h", out.percent_change_24h);
  detail::read(j, "updated_at", out.updated_at);
  detail::read(j, "contracts", out.contracts);
}

void from_json(const nlohmann::json& j, Asset& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "symbol", out.symbol);
  detail::read(j, "name", out.name);
  detail::read(j, "nameid", out.nameid);
  detail::read(j, "rank", out.rank);
}

void from_json(const nlohmann::json& j, CoinInfo& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "symbol", out.symbol);
  detail::read(j, "name", out.name);
  detail::read(j, "nameid", out.nameid);
  detail::read(j, "rank", out.rank);
  detail::read(j, "logo", out.logo);
  detail::read(j, "website", out.website);
  detail::read(j, "twitter", out.twitter);
  detail::read(j, "explorer", out.explorer);
  detail::read(j, "contracts", out.contracts);
  detail::read(j, "ath", out.ath);
  detail::read(j, "ath_date", out.ath_date);
  detail::read(j, "circulating_supply", out.circulating_supply);
  detail::read(j, "total_supply", out.total_supply);
  detail::read(j, "max_supply", out.max_supply);
  detail::read(j, "startdate", out.startdate);
  detail::read(j, "platform", out.platform);
  detail::read(j, "sector_ids", out.sector_ids);
  detail::read(j, "first_price", out.first_price);
  detail::read(j, "first_price_date", out.first_price_date);
}

void from_json(const nlohmann::json& j, Candle& out) {
  detail::read(j, "time", out.time);
  detail::read(j, "open", out.open);
  detail::read(j, "high", out.high);
  detail::read(j, "low", out.low);
  detail::read(j, "close", out.close);
  detail::read(j, "volume", out.volume);
}

void from_json(const nlohmann::json& j, PricePoint& out) {
  detail::read(j, "time", out.time);
  detail::read(j, "price", out.price);
}

void from_json(const nlohmann::json& j, Sparkline& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "prices", out.prices);
}

void from_json(const nlohmann::json& j, Sparklines& out) {
  detail::read(j, "period", out.period);
  detail::read(j, "interval_seconds", out.interval_seconds);
  detail::read(j, "start_at", out.start_at);
  detail::read(j, "currency", out.currency);
  detail::read(j, "data", out.data);
}

void from_json(const nlohmann::json& j, Market& out) {
  detail::read(j, "name", out.name);
  detail::read(j, "base", out.base);
  detail::read(j, "quote", out.quote);
  detail::read(j, "price", out.price);
  detail::read(j, "price_usd", out.price_usd);
  detail::read(j, "volume", out.volume);
  detail::read(j, "volume_usd", out.volume_usd);
  detail::read(j, "time", out.time);
}

void from_json(const nlohmann::json& j, Signals& out) {
  detail::read(j, "bullish", out.bullish);
  detail::read(j, "neutral", out.neutral);
  detail::read(j, "bearish", out.bearish);
}

void from_json(const nlohmann::json& j, Technicals& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "interval", out.interval);
  detail::read(j, "rating", out.rating);
  detail::read(j, "signals", out.signals);
  detail::read(j, "indicators", out.indicators);
  detail::read(j, "updated_at", out.updated_at);
}

void from_json(const nlohmann::json& j, PriceRange& out) {
  detail::read(j, "low", out.low);
  detail::read(j, "high", out.high);
}

void from_json(const nlohmann::json& j, ShortTermForecast& out) {
  detail::read(j, "tomorrow", out.tomorrow);
  detail::read(j, "7d", out.seven_days);
  detail::read(j, "7d_range", out.seven_days_range);
}

void from_json(const nlohmann::json& j, Forecast& out) {
  detail::read(j, "coin_id", out.coin_id);
  detail::read(j, "symbol", out.symbol);
  detail::read(j, "currency", out.currency);
  detail::read(j, "short_term", out.short_term);
  detail::read(j, "long_term", out.long_term);
}

void from_json(const nlohmann::json& j, ForecastMeta& out) {
  detail::read(j, "model_version", out.model_version);
  detail::read(j, "generated_at", out.generated_at);
  detail::read(j, "disclaimer", out.disclaimer);
  detail::read(j, "source_url", out.source_url);
}

void from_json(const nlohmann::json& j, LiquidityRating& out) {
  detail::read(j, "rating", out.rating);
  detail::read(j, "active_exchanges", out.active_exchanges);
  detail::read(j, "active_pairs", out.active_pairs);
}

void from_json(const nlohmann::json& j, DataQuality& out) {
  detail::read(j, "status", out.status);
  detail::read(j, "is_stale", out.is_stale);
}

void from_json(const nlohmann::json& j, Liquidity& out) {
  detail::read(j, "coin_id", out.coin_id);
  detail::read(j, "symbol", out.symbol);
  detail::read(j, "liquidity", out.rating);
  detail::read(j, "data_quality", out.data_quality);
}

void from_json(const nlohmann::json& j, LiquidityMeta& out) {
  detail::read(j, "data_as_of", out.data_as_of);
  detail::read(j, "source_url", out.source_url);
}

void from_json(const nlohmann::json& j, Performance& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "returns", out.returns);
  detail::read(j, "ath_drawdown_pct", out.ath_drawdown_pct);
  detail::read(j, "volatility_30d_annualized_pct", out.volatility_30d_annualized_pct);
  detail::read(j, "price_synced_at", out.price_synced_at);
  detail::read(j, "closes_through", out.closes_through);
}

void from_json(const nlohmann::json& j, Conversion& out) {
  detail::read(j, "from", out.from);
  detail::read(j, "to", out.to);
  detail::read(j, "amount", out.amount);
  detail::read(j, "converted_amount", out.converted_amount);
  detail::read(j, "rate", out.rate);
}

void from_json(const nlohmann::json& j, Currency& out) {
  detail::read(j, "code", out.code);
  detail::read(j, "rate_per_usd", out.rate_per_usd);
}

void from_json(const nlohmann::json& j, Exchange& out) {
  detail::read(j, "id", out.id);
  detail::read(j, "name", out.name);
  detail::read(j, "name_id", out.name_id);
  detail::read(j, "volume_usd", out.volume_usd);
  detail::read(j, "active_pairs", out.active_pairs);
  detail::read(j, "url", out.url);
  detail::read(j, "country", out.country);
}

void from_json(const nlohmann::json& j, GlobalMarket& out) {
  detail::read(j, "coins_count", out.coins_count);
  detail::read(j, "active_markets", out.active_markets);
  detail::read(j, "total_mcap", out.total_mcap);
  detail::read(j, "total_volume", out.total_volume);
  detail::read(j, "btc_d", out.btc_d);
  detail::read(j, "eth_d", out.eth_d);
  detail::read(j, "mcap_change", out.mcap_change);
  detail::read(j, "volume_change", out.volume_change);
  detail::read(j, "avg_change_percent", out.avg_change_percent);
  detail::read(j, "volume_ath", out.volume_ath);
  detail::read(j, "mcap_ath", out.mcap_ath);
}

void from_json(const nlohmann::json& j, FearAndGreed& out) {
  detail::read(j, "value", out.value);
  detail::read(j, "classification", out.classification);
  detail::read(j, "observed_at", out.observed_at);
}

void from_json(const nlohmann::json& j, Movers& out) {
  detail::read(j, "winners", out.winners);
  detail::read(j, "losers", out.losers);
}

}  // namespace coinlore
