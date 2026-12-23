#pragma once

#include <gtk/gtk.h>
#include <webkit2/webkit2.h>

#include <functional>
#include <string>
#include <vector>

namespace fastrecord::linux_desktop {

// Linux counterpart of ui/WebViewHost: shows the same page in WebKitGTK and
// gives it the message channel it expects from WebView2.
class WebView final {
public:
    using MessageCallback = std::function<void(const std::string&)>;
    using FilesCallback = std::function<void(const std::vector<std::string>& paths)>;

    // The platform script runs before the page and defines fastRecordPlatform.
    WebView(
        const std::string& html,
        const std::string& platformScript,
        MessageCallback messageCallback,
        FilesCallback filesCallback);
    ~WebView();
    WebView(const WebView&) = delete;
    WebView& operator=(const WebView&) = delete;

    GtkWidget* widget() const noexcept { return m_widget; }
    void executeScript(const std::string& script);
    // Lets the page move the window it is in.
    void beginWindowDrag(GtkWindow* window);

private:
    GtkWidget* m_widget{nullptr};
    MessageCallback m_messageCallback;
    FilesCallback m_filesCallback;
    // The page cannot see file paths, so they are kept until it accepts a drop.
    std::vector<std::string> m_draggedFiles;
    guint m_pressButton{0};
    double m_pressX{0};
    double m_pressY{0};
    guint32 m_pressTime{0};
};

} // namespace fastrecord::linux_desktop
