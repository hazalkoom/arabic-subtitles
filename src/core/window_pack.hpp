// window_pack.hpp - merge VAD speech segments into windows for engines that pad their input (Whisper).
// Pure logic. A window is a concatenation of speech segments with each pause clipped to kMaxGapMs,
// so the engine sees continuous speech and we can map every time in the window back to the source file.
#pragma once
#include <cstdint>
#include <vector>

namespace subs {

struct Seg {
    int64_t start_ms;
    int64_t end_ms;
};  // speech in the source file

struct Placement {  // where one source segment sits inside a window
    int64_t src_start_ms;
    int64_t src_end_ms;
    int64_t win_offset_ms;  // start of this segment inside the window
};

struct Window {
    std::vector<Placement> parts;
    int64_t duration_ms = 0;  // length of the packed audio
    int64_t src_start() const { return parts.empty() ? 0 : parts.front().src_start_ms; }
    int64_t src_end() const { return parts.empty() ? 0 : parts.back().src_end_ms; }
    // Map a time inside the window to a time in the source file. Times inside a clipped pause map to the
    // end of the previous segment.
    int64_t to_source(int64_t win_ms) const;
};

constexpr int64_t kMaxWindowMs = 28000;  // leave 2 s of headroom under Whisper's 30 s
constexpr int64_t kMaxGapMs = 400;       // a pause longer than this is clipped to this

/// Pack ordered, non-overlapping source intervals in milliseconds, ignoring zero-length intervals.
/// Split speech at max_window_ms and clip pauses to max_gap_ms. Return no windows for an invalid
/// interval, negative gap limit, nonpositive window limit or no speech.
std::vector<Window> pack_windows(const std::vector<Seg>& segs, int64_t max_window_ms = kMaxWindowMs,
                                 int64_t max_gap_ms = kMaxGapMs);

}  // namespace subs
