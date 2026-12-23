#pragma once

#include <unistd.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace fastrecord::linux_desktop {

// Owns the PipeWire connection returned by the desktop portal.
class PipeWireRemote final {
public:
    explicit PipeWireRemote(int fd) : m_fd(fd) {}
    ~PipeWireRemote() {
        if (m_fd >= 0) {
            close(m_fd);
        }
    }
    PipeWireRemote(const PipeWireRemote&) = delete;
    PipeWireRemote& operator=(const PipeWireRemote&) = delete;
    int fd() const noexcept { return m_fd; }

private:
    int m_fd{-1};
};

// A screen or window shared with the app. Each consumer needs its own remote.
struct CaptureStream {
    std::shared_ptr<PipeWireRemote> remote;
    std::uint32_t nodeId{0};
};

struct CaptureRegion {
    int x{0};
    int y{0};
    int width{0};
    int height{0};
};

// Lets the UI thread move a running window recording to another window. The
// recording worker polls take() between frames.
class CaptureRetarget final {
public:
    void request(CaptureStream stream) {
        std::scoped_lock lock(m_mutex);
        m_pending = std::move(stream);
        m_settled = false;
    }

    std::optional<CaptureStream> take() {
        std::scoped_lock lock(m_mutex);
        return std::exchange(m_pending, std::nullopt);
    }

    // The worker no longer uses the previous stream, so it can be closed.
    void settle() {
        std::scoped_lock lock(m_mutex);
        m_settled = !m_pending;
    }

    bool settled() {
        std::scoped_lock lock(m_mutex);
        return m_settled;
    }

private:
    std::mutex m_mutex;
    std::optional<CaptureStream> m_pending;
    bool m_settled{true};
};

} // namespace fastrecord::linux_desktop
