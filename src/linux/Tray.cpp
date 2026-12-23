#include "linux/Tray.h"

#include "linux/Desktop.h"

#ifdef FASTRECORD_AYATANA_APPINDICATOR
#include <libayatana-appindicator/app-indicator.h>
#else
#include <libappindicator/app-indicator.h>
#endif

#include <cmath>
#include <filesystem>
#include <memory>
#include <system_error>
#include <utility>

namespace fastrecord::linux_desktop {

namespace {

constexpr int kIconSize = 64;

const char* iconName(TrayState state) {
    switch (state) {
    case TrayState::Recording: return "fast-record-recording";
    case TrayState::Paused: return "fast-record-paused";
    default: return "fast-record-idle";
    }
}

// Drawn here, with the shapes of the Windows tray, so the icons also work when
// the app runs from the build folder.
void drawIcon(cairo_t* cairo, TrayState state) {
    constexpr double kCenter = kIconSize / 2.0;
    constexpr double kTurn = 2 * G_PI;
    cairo_set_line_width(cairo, 7);
    switch (state) {
    case TrayState::Recording:
        cairo_set_source_rgb(cairo, 1, 1, 1);
        cairo_arc(cairo, kCenter, kCenter, 25, 0, kTurn);
        cairo_stroke(cairo);
        cairo_set_source_rgb(cairo, 1, 0.23, 0.28);
        cairo_arc(cairo, kCenter, kCenter, 16, 0, kTurn);
        cairo_fill(cairo);
        break;
    case TrayState::Paused:
        cairo_set_source_rgb(cairo, 0.72, 0.72, 0.75);
        cairo_arc(cairo, kCenter, kCenter, 25, 0, kTurn);
        cairo_stroke(cairo);
        cairo_rectangle(cairo, 22, 20, 7, 24);
        cairo_rectangle(cairo, 35, 20, 7, 24);
        cairo_fill(cairo);
        break;
    default:
        cairo_set_line_width(cairo, 17);
        cairo_set_source_rgb(cairo, 1, 0.23, 0.28);
        cairo_arc(cairo, kCenter, kCenter, 20, 0, kTurn);
        cairo_stroke(cairo);
        cairo_set_source_rgb(cairo, 0.36, 0.12, 0.15);
        cairo_arc(cairo, kCenter, kCenter, 20, G_PI * 1.06, G_PI * 1.52);
        cairo_stroke(cairo);
        break;
    }
}

std::string createIcons() {
    const std::filesystem::path directory =
        std::filesystem::path(g_get_user_runtime_dir()) / "fast-record";
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    for (const TrayState state : {TrayState::Idle, TrayState::Recording, TrayState::Paused}) {
        cairo_surface_t* surface =
            cairo_image_surface_create(CAIRO_FORMAT_ARGB32, kIconSize, kIconSize);
        cairo_t* cairo = cairo_create(surface);
        drawIcon(cairo, state);
        cairo_destroy(cairo);
        const auto file = directory / (std::string(iconName(state)) + ".png");
        cairo_surface_write_to_png(surface, file.c_str());
        cairo_surface_destroy(surface);
    }
    return directory.string();
}

} // namespace

Tray::Tray(TrayActions actions)
    : m_actions(std::move(actions)), m_iconDirectory(createIcons()) {
    m_menu = gtk_menu_new();
    g_object_ref_sink(m_menu);
    GtkWidget* showItem = addItem("Abrir Fast Record", &TrayActions::show);
    m_recordItem = addItem("Iniciar gravação", &TrayActions::toggleRecording);
    m_pauseItem = addItem("Pausar gravação", &TrayActions::togglePause);
    addItem("Abrir pasta de gravações", &TrayActions::openFolder);
    gtk_menu_shell_append(GTK_MENU_SHELL(m_menu), gtk_separator_menu_item_new());
    addItem("Sobre", &TrayActions::about);
    addItem("Sair", &TrayActions::quit);
    gtk_widget_show_all(m_menu);
    gtk_widget_hide(m_pauseItem);

    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    m_indicator = app_indicator_new_with_path(
        kApplicationId, iconName(TrayState::Idle),
        APP_INDICATOR_CATEGORY_APPLICATION_STATUS, m_iconDirectory.c_str());
    app_indicator_set_title(m_indicator, "Fast Record");
    app_indicator_set_menu(m_indicator, GTK_MENU(m_menu));
    app_indicator_set_secondary_activate_target(m_indicator, showItem);
    app_indicator_set_status(m_indicator, APP_INDICATOR_STATUS_ACTIVE);
    G_GNUC_END_IGNORE_DEPRECATIONS
}

Tray::~Tray() {
    g_object_unref(m_indicator);
    gtk_widget_destroy(m_menu);
    g_object_unref(m_menu);
}

GtkWidget* Tray::addItem(const char* label, std::function<void()> TrayActions::* action) {
    GtkWidget* item = gtk_menu_item_new_with_label(label);
    auto* callback = new std::function<void()>([this, action] { (m_actions.*action)(); });
    g_signal_connect_data(
        item, "activate",
        G_CALLBACK(+[](GtkMenuItem*, gpointer data) {
            (*static_cast<std::function<void()>*>(data))();
        }),
        callback,
        +[](gpointer data, GClosure*) { delete static_cast<std::function<void()>*>(data); },
        GConnectFlags{});
    gtk_menu_shell_append(GTK_MENU_SHELL(m_menu), item);
    return item;
}

void Tray::setState(TrayState state, const std::string& title) {
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    if (title != m_title) {
        m_title = title;
        app_indicator_set_title(m_indicator, title.c_str());
    }
    if (state != m_state) {
        m_state = state;
        app_indicator_set_icon_full(m_indicator, iconName(state), title.c_str());
        gtk_menu_item_set_label(
            GTK_MENU_ITEM(m_recordItem),
            state == TrayState::Idle ? "Iniciar gravação" : "Parar gravação");
        gtk_menu_item_set_label(
            GTK_MENU_ITEM(m_pauseItem),
            state == TrayState::Paused ? "Continuar gravação" : "Pausar gravação");
        gtk_widget_set_visible(m_pauseItem, state != TrayState::Idle);
    }
    G_GNUC_END_IGNORE_DEPRECATIONS
}

bool Tray::visible() const {
    gboolean connected = FALSE;
    g_object_get(m_indicator, "connected", &connected, nullptr);
    return connected != FALSE;
}

} // namespace fastrecord::linux_desktop
