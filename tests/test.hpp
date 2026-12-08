#pragma once

// A minimal test runner, so the tests need nothing beyond the library's own dependencies.

#include <functional>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

struct TestCase {
  const char* name;
  void (*run)();
};

std::vector<TestCase>& test_registry();

struct TestFailure : std::runtime_error {
  using std::runtime_error::runtime_error;
};

template <class T, class = void>
struct printable : std::false_type {};
template <class T>
struct printable<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>> : std::true_type {};

template <class T>
std::string show(const T& value) {
  if constexpr (printable<T>::value) {
    std::ostringstream os;
    os << value;
    return os.str();
  } else {
    return "?";
  }
}

template <class T>
std::string show(const std::optional<T>& value) {
  return value ? show(*value) : "nullopt";
}

inline std::string where(const char* file, int line) { return std::string(file) + ":" + std::to_string(line) + ": "; }

#define TEST(name)                                                                                   \
  static void name();                                                                                \
  static const bool name##_registered = (test_registry().push_back({#name, name}), true);            \
  static void name()

#define CHECK(condition)                                                                             \
  do {                                                                                               \
    if (!(condition)) throw TestFailure(where(__FILE__, __LINE__) + "CHECK(" #condition ")");        \
  } while (0)

#define CHECK_EQ(actual, expected)                                                                   \
  do {                                                                                               \
    const auto actual_ = (actual);                                                                   \
    const auto expected_ = (expected);                                                               \
    if (!(actual_ == expected_))                                                                     \
      throw TestFailure(where(__FILE__, __LINE__) + #actual " == " #expected ": got " + show(actual_) + \
                        ", expected " + show(expected_));                                            \
  } while (0)

#define CHECK_THROWS(type, expression)                                                               \
  [&]() -> type {                                                                                    \
    try {                                                                                            \
      expression;                                                                                    \
    } catch (const type& e) {                                                                        \
      return e;                                                                                      \
    }                                                                                                \
    throw TestFailure(where(__FILE__, __LINE__) + "expected " #type " from " #expression);           \
  }()
