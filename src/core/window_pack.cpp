// window_pack.cpp - merge VAD speech segments into windows for engines that pad their input.
// Why: Whisper encodes a padded 30 s window per call, so one call per short segment wastes most of the work.
#include "window_pack.hpp"

#include <algorithm>

namespace subs {
namespace {

int64_t segment_length(const Placement& p) {
    return p.src_end_ms - p.src_start_ms;
}

// Split any segment longer than one window into window-sized pieces (safety net; the VAD stage
// should already have split long speech at its quietest point).
std::vector<Seg> split_long_segments(const std::vector<Seg>& segs, int64_t max_window_ms) {
    std::vector<Seg> pieces;
    for (const Seg& s : segs) {
        if (s.end_ms <= s.start_ms) continue;
        for (int64_t a = s.start_ms; a < s.end_ms; a += max_window_ms)
            pieces.push_back({a, std::min(a + max_window_ms, s.end_ms)});
    }
    return pieces;
}

// Pause between the window's last segment and the next one, clipped so long silences cost little.
int64_t clipped_gap(const Window& w, const Seg& next, int64_t max_gap_ms) {
    if (w.parts.empty()) return 0;
    const int64_t gap = next.start_ms - w.parts.back().src_end_ms;
    return std::min(std::max<int64_t>(gap, 0), max_gap_ms);
}

void append_piece(Window& w, const Seg& piece, int64_t gap) {
    const int64_t offset = w.duration_ms + gap;
    w.parts.push_back({piece.start_ms, piece.end_ms, offset});
    w.duration_ms = offset + (piece.end_ms - piece.start_ms);
}

bool fits(const Window& w, const Seg& piece, int64_t gap, int64_t max_window_ms) {
    return w.parts.empty() || w.duration_ms + gap + (piece.end_ms - piece.start_ms) <= max_window_ms;
}

}  // namespace

int64_t Window::to_source(int64_t win_ms) const {
    if (parts.empty()) return 0;
    if (win_ms <= parts.front().win_offset_ms) return parts.front().src_start_ms;
    for (size_t i = 0; i < parts.size(); ++i) {
        const Placement& p = parts[i];
        if (win_ms < p.win_offset_ms + segment_length(p)) return p.src_start_ms + (win_ms - p.win_offset_ms);
        const bool in_pause_after = i + 1 < parts.size() && win_ms < parts[i + 1].win_offset_ms;
        if (in_pause_after) return p.src_end_ms;
    }
    return parts.back().src_end_ms;
}

std::vector<Window> pack_windows(const std::vector<Seg>& segs, int64_t max_window_ms, int64_t max_gap_ms) {
    std::vector<Window> out;
    Window cur;
    for (const Seg& piece : split_long_segments(segs, max_window_ms)) {
        int64_t gap = clipped_gap(cur, piece, max_gap_ms);
        if (!fits(cur, piece, gap, max_window_ms)) {
            out.push_back(std::move(cur));
            cur = Window{};
            gap = 0;
        }
        append_piece(cur, piece, gap);
    }
    if (!cur.parts.empty()) out.push_back(std::move(cur));
    return out;
}

}  // namespace subs
