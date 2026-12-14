#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "common/Result.h"
#include "common/Types.h"

namespace agentic::inference {

using TokenId = std::int32_t;

/// Model loading parameters (maps onto llama_model_params / llama_context_params).
struct ModelParams {
    std::string   path;                       ///< GGUF file
    std::uint32_t n_ctx        = 4096;
    std::uint32_t n_batch      = 512;
    int           n_threads    = 0;           ///< 0 = auto-detect
    int           n_gpu_layers = 0;
    bool          use_mmap     = true;
    bool          use_mlock    = false;
    bool          embeddings   = false;       ///< also enable embedding output
    std::string   chat_template;              ///< empty = use the model's built-in template
};

struct SamplingParams {
    float         temperature    = 0.7f;
    float         top_p          = 0.95f;
    int           top_k          = 40;
    float         min_p          = 0.05f;
    float         repeat_penalty = 1.1f;
    int           repeat_last_n  = 64;
    std::uint32_t seed           = 0xFFFFFFFFu;   ///< LLAMA_DEFAULT_SEED = random
    int           max_tokens     = 1024;
    std::vector<std::string> stop;                ///< stop sequences
    std::string   grammar;                        ///< optional GBNF (e.g. force valid tool-call JSON)
};

struct ModelInfo {
    std::string   name;
    std::string   architecture;
    std::uint64_t n_params       = 0;
    std::uint32_t n_ctx_train    = 0;
    std::uint32_t n_embd         = 0;
    std::size_t   vocab_size     = 0;
    bool          has_chat_template = false;
};

struct GenerationResult {
    std::string  text;
    FinishReason finish_reason = FinishReason::Stop;
    TokenUsage   usage;
    double       tokens_per_second = 0.0;
};

/// Streaming callback: receives each decoded text piece.
/// Return false to stop generation early.
using TokenCallback = std::function<bool(std::string_view piece)>;

/// Abstract inference backend. Keeps the rest of the system independent of llama.cpp
/// (tests can supply a mock; other runtimes can be added later).
///
/// Thread-safety: implementations are NOT required to be thread-safe;
/// callers serialise access (the AgentLoop does).
class LLMEngine {
public:
    virtual ~LLMEngine() = default;

    // --- lifecycle -----------------------------------------------------------
    virtual Result<void> load(const ModelParams& params) = 0;
    virtual void         unload() = 0;
    virtual bool         is_loaded() const noexcept = 0;
    virtual Result<ModelInfo> model_info() const = 0;

    // --- prompt handling -----------------------------------------------------
    /// Render messages with the model's chat template (llama_chat_apply_template).
    virtual Result<std::string> apply_chat_template(const std::vector<Message>& messages,
                                                    bool add_generation_prompt = true) const = 0;

    virtual Result<std::vector<TokenId>> tokenize(const std::string& text,
                                                  bool add_special   = true,
                                                  bool parse_special = true) const = 0;
    virtual Result<std::string>          detokenize(const std::vector<TokenId>& tokens) const = 0;
    virtual Result<std::size_t>          count_tokens(const std::string& text) const = 0;
    virtual std::uint32_t                context_size() const noexcept = 0;

    // --- generation ----------------------------------------------------------
    /// Generates a completion for an already-rendered prompt.
    /// `on_token` (optional) streams pieces; `cancel` is polled between tokens.
    virtual Result<GenerationResult> generate(const std::string&      prompt,
                                              const SamplingParams&   sampling,
                                              TokenCallback           on_token = {},
                                              const CancellationToken& cancel  = {}) = 0;

    /// Drops the KV cache (start a fresh sequence).
    virtual void reset_context() = 0;

    // --- embeddings ----------------------------------------------------------
    virtual Result<std::vector<float>> embed(const std::string& text) = 0;
};

/// llama.cpp-backed implementation (pimpl keeps <llama.h> out of every includer).
class LlamaCppEngine final : public LLMEngine {
public:
    LlamaCppEngine();
    ~LlamaCppEngine() override;

    LlamaCppEngine(const LlamaCppEngine&)            = delete;
    LlamaCppEngine& operator=(const LlamaCppEngine&) = delete;

    Result<void> load(const ModelParams& params) override;
    void         unload() override;
    bool         is_loaded() const noexcept override;
    Result<ModelInfo> model_info() const override;

    Result<std::string> apply_chat_template(const std::vector<Message>& messages,
                                            bool add_generation_prompt = true) const override;
    Result<std::vector<TokenId>> tokenize(const std::string& text,
                                          bool add_special   = true,
                                          bool parse_special = true) const override;
    Result<std::string>          detokenize(const std::vector<TokenId>& tokens) const override;
    Result<std::size_t>          count_tokens(const std::string& text) const override;
    std::uint32_t                context_size() const noexcept override;

    Result<GenerationResult> generate(const std::string&      prompt,
                                      const SamplingParams&   sampling,
                                      TokenCallback           on_token = {},
                                      const CancellationToken& cancel  = {}) override;
    void reset_context() override;

    Result<std::vector<float>> embed(const std::string& text) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

/// Factory so callers can depend on the interface only.
std::unique_ptr<LLMEngine> make_llama_engine();

} // namespace agentic::inference
