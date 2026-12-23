#include "linux/ScreenCastPortal.h"

#include <gio/gunixfdlist.h>

#include <algorithm>
#include <utility>

namespace fastrecord::linux_desktop {

namespace {

constexpr char kPortalName[] = "org.freedesktop.portal.Desktop";
constexpr char kPortalPath[] = "/org/freedesktop/portal/desktop";
constexpr char kScreenCast[] = "org.freedesktop.portal.ScreenCast";
constexpr guint kCursorEmbedded = 2;
constexpr guint kPersistUntilRevoked = 2;
constexpr char kMissingPortal[] =
    "O portal de captura de tela não respondeu. Instale o xdg-desktop-portal do seu ambiente "
    "(xdg-desktop-portal-gnome, -kde ou -wlr).";

std::string nextToken() {
    static guint counter = 0;
    return "fastrecord" + std::to_string(g_random_int()) + "_" + std::to_string(++counter);
}

} // namespace

ScreenCastSession::ScreenCastSession(GDBusConnection* bus)
    : m_bus(G_DBUS_CONNECTION(g_object_ref(bus))) {}

ScreenCastSession::~ScreenCastSession() {
    unsubscribeResponse();
    if (m_closedSubscription != 0) {
        g_dbus_connection_signal_unsubscribe(m_bus, m_closedSubscription);
    }
    if (!m_sessionHandle.empty()) {
        g_dbus_connection_call(
            m_bus, kPortalName, m_sessionHandle.c_str(), "org.freedesktop.portal.Session", "Close",
            nullptr, nullptr, G_DBUS_CALL_FLAGS_NONE, -1, nullptr, nullptr, nullptr);
    }
    g_object_unref(m_bus);
}

void ScreenCastSession::open(
    SharedSource source,
    std::string restoreToken,
    ReadyCallback ready) {
    m_source = source;
    m_restoreToken = std::move(restoreToken);
    m_ready = std::move(ready);
    createSession();
}

void ScreenCastSession::request(
    const char* method,
    const std::function<GVariant*(const std::string& token)>& parameters,
    ResponseHandler handler) {
    // The Request path is predictable, so subscribe before calling: the answer
    // could otherwise arrive first.
    const std::string token = nextToken();
    std::string sender = g_dbus_connection_get_unique_name(m_bus) + 1;
    std::replace(sender.begin(), sender.end(), '.', '_');
    const std::string path =
        "/org/freedesktop/portal/desktop/request/" + sender + "/" + token;

    unsubscribeResponse();
    m_responseHandler = std::move(handler);
    m_responseSubscription = g_dbus_connection_signal_subscribe(
        m_bus, kPortalName, "org.freedesktop.portal.Request", "Response", path.c_str(), nullptr,
        G_DBUS_SIGNAL_FLAGS_NONE, &ScreenCastSession::handleResponse, this, nullptr);

    auto* self = new std::weak_ptr<ScreenCastSession>(weak_from_this());
    g_dbus_connection_call(
        m_bus, kPortalName, kPortalPath, kScreenCast, method, parameters(token), nullptr,
        G_DBUS_CALL_FLAGS_NONE, -1, nullptr,
        [](GObject* bus, GAsyncResult* result, gpointer data) {
            const std::unique_ptr<std::weak_ptr<ScreenCastSession>> weak(
                static_cast<std::weak_ptr<ScreenCastSession>*>(data));
            GError* error = nullptr;
            GVariant* reply =
                g_dbus_connection_call_finish(G_DBUS_CONNECTION(bus), result, &error);
            if (reply != nullptr) {
                g_variant_unref(reply);
                return;
            }
            g_warning("Portal ScreenCast: %s", error->message);
            g_clear_error(&error);
            if (const auto session = weak->lock()) {
                session->finish(Outcome::Failed, kMissingPortal);
            }
        },
        self);
}

void ScreenCastSession::createSession() {
    const auto parameters = [](const std::string& token) {
        GVariantBuilder options;
        g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
        g_variant_builder_add(
            &options, "{sv}", "handle_token", g_variant_new_string(token.c_str()));
        g_variant_builder_add(
            &options, "{sv}", "session_handle_token", g_variant_new_string(nextToken().c_str()));
        return g_variant_new("(a{sv})", &options);
    };
    request("CreateSession", parameters, [this](GVariant* results) {
        const gchar* handle = nullptr;
        if (!g_variant_lookup(results, "session_handle", "&s", &handle)) {
            finish(Outcome::Failed, kMissingPortal);
            return;
        }
        m_sessionHandle = handle;
        m_closedSubscription = g_dbus_connection_signal_subscribe(
            m_bus, kPortalName, "org.freedesktop.portal.Session", "Closed",
            m_sessionHandle.c_str(), nullptr, G_DBUS_SIGNAL_FLAGS_NONE,
            &ScreenCastSession::handleClosed, this, nullptr);
        selectSources();
    });
}

void ScreenCastSession::selectSources() {
    const auto parameters = [this](const std::string& token) {
        GVariantBuilder options;
        g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
        g_variant_builder_add(
            &options, "{sv}", "handle_token", g_variant_new_string(token.c_str()));
        g_variant_builder_add(
            &options, "{sv}", "types", g_variant_new_uint32(static_cast<guint32>(m_source)));
        g_variant_builder_add(&options, "{sv}", "multiple", g_variant_new_boolean(FALSE));
        g_variant_builder_add(
            &options, "{sv}", "cursor_mode", g_variant_new_uint32(kCursorEmbedded));
        if (m_source == SharedSource::Monitor) {
            g_variant_builder_add(
                &options, "{sv}", "persist_mode", g_variant_new_uint32(kPersistUntilRevoked));
            if (!m_restoreToken.empty()) {
                g_variant_builder_add(
                    &options, "{sv}", "restore_token",
                    g_variant_new_string(m_restoreToken.c_str()));
            }
        }
        return g_variant_new("(oa{sv})", m_sessionHandle.c_str(), &options);
    };
    request("SelectSources", parameters, [this](GVariant*) { startSession(); });
}

void ScreenCastSession::startSession() {
    const auto parameters = [this](const std::string& token) {
        GVariantBuilder options;
        g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
        g_variant_builder_add(
            &options, "{sv}", "handle_token", g_variant_new_string(token.c_str()));
        return g_variant_new("(osa{sv})", m_sessionHandle.c_str(), "", &options);
    };
    request("Start", parameters, [this](GVariant* results) {
        GVariant* streams = g_variant_lookup_value(results, "streams", G_VARIANT_TYPE("a(ua{sv})"));
        if (streams == nullptr || g_variant_n_children(streams) == 0) {
            g_clear_pointer(&streams, g_variant_unref);
            finish(Outcome::Failed, "O sistema não compartilhou nenhuma tela.");
            return;
        }
        GVariant* properties = nullptr;
        g_variant_get_child(streams, 0, "(u@a{sv})", &m_screen.nodeId, &properties);
        m_screen.hasPosition =
            g_variant_lookup(properties, "position", "(ii)", &m_screen.x, &m_screen.y);
        g_variant_unref(properties);
        g_variant_unref(streams);

        const gchar* token = nullptr;
        if (g_variant_lookup(results, "restore_token", "&s", &token)) {
            m_screen.restoreToken = token;
        }
        finish(Outcome::Shared);
    });
}

CaptureStream ScreenCastSession::openStream(std::string& error) {
    GVariantBuilder options;
    g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
    GUnixFDList* descriptors = nullptr;
    GError* callError = nullptr;
    GVariant* reply = g_dbus_connection_call_with_unix_fd_list_sync(
        m_bus, kPortalName, kPortalPath, kScreenCast, "OpenPipeWireRemote",
        g_variant_new("(oa{sv})", m_sessionHandle.c_str(), &options), G_VARIANT_TYPE("(h)"),
        G_DBUS_CALL_FLAGS_NONE, 5000, nullptr, &descriptors, nullptr, &callError);
    int fd = -1;
    if (reply != nullptr) {
        gint32 index = 0;
        g_variant_get(reply, "(h)", &index);
        fd = g_unix_fd_list_get(descriptors, index, nullptr);
        g_variant_unref(reply);
    }
    g_clear_object(&descriptors);
    g_clear_error(&callError);
    if (fd < 0) {
        error = "Não foi possível abrir a tela compartilhada pelo PipeWire.";
        return {};
    }
    return {std::make_shared<PipeWireRemote>(fd), m_screen.nodeId};
}

void ScreenCastSession::finish(Outcome outcome, const std::string& error) {
    unsubscribeResponse();
    if (const auto ready = std::exchange(m_ready, nullptr)) {
        // The callback may drop the last reference to this session.
        const auto self = shared_from_this();
        ready(outcome, error);
    }
}

void ScreenCastSession::unsubscribeResponse() {
    if (m_responseSubscription != 0) {
        g_dbus_connection_signal_unsubscribe(m_bus, m_responseSubscription);
        m_responseSubscription = 0;
    }
}

void ScreenCastSession::handleResponse(
    GDBusConnection*, const gchar*, const gchar*, const gchar*, const gchar*,
    GVariant* parameters, gpointer data) {
    const auto self = static_cast<ScreenCastSession*>(data)->shared_from_this();
    guint32 response = 0;
    GVariant* results = nullptr;
    g_variant_get(parameters, "(u@a{sv})", &response, &results);
    self->unsubscribeResponse();
    const auto handler = std::exchange(self->m_responseHandler, nullptr);
    if (response == 0 && handler) {
        handler(results);
    } else if (response == 1) {
        self->finish(Outcome::Cancelled);
    } else {
        self->finish(Outcome::Failed, "O sistema não autorizou a captura da tela.");
    }
    g_variant_unref(results);
}

void ScreenCastSession::handleClosed(
    GDBusConnection*, const gchar*, const gchar*, const gchar*, const gchar*,
    GVariant*, gpointer data) {
    const auto self = static_cast<ScreenCastSession*>(data)->shared_from_this();
    self->m_sessionHandle.clear();
    if (self->m_ready) {
        self->finish(Outcome::Failed, "O compartilhamento da tela foi encerrado.");
    } else if (self->m_closed) {
        self->m_closed();
    }
}

} // namespace fastrecord::linux_desktop
