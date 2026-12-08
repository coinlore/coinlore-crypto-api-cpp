#include <exception>
#include <iostream>

#include "test.hpp"

std::vector<TestCase>& test_registry() {
  static std::vector<TestCase> tests;
  return tests;
}

int main() {
  int failed = 0;
  for (const auto& test : test_registry()) {
    try {
      test.run();
      std::cout << "ok      " << test.name << "\n";
    } catch (const std::exception& e) {
      ++failed;
      std::cout << "FAILED  " << test.name << "\n        " << e.what() << "\n";
    }
  }
  std::cout << test_registry().size() - static_cast<std::size_t>(failed) << " passed, " << failed << " failed\n";
  return failed == 0 ? 0 : 1;
}
