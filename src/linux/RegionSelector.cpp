#include "linux/RegionSelector.h"

#include <gdk/gdkkeysyms.h>
#include <gst/video/video.h>
#include <gtk/gtk.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>

namespace fastrecord::linux_desktop {

namespace {

constexpr int kMinimumSize = 32;

struct View {
    double scale{1};
    double left{0};
    double top{0};
};

View viewOf(int viewWidth, int viewHeight, int frameWidth, int frameHeight) {
    const double scale = std::min(
        static_cast<double>(viewWidth) / frameWidth,
        static_cast<double>(viewHeight) / frameHeight);
    return {
        scale,
        (viewWidth - frameWidth * scale) / 2,
        (viewHeight - frameHeight * scale) / 2,
    };
}

struct Overlay {
    GtkWidget* window{nullptr};
    cairo_surface_t* picture{nullptr};
    int width{0};
    int height{0};
    bool dragging{false};
    Point start;
    Point end;
    std::function<void(std::optional<CaptureRegion>)> finished;

    ~Overlay() {
        if (picture != nullptr) {
            cairo_surface_destroy(picture);
        }
    }

    std::optional<CaptureRegion> region() const {
        return regionFromDrag(
            start, end, gtk_widget_get_allocated_width(window),
            gtk_widget_get_allocated_height(window), width, height);
    }
};

template <typename Event>
Point positionOf(const Event* event) {
    return {event->x, event->y};
}

void finish(Overlay* overlay, std::optional<CaptureRegion> region) {
    const auto finished = std::exchange(overlay->finished, nullptr);
    // Destroying the window also frees the overlay.
    gtk_widget_destroy(overlay->window);
    if (finished) {
        finished(region);
    }
}

void drawLabel(cairo_t* cairo, const std::string& text, double centerX, double top) {
    cairo_select_font_face(cairo, "sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cairo, 15);
    cairo_text_extents_t extents{};
    cairo_text_extents(cairo, text.c_str(), &extents);
    const double width = extents.width + 28;
    cairo_set_source_rgba(cairo, 0.14, 0.14, 0.15, 0.94);
    cairo_rectangle(cairo, centerX - width / 2, top, width, 34);
    cairo_fill(cairo);
    cairo_set_source_rgb(cairo, 1, 1, 1);
    cairo_move_to(cairo, centerX - extents.width / 2, top + 22);
    cairo_show_text(cairo, text.c_str());
}

gboolean draw(GtkWidget* widget, cairo_t* cairo, gpointer data) {
    const auto* overlay = static_cast<const Overlay*>(data);
    const int width = gtk_widget_get_allocated_width(widget);
    const int height = gtk_widget_get_allocated_height(widget);
    const View view = viewOf(width, height, overlay->width, overlay->height);
    const auto paintPicture = [&] {
        cairo_save(cairo);
        cairo_translate(cairo, view.left, view.top);
        cairo_scale(cairo, view.scale, view.scale);
        cairo_set_source_surface(cairo, overlay->picture, 0, 0);
        cairo_paint(cairo);
        cairo_restore(cairo);
    };

    cairo_set_source_rgb(cairo, 0, 0, 0);
    cairo_paint(cairo);
    paintPicture();
    cairo_set_source_rgba(cairo, 0, 0, 0, 0.55);
    cairo_paint(cairo);

    const auto region = overlay->dragging ? overlay->region() : std::nullopt;
    if (!region) {
        drawLabel(cairo, "Arraste para marcar a região · Esc cancela", width / 2.0, 40);
        return TRUE;
    }
    const double x = view.left + region->x * view.scale;
    const double y = view.top + region->y * view.scale;
    const double w = region->width * view.scale;
    const double h = region->height * view.scale;
    cairo_save(cairo);
    cairo_rectangle(cairo, x, y, w, h);
    cairo_clip(cairo);
    paintPicture();
    cairo_restore(cairo);
    cairo_set_source_rgb(cairo, 1, 0.23, 0.28);
    cairo_set_line_width(cairo, 2);
    cairo_rectangle(cairo, x, y, w, h);
    cairo_stroke(cairo);
    drawLabel(
        cairo, std::to_string(region->width) + " × " + std::to_string(region->height),
        x + w / 2, y + h + 44 < height ? y + h + 10 : std::max(0.0, y - 44));
    return TRUE;
}

} // namespace

std::optional<CaptureRegion> regionFromDrag(
    Point start, Point end, int viewWidth, int viewHeight, int frameWidth, int frameHeight) {
    if (viewWidth <= 0 || viewHeight <= 0 || frameWidth <= 0 || frameHeight <= 0) {
        return std::nullopt;
    }
    const View view = viewOf(viewWidth, viewHeight, frameWidth, frameHeight);
    const auto toFrame = [&view](double position, double origin, int limit) {
        return std::clamp(
            static_cast<int>(std::lround((position - origin) / view.scale)), 0, limit);
    };
    const int left = toFrame(std::min(start.x, end.x), view.left, frameWidth);
    const int right = toFrame(std::max(start.x, end.x), view.left, frameWidth);
    const int top = toFrame(std::min(start.y, end.y), view.top, frameHeight);
    const int bottom = toFrame(std::max(start.y, end.y), view.top, frameHeight);
    if (right - left < kMinimumSize || bottom - top < kMinimumSize) {
        return std::nullopt;
    }
    return CaptureRegion{left, top, right - left, bottom - top};
}

bool selectRegion(
    GstSample* frame,
    const SharedScreen& screen,
    std::function<void(std::optional<CaptureRegion>)> finished) {
    GstCaps* caps = gst_caps_new_simple("video/x-raw", "format", G_TYPE_STRING, "BGRx", nullptr);
    GstSample* converted = gst_video_convert_sample(frame, caps, 5 * GST_SECOND, nullptr);
    gst_caps_unref(caps);
    if (converted == nullptr) {
        return false;
    }

    auto overlay = std::make_unique<Overlay>();
    GstVideoInfo info{};
    GstVideoFrame pixels{};
    if (gst_video_info_from_caps(&info, gst_sample_get_caps(converted)) &&
        gst_video_frame_map(&pixels, &info, gst_sample_get_buffer(converted), GST_MAP_READ)) {
        overlay->width = GST_VIDEO_FRAME_WIDTH(&pixels);
        overlay->height = GST_VIDEO_FRAME_HEIGHT(&pixels);
        overlay->picture =
            cairo_image_surface_create(CAIRO_FORMAT_RGB24, overlay->width, overlay->height);
        const auto* source = static_cast<const guint8*>(GST_VIDEO_FRAME_PLANE_DATA(&pixels, 0));
        guint8* target = cairo_image_surface_get_data(overlay->picture);
        const int stride = cairo_image_surface_get_stride(overlay->picture);
        for (int row = 0; target != nullptr && row < overlay->height; ++row) {
            std::copy_n(
                source + static_cast<std::ptrdiff_t>(row) * GST_VIDEO_FRAME_PLANE_STRIDE(&pixels, 0),
                static_cast<std::size_t>(overlay->width) * 4,
                target + static_cast<std::ptrdiff_t>(row) * stride);
        }
        cairo_surface_mark_dirty(overlay->picture);
        gst_video_frame_unmap(&pixels);
    }
    gst_sample_unref(converted);
    if (overlay->picture == nullptr) {
        return false;
    }
    overlay->finished = std::move(finished);

    Overlay* data = overlay.release();
    data->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    GtkWindow* window = GTK_WINDOW(data->window);
    gtk_window_set_title(window, "Fast Record - marcar região");
    gtk_window_set_decorated(window, FALSE);
    gtk_window_set_keep_above(window, TRUE);
    gtk_widget_set_app_paintable(data->window, TRUE);
    gtk_widget_add_events(
        data->window, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK);

    g_signal_connect(data->window, "draw", G_CALLBACK(draw), data);
    g_signal_connect(
        data->window, "button-press-event",
        G_CALLBACK(+[](GtkWidget*, GdkEventButton* event, gpointer user) -> gboolean {
            auto* self = static_cast<Overlay*>(user);
            if (event->button == GDK_BUTTON_PRIMARY) {
                self->dragging = true;
                self->start = self->end = positionOf(event);
            }
            return TRUE;
        }),
        data);
    g_signal_connect(
        data->window, "motion-notify-event",
        G_CALLBACK(+[](GtkWidget* widget, GdkEventMotion* event, gpointer user) -> gboolean {
            auto* self = static_cast<Overlay*>(user);
            if (self->dragging) {
                self->end = positionOf(event);
                gtk_widget_queue_draw(widget);
            }
            return TRUE;
        }),
        data);
    g_signal_connect(
        data->window, "button-release-event",
        G_CALLBACK(+[](GtkWidget* widget, GdkEventButton* event, gpointer user) -> gboolean {
            auto* self = static_cast<Overlay*>(user);
            if (event->button == GDK_BUTTON_PRIMARY && self->dragging) {
                self->end = positionOf(event);
                if (const auto region = self->region()) {
                    finish(self, region);
                    return TRUE;
                }
                self->dragging = false;
                gtk_widget_queue_draw(widget);
            }
            return TRUE;
        }),
        data);
    g_signal_connect(
        data->window, "key-press-event",
        G_CALLBACK(+[](GtkWidget*, GdkEventKey* event, gpointer user) -> gboolean {
            if (event->keyval == GDK_KEY_Escape) {
                finish(static_cast<Overlay*>(user), std::nullopt);
            }
            return TRUE;
        }),
        data);
    g_signal_connect(
        data->window, "delete-event",
        G_CALLBACK(+[](GtkWidget*, GdkEvent*, gpointer user) -> gboolean {
            finish(static_cast<Overlay*>(user), std::nullopt);
            return TRUE;
        }),
        data);
    g_object_weak_ref(
        G_OBJECT(data->window), +[](gpointer user, GObject*) { delete static_cast<Overlay*>(user); },
        data);

    int monitor = -1;
    GdkDisplay* display = gdk_display_get_default();
    for (int index = 0; screen.hasPosition && index < gdk_display_get_n_monitors(display); ++index) {
        GdkRectangle bounds{};
        gdk_monitor_get_geometry(gdk_display_get_monitor(display, index), &bounds);
        if (bounds.x == screen.x && bounds.y == screen.y) {
            monitor = index;
        }
    }
    gtk_widget_realize(data->window);
    if (GdkCursor* cursor = gdk_cursor_new_from_name(display, "crosshair")) {
        gdk_window_set_cursor(gtk_widget_get_window(data->window), cursor);
        g_object_unref(cursor);
    }
    if (monitor >= 0) {
        gtk_window_fullscreen_on_monitor(window, gdk_screen_get_default(), monitor);
    } else {
        gtk_window_fullscreen(window);
    }
    gtk_widget_show(data->window);
    gtk_window_present(window);
    return true;
}

} // namespace fastrecord::linux_desktop
