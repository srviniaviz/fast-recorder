#include "linux/WebView.h"

#include <cmath>
#include <utility>

namespace fastrecord::linux_desktop {

namespace {

constexpr char kMessageHandler[] = "fastRecord";

constexpr char kBridgeScript[] = R"JS(
window.chrome={webview:{
  postMessage:m=>window.webkit.messageHandlers.fastRecord.postMessage(String(m)),
  postMessageWithAdditionalObjects:m=>window.webkit.messageHandlers.fastRecord.postMessage(String(m)),
}};
)JS";

// The window has no frame; the page draws the rounded corners.
constexpr char kTransparentStyle[] = "html,body{background:transparent!important}";

// Without this renderer, usually disabled to work around NVIDIA drivers, WebKit
// erases a transparent page on every partial update.
bool canBeTransparent() {
    return g_getenv("WEBKIT_DISABLE_DMABUF_RENDERER") == nullptr;
}

void addScript(WebKitUserContentManager* manager, const std::string& source) {
    WebKitUserScript* script = webkit_user_script_new(
        source.c_str(), WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
        WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START, nullptr, nullptr);
    webkit_user_content_manager_add_script(manager, script);
    webkit_user_script_unref(script);
}

} // namespace

WebView::WebView(
    const std::string& html,
    const std::string& platformScript,
    MessageCallback messageCallback,
    FilesCallback filesCallback)
    : m_messageCallback(std::move(messageCallback)),
      m_filesCallback(std::move(filesCallback)) {
    WebKitUserContentManager* manager = webkit_user_content_manager_new();
    addScript(manager, kBridgeScript);
    addScript(manager, platformScript);
    if (canBeTransparent()) {
        WebKitUserStyleSheet* style = webkit_user_style_sheet_new(
            kTransparentStyle, WEBKIT_USER_CONTENT_INJECT_TOP_FRAME, WEBKIT_USER_STYLE_LEVEL_USER,
            nullptr, nullptr);
        webkit_user_content_manager_add_style_sheet(manager, style);
        webkit_user_style_sheet_unref(style);
    }

    g_signal_connect(
        manager, "script-message-received::fastRecord",
        G_CALLBACK(+[](WebKitUserContentManager*, WebKitJavascriptResult* result, gpointer data) {
            auto* self = static_cast<WebView*>(data);
            gchar* text = jsc_value_to_string(webkit_javascript_result_get_js_value(result));
            const std::string message = text != nullptr ? text : "";
            g_free(text);
            if (message == "drop-video") {
                self->m_filesCallback(std::exchange(self->m_draggedFiles, {}));
            } else {
                self->m_messageCallback(message);
            }
        }),
        this);
    webkit_user_content_manager_register_script_message_handler(manager, kMessageHandler);

    m_widget = webkit_web_view_new_with_user_content_manager(manager);
    g_object_ref_sink(m_widget);
    g_object_unref(manager);

    if (canBeTransparent()) {
        const GdkRGBA transparent{0, 0, 0, 0};
        webkit_web_view_set_background_color(WEBKIT_WEB_VIEW(m_widget), &transparent);
    }

    g_signal_connect(
        m_widget, "context-menu",
        G_CALLBACK(+[](WebKitWebView*, WebKitContextMenu*, GdkEvent*, WebKitHitTestResult*,
                       gpointer) -> gboolean { return TRUE; }),
        nullptr);
    // The page is self-contained: anything else, like a dropped file, is refused.
    g_signal_connect(
        m_widget, "decide-policy",
        G_CALLBACK(+[](WebKitWebView*, WebKitPolicyDecision* decision,
                       WebKitPolicyDecisionType type, gpointer) -> gboolean {
            if (type == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) {
                return FALSE;
            }
            auto* action = webkit_navigation_policy_decision_get_navigation_action(
                WEBKIT_NAVIGATION_POLICY_DECISION(decision));
            const std::string uri =
                webkit_uri_request_get_uri(webkit_navigation_action_get_request(action));
            if (type == WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION && uri == "about:blank") {
                return FALSE;
            }
            webkit_policy_decision_ignore(decision);
            return TRUE;
        }),
        nullptr);
    g_signal_connect(
        m_widget, "drag-data-received",
        G_CALLBACK(+[](GtkWidget*, GdkDragContext*, gint, gint, GtkSelectionData* selection, guint,
                       guint, gpointer data) {
            gchar** uris = gtk_selection_data_get_uris(selection);
            if (uris == nullptr) {
                return;
            }
            auto& files = static_cast<WebView*>(data)->m_draggedFiles;
            files.clear();
            for (gchar** uri = uris; *uri != nullptr; ++uri) {
                if (gchar* path = g_filename_from_uri(*uri, nullptr, nullptr)) {
                    files.emplace_back(path);
                    g_free(path);
                }
            }
            g_strfreev(uris);
        }),
        this);
    g_signal_connect(
        m_widget, "button-press-event",
        G_CALLBACK(+[](GtkWidget*, GdkEventButton* event, gpointer data) -> gboolean {
            auto* self = static_cast<WebView*>(data);
            self->m_pressButton = event->button;
            self->m_pressX = event->x_root;
            self->m_pressY = event->y_root;
            self->m_pressTime = event->time;
            return FALSE;
        }),
        this);

    webkit_web_view_load_html(WEBKIT_WEB_VIEW(m_widget), html.c_str(), nullptr);
}

WebView::~WebView() {
    WebKitUserContentManager* manager =
        webkit_web_view_get_user_content_manager(WEBKIT_WEB_VIEW(m_widget));
    g_signal_handlers_disconnect_by_data(manager, this);
    g_signal_handlers_disconnect_by_data(m_widget, this);
    g_object_unref(m_widget);
}

void WebView::executeScript(const std::string& script) {
    webkit_web_view_evaluate_javascript(
        WEBKIT_WEB_VIEW(m_widget), script.c_str(), static_cast<gssize>(script.size()),
        nullptr, nullptr, nullptr, nullptr, nullptr);
}

void WebView::beginWindowDrag(GtkWindow* window) {
    if (m_pressButton != 0) {
        gtk_window_begin_move_drag(
            window, static_cast<gint>(m_pressButton), static_cast<gint>(std::lround(m_pressX)),
            static_cast<gint>(std::lround(m_pressY)), m_pressTime);
    }
}

} // namespace fastrecord::linux_desktop
