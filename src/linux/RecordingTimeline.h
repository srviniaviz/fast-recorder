#pragma once

#include <cstdint>
#include <mutex>
#include <optional>
#include <vector>

namespace fastrecord::linux_desktop {

// Maps pipeline time to file time by removing the pauses. Audio reaches the
// muxer some milliseconds late, so past pauses must stay available.
class RecordingTimeline final {
public:
    void pause(std::uint64_t now) {
        std::scoped_lock lock(m_mutex);
        if (m_pauses.empty() || m_pauses.back().end) {
            m_pauses.push_back({now, std::nullopt});
        }
    }

    void resume(std::uint64_t now) {
        std::scoped_lock lock(m_mutex);
        if (!m_pauses.empty() && !m_pauses.back().end) {
            m_pauses.back().end = now;
        }
    }

    // Nothing when the instant falls inside a pause.
    std::optional<std::uint64_t> map(std::uint64_t time) const {
        std::scoped_lock lock(m_mutex);
        std::uint64_t paused = 0;
        for (const auto& pause : m_pauses) {
            if (time < pause.start) {
                break;
            }
            if (!pause.end || time < *pause.end) {
                return std::nullopt;
            }
            paused += *pause.end - pause.start;
        }
        return time - paused;
    }

private:
    struct Pause {
        std::uint64_t start;
        std::optional<std::uint64_t> end;
    };

    mutable std::mutex m_mutex;
    std::vector<Pause> m_pauses;
};

} // namespace fastrecord::linux_desktop
