#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

#include "common/Result.h"
#include "common/Types.h"

namespace agentic::agent { class ToolRegistry; }

namespace agentic::network {

/// A read-only resource exposed to MCP clients (resources/list, resources/read).
struct McpResource {
    std::string uri;                          ///< e.g. "agent://memory/summary"
    std::string name;
    std::string description;
    std::string mime_type = "text/plain";
    std::function<Result<std::string>()> read;
};

/// Exposes the agent's tools and resources to external MCP clients
/// (e.g. Claude Desktop, Cursor). Supports stdio, HTTP/SSE, WebSocket.
///
/// Handles the MCP methods: initialize, ping, tools/list, tools/call,
/// resources/list, resources/read (JSON-RPC 2.0 framing via JsonRpcDispatcher).
class McpServer {
public:
    enum class TransportKind { Stdio, HttpSse, WebSocket };

    struct Options {
        TransportKind transport   = TransportKind::WebSocket;
        std::string   bind_host   = "127.0.0.1";
        std::uint16_t port        = 18802;
        std::string   bearer_token;           ///< optional auth; empty = open (localhost only!)
        std::string   server_name = "agentic";
        std::string   server_version = "0.1.0";
    };

    McpServer(std::shared_ptr<agent::ToolRegistry> tools, Options opts);
    ~McpServer();

    McpServer(const McpServer&)            = delete;
    McpServer& operator=(const McpServer&) = delete;

    /// Register before or after start(); clients are notified of list changes.
    Result<void> add_resource(McpResource resource);
    bool         remove_resource(const std::string& uri);

    Result<void> start();
    void         stop();
    bool         is_running() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::network
