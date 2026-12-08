#pragma once

// Lenient readers from JSON into the models: a missing, null or mistyped field leaves the target empty.

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "coinlore/decimal.hpp"

namespace coinlore::detail {

using nlohmann::json;

// The value of key, or nullptr when j is not an object or the key is missing or null.
inline const json* field(const json& j, const char* key) {
  if (!j.is_object()) return nullptr;
  const auto it = j.find(key);
  if (it == j.end() || it->is_null()) return nullptr;
  return &*it;
}

// Each value() reads v into out and returns whether v had the right type.
bool value(const json& v, std::string& out);
bool value(const json& v, Decimal& out);
bool value(const json& v, std::optional<Decimal>& out);
bool value(const json& v, int& out);
bool value(const json& v, std::int64_t& out);
bool value(const json& v, double& out);
bool value(const json& v, bool& out);
bool value(const json& v, json& out);
template <class T>
bool value(const json& v, std::optional<T>& out);
template <class T>
bool value(const json& v, std::vector<T>& out);
template <class T>
bool value(const json& v, std::map<std::string, T>& out);
template <class T>
auto value(const json& v, T& out) -> decltype(from_json(v, out), bool());

template <class T>
bool value(const json& v, std::optional<T>& out) {
  out.reset();
  if (v.is_null()) return true;
  T item{};
  if (!value(v, item)) return false;
  out = std::move(item);
  return true;
}

template <class T>
bool value(const json& v, std::vector<T>& out) {
  out.clear();
  if (!v.is_array()) return false;
  for (const auto& element : v) {
    T item{};
    if (value(element, item)) out.push_back(std::move(item));
  }
  return true;
}

template <class T>
bool value(const json& v, std::map<std::string, T>& out) {
  out.clear();
  if (!v.is_object()) return false;
  for (const auto& [key, element] : v.items()) {
    T item{};
    if (value(element, item)) out.emplace(key, std::move(item));
  }
  return true;
}

template <class T>
auto value(const json& v, T& out) -> decltype(from_json(v, out), bool()) {
  if (!v.is_object()) return false;
  from_json(v, out);
  return true;
}

template <class T>
void read(const json& j, const char* key, T& out) {
  if (const json* v = field(j, key)) value(*v, out);
}

}  // namespace coinlore::detail
