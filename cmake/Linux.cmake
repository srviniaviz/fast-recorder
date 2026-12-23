# Linux build: GTK 3 and WebKitGTK for the interface, xdg-desktop-portal and
# PipeWire for the capture, GStreamer for encoding.
include(GNUInstallDirs)
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

pkg_check_modules(FASTRECORD_GST REQUIRED IMPORTED_TARGET
    gstreamer-1.0>=1.22
    gstreamer-app-1.0
    gstreamer-video-1.0
)
pkg_check_modules(FASTRECORD_SOUP REQUIRED IMPORTED_TARGET libsoup-3.0)
pkg_check_modules(FASTRECORD_GTK REQUIRED IMPORTED_TARGET
    gtk+-3.0>=3.24
    gio-unix-2.0
    webkit2gtk-4.1>=2.40
)
# Fedora ships both; the Ayatana fork is the one kept by Debian and Ubuntu.
pkg_check_modules(FASTRECORD_AYATANA IMPORTED_TARGET ayatana-appindicator3-0.1)
if(FASTRECORD_AYATANA_FOUND)
    set(FASTRECORD_INDICATOR PkgConfig::FASTRECORD_AYATANA)
else()
    pkg_check_modules(FASTRECORD_APPINDICATOR REQUIRED IMPORTED_TARGET appindicator3-0.1)
    set(FASTRECORD_INDICATOR PkgConfig::FASTRECORD_APPINDICATOR)
endif()

add_library(fast-record-core STATIC
    src/linux/Desktop.cpp
    src/linux/Encoders.cpp
    src/linux/FrameComposer.cpp
    src/linux/GstBackend.cpp
    src/linux/ScreenCastPortal.cpp
    src/linux/ScreenSource.cpp
    src/linux/Settings.cpp
    src/linux/Transcription.cpp
    src/recording/RecorderController.cpp
    src/transcription/TranscriptFormat.cpp
    src/transcription/WhisperRunner.cpp
)
target_include_directories(fast-record-core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${FASTRECORD_GENERATED_DIR}
)
target_compile_options(fast-record-core PUBLIC -Wall -Wextra)
target_link_libraries(fast-record-core PUBLIC
    PkgConfig::FASTRECORD_GST
    PkgConfig::FASTRECORD_SOUP
    PkgConfig::FASTRECORD_GTK
    Threads::Threads
    whisper
)

add_library(fast-record-ui STATIC
    src/linux/App.cpp
    src/linux/RegionSelector.cpp
    src/linux/Tray.cpp
    src/linux/WebView.cpp
)
target_link_libraries(fast-record-ui PUBLIC fast-record-core ${FASTRECORD_INDICATOR})
if(FASTRECORD_AYATANA_FOUND)
    target_compile_definitions(fast-record-ui PRIVATE FASTRECORD_AYATANA_APPINDICATOR)
endif()

add_executable(fast-record src/linux/main.cpp)
target_link_libraries(fast-record PRIVATE fast-record-ui)

enable_testing()
add_executable(fast-record-tests tests/LinuxUnitTests.cpp)
target_link_libraries(fast-record-tests PRIVATE fast-record-ui)
foreach(group logic h264 av1 sources failures)
    add_test(NAME fast-record-${group} COMMAND fast-record-tests ${group})
    set_tests_properties(fast-record-${group} PROPERTIES TIMEOUT 120)
endforeach()

add_executable(capture-smoke EXCLUDE_FROM_ALL tests/LinuxCaptureSmoke.cpp)
target_link_libraries(capture-smoke PRIVATE fast-record-core)

set(FASTRECORD_APP_ID io.github.srviniaviz.FastRecord)
install(TARGETS fast-record RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT app)
install(FILES packaging/linux/${FASTRECORD_APP_ID}.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT app)
install(FILES packaging/linux/${FASTRECORD_APP_ID}.metainfo.xml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo COMPONENT app)
install(FILES packaging/linux/${FASTRECORD_APP_ID}.png
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps COMPONENT app)
install(FILES LICENSE THIRD_PARTY_NOTICES.md
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/fast-record COMPONENT app)

# cpack -G RPM. Only the "app" component is packaged, so whisper.cpp does not
# add its static libraries and headers.
set(CPACK_PACKAGE_NAME fast-record)
set(CPACK_PACKAGE_VERSION "${FASTRECORD_VERSION}")
set(CPACK_PACKAGE_VENDOR "Fast Record")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Gravador de tela que fica na bandeja do sistema")
set(CPACK_PACKAGE_DESCRIPTION
    "Grava a tela, uma janela ou uma região com microfone e áudio do PC, e transcreve vídeos localmente com o Whisper.")
set(CPACK_PACKAGING_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")
set(CPACK_STRIP_FILES ON)
set(CPACK_COMPONENTS_ALL app)
set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
set(CPACK_RPM_COMPONENT_INSTALL ON)
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_LICENSE MIT)
set(CPACK_RPM_PACKAGE_GROUP Applications/Multimedia)
set(CPACK_RPM_PACKAGE_URL "https://github.com/srviniaviz/fast-recorder")
set(CPACK_RPM_PACKAGE_RELEASE_DIST ON)
# Linked libraries are detected by rpmbuild. These are loaded at run time.
set(CPACK_RPM_PACKAGE_REQUIRES
    "gstreamer1-plugins-base, gstreamer1-plugins-good, gstreamer1-plugins-bad-free, pipewire-gstreamer, xdg-desktop-portal")
set(CPACK_RPM_PACKAGE_RECOMMENDS "gstreamer1-plugin-openh264, gstreamer1-plugin-libav")
set(CPACK_RPM_PACKAGE_SUGGESTS "gnome-shell-extension-appindicator")
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    /usr/share/applications /usr/share/metainfo /usr/share/icons
    /usr/share/icons/hicolor /usr/share/icons/hicolor/256x256
    /usr/share/icons/hicolor/256x256/apps /usr/share/licenses)
include(CPack)
