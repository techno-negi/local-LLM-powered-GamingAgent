#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

#include "common/Logger.h"
#include "common/Result.h"
#include "common/Types.h"

namespace agentic {

/// LLM runtime settings (maps onto inference::ModelParams / SamplingParams).
struct InferenceConfig {
    std::string   model_path;                 ///< GGUF file
    std::uint32_t n_ctx        = 4096;
    std::uint32_t n_batch      = 512;
    int           n_threads    = 0;           ///< 0 = auto
    int           n_gpu_layers = 0;
    bool          use_mmap     = true;
    bool          use_mlock    = false;

    // Default sampling
    float         temperature    = 0.7f;
    float         top_p          = 0.95f;
    int           top_k          = 40;
    float         min_p          = 0.05f;
    float         repeat_penalty = 1.1f;
    int           max_tokens     = 1024;
};

/// Agent runtime / orchestration settings.
struct AgentConfig {
    std::string system_prompt          = "You are a helpful local assistant.";
    int         max_iterations         = 8;
    int         max_tool_calls_per_turn = 8;
    std::chrono::milliseconds tool_timeout{30000};
    bool        parallel_tool_calls    = false;
    std::size_t memory_top_k           = 5;
    float       memory_min_score       = 0.25f;
    std::uint32_t context_reserve_tokens = 512;   ///< left free for the reply
};

struct StorageConfig {
    std::filesystem::path db_path = "agentic.db";
    std::size_t embedding_dim     = 384;
    bool        wal               = true;
    int         busy_timeout_ms   = 5000;
};

struct NetworkConfig {
    // Native WebSocket API for first-party UIs
    bool          ws_enabled = true;
    std::string   ws_host    = "127.0.0.1";
    std::uint16_t ws_port    = 18801;

    // MCP server for external clients
    bool          mcp_enabled      = false;
    std::string   mcp_transport    = "websocket";   ///< "stdio" | "http_sse" | "websocket"
    std::string   mcp_host         = "127.0.0.1";
    std::uint16_t mcp_port         = 18802;
    std::string   mcp_bearer_token;                  ///< empty = no auth

    // Brokerless queue (agent-to-agent / decoupled UIs)
    bool          mq_enabled  = false;
    std::string   mq_backend  = "zeromq";            ///< "zeromq" | "nng" | "mqtt"
    std::string   mq_endpoint = "tcp://127.0.0.1:18803";
};

/// Logging settings (forward-declared in common/Logger.h; consumed by init_logging()).
struct LogConfig {
    LogLevel              level          = LogLevel::Info;
    bool                  console        = true;
    bool                  color          = true;
    std::filesystem::path file_path;                         ///< empty = no file sink
    std::size_t           max_file_bytes = 10u * 1024u * 1024u;
    int                   max_files      = 3;
};

/// Root configuration. Plain data + load/save/validate helpers.
struct Config {
    InferenceConfig inference;
    AgentConfig     agent;
    StorageConfig   storage;
    NetworkConfig   network;
    LogConfig       log;

    /// Load a JSON file; missing keys keep their defaults.
    static Result<Config> load_file(const std::filesystem::path& path);
    static Result<Config> from_json(const Json& j);

    Json         to_json() const;
    Result<void> save_file(const std::filesystem::path& path) const;

    /// Override fields from environment variables, e.g. AGENTIC_INFERENCE_MODEL_PATH.
    void apply_env_overrides(const std::string& prefix = "AGENTIC_");

    /// Cross-field sanity checks (model file exists, ports differ, ...).
    Result<void> validate() const;
};

} // namespace agentic
