#pragma once

#include "linux/CaptureStream.h"

#include <gio/gio.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace fastrecord::linux_desktop {

enum class SharedSource : std::uint32_t {
    Monitor = 1,
    Window = 2,
};

struct SharedScreen {
    std::uint32_t nodeId{0};
    // Position of the monitor on the desktop, when the compositor reports it.
    bool hasPosition{false};
    int x{0};
    int y{0};
    // Reopens the same screen without asking; valid once.
    std::string restoreToken;
};

// A screen or window the user shared through xdg-desktop-portal. On Wayland
// this is the only way to capture, and the system itself shows the picker.
// All callbacks run on the thread that created the session.
class ScreenCastSession final : public std::enable_shared_from_this<ScreenCastSession> {
public:
    enum class Outcome { Shared, Cancelled, Failed };
    using ReadyCallback = std::function<void(Outcome, const std::string& error)>;

    explicit ScreenCastSession(GDBusConnection* bus);
    ~ScreenCastSession();
    ScreenCastSession(const ScreenCastSession&) = delete;
    ScreenCastSession& operator=(const ScreenCastSession&) = delete;

    // An empty restore token always asks. Only monitor choices are remembered.
    void open(SharedSource source, std::string restoreToken, ReadyCallback ready);

    const SharedScreen& screen() const noexcept { return m_screen; }

    // Opens a new PipeWire connection; each consumer needs its own.
    CaptureStream openStream(std::string& error);

    // Called when the user or the compositor ends the sharing.
    void onClosed(std::function<void()> callback) { m_closed = std::move(callback); }

private:
    using ResponseHandler = std::function<void(GVariant* results)>;

    // Calls a portal method whose answer arrives in a Request object.
    void request(
        const char* method,
        const std::function<GVariant*(const std::string& token)>& parameters,
        ResponseHandler handler);
    void createSession();
    void selectSources();
    void startSession();
    void finish(Outcome outcome, const std::string& error = {});
    void unsubscribeResponse();

    static void handleResponse(
        GDBusConnection*, const gchar*, const gchar*, const gchar*, const gchar*,
        GVariant* parameters, gpointer data);
    static void handleClosed(
        GDBusConnection*, const gchar*, const gchar*, const gchar*, const gchar*,
        GVariant* parameters, gpointer data);

    GDBusConnection* m_bus{nullptr};
    SharedSource m_source{SharedSource::Monitor};
    std::string m_restoreToken;
    std::string m_sessionHandle;
    SharedScreen m_screen;
    ReadyCallback m_ready;
    ResponseHandler m_responseHandler;
    std::function<void()> m_closed;
    guint m_responseSubscription{0};
    guint m_closedSubscription{0};
};

} // namespace fastrecord::linux_desktop
