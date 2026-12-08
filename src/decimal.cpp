#include "coinlore/decimal.hpp"

#include <cctype>
#include <cstdlib>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace coinlore {

namespace {

// [+-] digits [. digits] [e [+-] digits], with at least one digit before the exponent. Exponents are limited so
// that plain() stays small.
bool valid(std::string_view s) {
  std::size_t i = 0;
  const auto digit = [&](std::size_t at) { return at < s.size() && std::isdigit(static_cast<unsigned char>(s[at])); };
  if (i < s.size() && (s[i] == '+' || s[i] == '-')) ++i;
  std::size_t digits = 0;
  while (digit(i)) ++i, ++digits;
  if (i < s.size() && s[i] == '.') {
    ++i;
    while (digit(i)) ++i, ++digits;
  }
  if (digits == 0) return false;
  if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
    ++i;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) ++i;
    std::size_t exponent_digits = 0;
    while (digit(i)) ++i, ++exponent_digits;
    if (exponent_digits == 0 || exponent_digits > 4) return false;
  }
  return i == s.size();
}

}  // namespace

Decimal::Decimal() : text_("0") {}

Decimal::Decimal(std::string_view text) : text_(text) {
  if (!valid(text)) throw std::invalid_argument("not a decimal number: " + std::string(text));
}

std::optional<Decimal> Decimal::parse(std::string_view text) {
  if (!valid(text)) return std::nullopt;
  return Decimal(text);
}

std::string Decimal::plain() const {
  std::size_t i = 0;
  bool negative = false;
  if (text_[i] == '+' || text_[i] == '-') negative = text_[i++] == '-';
  std::string digits;
  long point = -1;
  for (; i < text_.size() && text_[i] != 'e' && text_[i] != 'E'; ++i) {
    if (text_[i] == '.') {
      point = static_cast<long>(digits.size());
    } else {
      digits += text_[i];
    }
  }
  if (point < 0) point = static_cast<long>(digits.size());
  if (i < text_.size()) point += std::strtol(text_.c_str() + i + 1, nullptr, 10);

  std::size_t leading = 0;
  while (leading < digits.size() && digits[leading] == '0') ++leading;
  digits.erase(0, leading);
  point -= static_cast<long>(leading);
  while (!digits.empty() && digits.back() == '0') digits.pop_back();
  if (digits.empty()) return "0";

  std::string out = negative ? "-" : "";
  const long size = static_cast<long>(digits.size());
  if (point <= 0) {
    out += "0." + std::string(static_cast<std::size_t>(-point), '0') + digits;
  } else if (point >= size) {
    out += digits + std::string(static_cast<std::size_t>(point - size), '0');
  } else {
    out += digits.substr(0, static_cast<std::size_t>(point)) + "." + digits.substr(static_cast<std::size_t>(point));
  }
  return out;
}

double Decimal::to_double() const {
  std::istringstream in(text_);
  in.imbue(std::locale::classic());
  double value = 0;
  in >> value;
  return value;
}

}  // namespace coinlore
