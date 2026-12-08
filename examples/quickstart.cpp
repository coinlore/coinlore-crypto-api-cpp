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
