#pragma once

#include <cassert>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

namespace agentic {

/// Coarse error categories shared by every layer.
enum class ErrorCode {
    Unknown = 1,
    InvalidArgument,
    NotFound,
    AlreadyExists,
    Io,
    Timeout,
    Cancelled,
    Parse,
    Protocol,
    Unauthorized,
    Unavailable,
    Database,
    Model,
    Tool,
    NotImplemented,
    Internal,
};

inline const char* to_string(ErrorCode c) noexcept {
    switch (c) {
        case ErrorCode::Unknown:         return "unknown";
        case ErrorCode::InvalidArgument: return "invalid_argument";
        case ErrorCode::NotFound:        return "not_found";
        case ErrorCode::AlreadyExists:   return "already_exists";
        case ErrorCode::Io:              return "io";
        case ErrorCode::Timeout:         return "timeout";
        case ErrorCode::Cancelled:       return "cancelled";
        case ErrorCode::Parse:           return "parse";
        case ErrorCode::Protocol:        return "protocol";
        case ErrorCode::Unauthorized:    return "unauthorized";
        case ErrorCode::Unavailable:     return "unavailable";
        case ErrorCode::Database:        return "database";
        case ErrorCode::Model:           return "model";
        case ErrorCode::Tool:            return "tool";
        case ErrorCode::NotImplemented:  return "not_implemented";
        case ErrorCode::Internal:        return "internal";
    }
    return "unknown";
}

struct Error {
    ErrorCode   code = ErrorCode::Unknown;
    std::string message;

    Error() = default;
    Error(ErrorCode c, std::string m) : code(c), message(std::move(m)) {}
};

/// Value-or-Error. A tiny std::expected stand-in for C++17.
/// Implicitly constructible from either T or Error:
///     Result<int> f() { if (bad) return Error{ErrorCode::Parse, "nope"}; return 42; }
template <typename T>
class [[nodiscard]] Result {
    static_assert(!std::is_same_v<T, Error>, "Result<Error> is not supported");
    static_assert(!std::is_reference_v<T>,   "Result<T&> is not supported");

public:
    Result(T value) : data_(std::in_place_index<0>, std::move(value)) {}
    Result(Error error) : data_(std::in_place_index<1>, std::move(error)) {}

    bool has_value() const noexcept { return data_.index() == 0; }
    explicit operator bool() const noexcept { return has_value(); }

    T& value() & { assert(has_value()); return std::get<0>(data_); }
    const T& value() const& { assert(has_value()); return std::get<0>(data_); }
    T&& value() && { assert(has_value()); return std::get<0>(std::move(data_)); }

    T& operator*() & { return value(); }
    const T& operator*() const& { return value(); }
    T* operator->() { return &value(); }
    const T* operator->() const { return &value(); }

    const Error& error() const { assert(!has_value()); return std::get<1>(data_); }

    template <typename U>
    T value_or(U&& fallback) const& {
        return has_value() ? std::get<0>(data_) : static_cast<T>(std::forward<U>(fallback));
    }

private:
    std::variant<T, Error> data_;
};

/// Specialisation for operations that return nothing on success.
template <>
class [[nodiscard]] Result<void> {
public:
    Result() = default;
    Result(Error error) : error_(std::move(error)) {}

    bool has_value() const noexcept { return !error_.has_value(); }
    explicit operator bool() const noexcept { return has_value(); }

    const Error& error() const { assert(!has_value()); return *error_; }

private:
    std::optional<Error> error_;
};

/// Early-return on failure (propagates the Error to the caller's Result type):
///     AGENTIC_TRY(db.exec("..."));
#define AGENTIC_TRY(expr)                              \
    do {                                               \
        auto&& agentic_try_result_ = (expr);           \
        if (!agentic_try_result_) {                    \
            return agentic_try_result_.error();        \
        }                                              \
    } while (0)

} // namespace agentic
