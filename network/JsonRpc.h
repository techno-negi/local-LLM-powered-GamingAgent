#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "common/Result.h"
#include "common/Types.h"   // Json

namespace agentic::network {

/// Standard JSON-RPC 2.0 error codes.
namespace jsonrpc_error {
inline constexpr int ParseError     = -32700;
inline constexpr int InvalidRequest = -32600;
inline constexpr int MethodNotFound = -32601;
inline constexpr int InvalidParams  = -32602;
inline constexpr int InternalError  = -32603;
} // namespace jsonrpc_error

/// Minimal JSON-RPC 2.0 envelope (works with WebSocket and stdio transports).
struct JsonRpcRequest {
    Json        id;       // null for notifications
    std::string method;
    Json        params;
};

struct JsonRpcResponse {
    Json id;
    Json result;
    Json error;           // null on success
};

struct JsonRpcNotification {
    std::string method;
    Json        params;
};

/// Parser/serializer helpers.
class JsonRpc {
public:
    static std::optional<JsonRpcRequest>      parse_request(const std::string& raw);
    static std::optional<JsonRpcNotification> parse_notification(const std::string& raw);

    static std::string serialize_result(Json id, Json result);
    static std::string serialize_error(Json id, int code, const std::string& message);
    static std::string serialize_notification(const std::string& method, Json params);
};

/// Routes parsed requests to registered handlers and builds the wire response.
/// Thread-safe; handlers may be registered while serving.
class JsonRpcDispatcher {
public:
    /// Return the result value, or an Error (mapped to a JSON-RPC error object).
    using MethodHandler       = std::function<Result<Json>(const Json& params,
                                                           const std::string& client_id)>;
    using NotificationHandler = std::function<void(const Json& params,
                                                   const std::string& client_id)>;

    JsonRpcDispatcher();
    ~JsonRpcDispatcher();

    JsonRpcDispatcher(const JsonRpcDispatcher&)            = delete;
    JsonRpcDispatcher& operator=(const JsonRpcDispatcher&) = delete;

    void register_method(std::string name, MethodHandler handler);
    void register_notification(std::string name, NotificationHandler handler);

    /// Handles one raw inbound message.
    /// Returns the serialized response, or std::nullopt for notifications.
    std::optional<std::string> handle(const std::string& client_id, const std::string& raw) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::network
