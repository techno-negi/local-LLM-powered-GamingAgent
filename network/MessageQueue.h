#pragma once

#include <functional>
#include <memory>
#include <string>

#include "common/Result.h"

namespace agentic::network {

enum class MqPattern { PubSub, PushPull, RequestReply };
enum class MqBackend { ZeroMq, Nng, Mqtt };

/// Brokerless messaging abstraction for agent-to-agent or decoupled UIs.
/// Backends: ZeroMQ, NNG, MQTT (via mosquitto client).
class IMessageQueue {
public:
    using Handler = std::function<void(const std::string& topic,
                                       const std::string& payload)>;

    virtual ~IMessageQueue() = default;

    virtual Result<void> bind(const std::string& endpoint, MqPattern pattern) = 0;
    virtual Result<void> connect(const std::string& endpoint, MqPattern pattern) = 0;

    virtual Result<void> publish(const std::string& topic, const std::string& payload) = 0;

    /// Handlers run on the queue's receive thread.
    virtual void subscribe(const std::string& topic, Handler handler) = 0;
    virtual void unsubscribe(const std::string& topic) = 0;

    virtual void close() = 0;
};

/// Factory; returns Unavailable if the backend was not compiled in.
Result<std::unique_ptr<IMessageQueue>> make_message_queue(MqBackend backend);

} // namespace agentic::network
