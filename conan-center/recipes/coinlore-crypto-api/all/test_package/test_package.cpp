// Builds and links against the package without calling the network.
#include <coinlore/crypto_api.hpp>
#include <iostream>

int main() {
  coinlore::Client client;
  std::cout << "coinlore-crypto-api " << coinlore::version << ": " << client.url("ticker", {{"id", 90}}) << "\n";
  std::cout << coinlore::Decimal("48277.5500").plain() << "\n";
  return 0;
}
