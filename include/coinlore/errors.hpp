#pragma once

#include <stdexcept>
#include <string>

namespace coinlore {

/// Base of every exception thrown by this library.
class Error : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

/// The API could not be reached, or did not answer within the timeout.
class ConnectionError : public Error {
 public:
  ConnectionError(const std::string& message, bool timeout) : Error(message), timeout_(timeout) {}

  /// Whether the request timed out.
  bool is_timeout() const noexcept { return timeout_; }

 private:
  bool timeout_;
};

/// The API answered with an HTTP error. what() is "<status> <code>: <message>".
class ApiError : public Error {
 public:
  ApiError(int status, std::string code, std::string message, std::string body);

  /// The HTTP status, such as 404.
  int status() const noexcept { return status_; }
  /// The API's error code, such as coin_not_found, or empty when the response had none.
  const std::string& code() const noexcept { return code_; }
  /// The API's error message, or "HTTP <status>".
  const std::string& api_message() const noexcept { return message_; }
  /// The raw response body.
  const std::string& body() const noexcept { return body_; }

 private:
  int status_;
  std::string code_;
  std::string message_;
  std::string body_;
};

/// HTTP 400: a missing or invalid parameter.
class InvalidParameterError : public ApiError {
 public:
  using ApiError::ApiError;
};

/// HTTP 404: an unknown coin, exchange or sector, or no data, such as technicals_not_available.
class NotFoundError : public ApiError {
 public:
  using ApiError::ApiError;
};

/// HTTP 429: too many requests.
class RateLimitError : public ApiError {
 public:
  using ApiError::ApiError;
};

/// HTTP 5xx.
class ServerError : public ApiError {
 public:
  using ApiError::ApiError;
};

/// HTTP 503: data temporarily unavailable.
class DataUnavailableError : public ServerError {
 public:
  using ServerError::ServerError;
};

/// Thrown by a Transport when a request could not be completed. The client retries it, unless it is a certificate
/// error, and then throws ConnectionError.
class TransportError : public std::runtime_error {
 public:
  TransportError(const std::string& message, bool timeout, bool certificate_error)
      : std::runtime_error(message), timeout_(timeout), certificate_error_(certificate_error) {}

  bool is_timeout() const noexcept { return timeout_; }
  bool is_certificate_error() const noexcept { return certificate_error_; }

 private:
  bool timeout_;
  bool certificate_error_;
};

}  // namespace coinlore
