#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

#include "common/Result.h"

namespace agentic::network {

/// A raw transport channel (WebSocket, UDS, ZeroMQ, ...).
/// Transports carry opaque framed messages; JSON-RPC framing lives above.
class ITransport {
public:
    /// Fired when a client connects.
    using ConnectCallback    = std::function<void(const std::string& client_id)>;
    /// Fired for each inbound message.
    using MessageCallback    = std::function<void(const std::string& client_id,
                                                  const std::string& payload)>;
    /// Fired when a client disconnects.
    using DisconnectCallback = std::function<void(const std::string& client_id)>;

    virtual ~ITransport() = default;

    virtual Result<void> start(std::uint16_t port,
                               const std::string& bind_host = "127.0.0.1") = 0;
    virtual void         stop() = 0;

    virtual Result<void> send(const std::string& client_id,
                              const std::string& payload) = 0;
    virtual Result<void> broadcast(const std::string& payload) = 0;

    virtual void        disconnect(const std::string& client_id) = 0;
    virtual std::size_t client_count() const = 0;

    /// Set callbacks before start(). They may be invoked from transport threads.
    virtual void set_on_connect(ConnectCallback cb)       = 0;
    virtual void set_on_message(MessageCallback cb)       = 0;
    virtual void set_on_disconnect(DisconnectCallback cb) = 0;
};

} // namespace agentic::network
