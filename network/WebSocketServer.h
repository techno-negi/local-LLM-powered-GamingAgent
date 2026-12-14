#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

#include "network/Transport.h"

namespace agentic::network {

/// WebSocket server implementing ITransport.
/// Concrete backends: Drogon (async, preferred for scale),
/// cpp-httplib (simple, thread-per-connection), or Boost.Beast (custom).
/// Pick the backend in the .cpp; this header stays backend-agnostic.
class WebSocketServer final : public ITransport {
public:
    WebSocketServer();
    ~WebSocketServer() override;

    WebSocketServer(const WebSocketServer&)            = delete;
    WebSocketServer& operator=(const WebSocketServer&) = delete;

    Result<void> start(std::uint16_t port, const std::string& bind_host = "127.0.0.1") override;
    void         stop() override;

    Result<void> send(const std::string& client_id, const std::string& payload) override;
    Result<void> broadcast(const std::string& payload) override;

    void        disconnect(const std::string& client_id) override;
    std::size_t client_count() const override;

    void set_on_connect(ConnectCallback cb)       override;
    void set_on_message(MessageCallback cb)       override;
    void set_on_disconnect(DisconnectCallback cb) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace agentic::network
