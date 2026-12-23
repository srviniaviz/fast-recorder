#include "linux/App.h"
#include "linux/Desktop.h"

#include <gst/gst.h>

int main(int argc, char** argv) {
    // Wayland matches the window with its .desktop file through this name.
    g_set_prgname(fastrecord::linux_desktop::kApplicationId);
    g_set_application_name("Fast Record");
    gst_init(nullptr, nullptr);
    fastrecord::linux_desktop::App app;
    return app.run(argc, argv);
}
