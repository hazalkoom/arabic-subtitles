// window_pack.cpp - merge VAD speech segments into windows for engines that pad their input.
// Why: Whisper encodes a padded 30 s window per call, so one call per short segment wastes most of the work.
#include "window_pack.hpp"

#include <algorithm>

namespace subs {
namespace {

int64_t segment_length(const Placement& p) {
    return p.src_end_ms - p.src_start_ms;
}

bool ordered(const std::vector<Seg>& segs) {
    int64_t previous_end_ms = 0;
    for (const Seg& s : segs) {
        if (s.start_ms < previous_end_ms || s.end_ms < s.start_ms) return false;
        previous_end_ms = s.end_ms;
    }
    return true;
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

void place(std::vector<Window>& out, const Seg& piece, int64_t max_window_ms, int64_t max_gap_ms) {
    if (out.empty()) out.emplace_back();
    const int64_t gap = clipped_gap(out.back(), piece, max_gap_ms);
    const int64_t remaining_ms = max_window_ms - out.back().duration_ms;
    if (gap > remaining_ms || piece.end_ms - piece.start_ms > remaining_ms - gap) {
        out.emplace_back();
        append_piece(out.back(), piece, 0);
        return;
    }
    append_piece(out.back(), piece, gap);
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
    if (max_window_ms <= 0 || max_gap_ms < 0 || !ordered(segs)) return out;
    // Split as we go to avoid a second list of pieces. Advance by the remaining length on the last
    // iteration so even a 5 ms segment ending at INT64_MAX splits safely into 3 ms and 2 ms.
    for (const Seg& s : segs) {
        int64_t start_ms = s.start_ms;
        while (start_ms < s.end_ms) {
            const int64_t end_ms = start_ms + std::min(max_window_ms, s.end_ms - start_ms);
            place(out, {start_ms, end_ms}, max_window_ms, max_gap_ms);
            start_ms = end_ms;
        }
    }
    return out;
}

}  // namespace subs
