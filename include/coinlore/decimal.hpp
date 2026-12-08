#pragma once

#include <optional>
#include <ostream>
#include <string>
#include <string_view>

namespace coinlore {

/// An exact decimal number, kept as the text the API sent, such as "48277.551052632".
///
/// The API sends prices, market caps, volumes, supplies and percentage changes as decimal strings. Decimal keeps
/// every digit: use str() or plain() for display or for a decimal library, and to_double() for arithmetic where
/// double precision is enough.
class Decimal {
 public:
  /// Zero.
  Decimal();

  /// Parses decimal text such as "48277.55", "-0.12" or "1.5e-7". Throws std::invalid_argument if it is not a number.
  explicit Decimal(std::string_view text);

  /// Parses decimal text, or returns std::nullopt if it is not a number.
  static std::optional<Decimal> parse(std::string_view text);

  /// The text as the API sent it.
  const std::string& str() const noexcept { return text_; }

  /// The value in plain notation, without an exponent, leading zeros or trailing fractional zeros: "1.50" and
  /// "1.5e0" both give "1.5".
  std::string plain() const;

  /// The nearest double.
  double to_double() const;

  /// Equal when the values are equal, whatever their notation.
  friend bool operator==(const Decimal& a, const Decimal& b) { return a.plain() == b.plain(); }
  friend bool operator!=(const Decimal& a, const Decimal& b) { return !(a == b); }

  /// Writes the text as the API sent it.
  friend std::ostream& operator<<(std::ostream& os, const Decimal& d) { return os << d.text_; }

 private:
  std::string text_;
};

}  // namespace coinlore
