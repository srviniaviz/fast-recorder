#pragma once

#include <gtk/gtk.h>

#include <functional>
#include <string>

typedef struct _AppIndicator AppIndicator;

namespace fastrecord::linux_desktop {

enum class TrayState { Idle, Recording, Paused };

struct TrayActions {
    std::function<void()> show;
    std::function<void()> toggleRecording;
    std::function<void()> togglePause;
    std::function<void()> openFolder;
    std::function<void()> about;
    std::function<void()> quit;
};

// StatusNotifierItem icon. KDE shows it natively; GNOME needs the AppIndicator
// extension, so the app must stay usable without it.
class Tray final {
public:
    explicit Tray(TrayActions actions);
    ~Tray();
    Tray(const Tray&) = delete;
    Tray& operator=(const Tray&) = delete;

    void setState(TrayState state, const std::string& title);
    // True when some panel is showing the icon.
    bool visible() const;

private:
    GtkWidget* addItem(const char* label, std::function<void()> TrayActions::* action);

    TrayActions m_actions;
    AppIndicator* m_indicator{nullptr};
    GtkWidget* m_menu{nullptr};
    GtkWidget* m_recordItem{nullptr};
    GtkWidget* m_pauseItem{nullptr};
    TrayState m_state{TrayState::Idle};
    std::string m_title;
    std::string m_iconDirectory;
};

} // namespace fastrecord::linux_desktop
