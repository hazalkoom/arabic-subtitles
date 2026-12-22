// engine.hpp - the one interface every speech engine implements (ADR-1). C++17.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "status.hpp"

namespace subs {

enum class License {
    Permissive,
    ShareAlike,
    NonCommercial
};  // NonCommercial adapters must never be linked in a release

struct EngineCaps {
    std::string id;  // "whisper-medium-dialect-q5_0", "moonshine-tiny-ar-int8"
    bool streaming = false;
    bool word_times = false;  // false: the line builder interpolates by character count
    bool confidence = false;  // false: the polish pass must use text heuristics only
    bool pads_input = false;  // true (Whisper): cost is per window, not per second, so pack windows
    int max_window_ms = 28000;
    int ram_mb_est = 0;
    License license = License::Permissive;
};

struct Token {
    std::string text;
    int64_t t0_ms = -1, t1_ms = -1;  // relative to the window start; -1 when the engine has no word times
    float p = -1.f;                  // probability; -1 when unknown
};

struct Hypothesis {
    std::vector<Token> tokens;
    std::string text;
    float avg_logprob = 0.f;
    bool hit_token_cap = false;  // generation did not stop on its own
    bool repetition = false;     // the loop guard fired
    int64_t decode_ms = 0;
};

struct Window16k {  // 16 kHz mono float PCM, one packed window
    const float* pcm = nullptr;
    size_t n = 0;
    int64_t src_start_ms = 0;
    const std::string* prompt = nullptr;  // glossary / carry-over text; engines may ignore it
};

class CancelToken {
public:
    virtual ~CancelToken() = default;
    virtual bool cancelled() const = 0;
};

class IAsrStream {  // live mode
public:
    virtual ~IAsrStream() = default;
    virtual Status push(const float* pcm16k, size_t n) = 0;  // feed audio as it arrives
    virtual bool poll(std::string& partial, bool& is_final, int64_t& t0_ms) = 0;
};

class IAsrEngine {
public:
    virtual ~IAsrEngine() = default;
    virtual EngineCaps caps() const = 0;
    virtual Status load(const std::string& model_path, int threads, bool use_gpu) = 0;
    virtual Status transcribe(const Window16k& w, Hypothesis& out, const CancelToken& cancel) = 0;  // file mode
    virtual std::unique_ptr<IAsrStream> open_stream() = 0;  // nullptr if !caps().streaming
    virtual void unload() = 0;
};

}  // namespace subs
