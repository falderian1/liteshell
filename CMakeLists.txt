cmake_minimum_required(VERSION 3.16)
project(liteshell VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick DBus)
find_package(KF6GlobalAccel REQUIRED)
find_package(LayerShellQt REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)
find_program(WAYLAND_SCANNER wayland-scanner)

set(PROTOCOL_XML ${CMAKE_CURRENT_SOURCE_DIR}/protocols/plasma-window-management.xml)
set(PROTOCOL_HEADER ${CMAKE_CURRENT_BINARY_DIR}/plasma-window-management-client-protocol.h)
set(PROTOCOL_SOURCE ${CMAKE_CURRENT_BINARY_DIR}/plasma-window-management-protocol.c)

add_custom_command(
    OUTPUT ${PROTOCOL_HEADER}
    COMMAND ${WAYLAND_SCANNER} client-header ${PROTOCOL_XML} ${PROTOCOL_HEADER}
    DEPENDS ${PROTOCOL_XML}
    COMMENT "Generating plasma-window-management client header"
)
add_custom_command(
    OUTPUT ${PROTOCOL_SOURCE}
    COMMAND ${WAYLAND_SCANNER} private-code ${PROTOCOL_XML} ${PROTOCOL_SOURCE}
    DEPENDS ${PROTOCOL_XML}
    COMMENT "Generating plasma-window-management protocol code"
)

qt_add_executable(liteshell
    src/main.cpp
    src/media.cpp
    src/media.h
    src/clipboard.cpp
    src/clipboard.h
    src/config.cpp
    src/config.h
    src/notifications.cpp
    src/notifications.h
    src/power.cpp
    src/power.h
    src/vitals.cpp
    src/vitals.h
    src/systemcontrol.cpp
    src/systemcontrol.h
    src/theme.cpp
    src/theme.h
    src/tray.cpp
    src/tray.h
    ${PROTOCOL_SOURCE}
    ${PROTOCOL_HEADER}
)

qt_add_qml_module(liteshell
    URI LiteShell
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    NO_PLUGIN
    QML_FILES
        qml/PillButton.qml
        qml/SettingNumber.qml
        qml/Panel.qml
        qml/Wallpaper.qml
        qml/LauncherPopup.qml
        qml/CalendarPopup.qml
        qml/VitalsPopup.qml
        qml/ControlCenterPopup.qml
        qml/SettingsPopup.qml
        qml/ClipboardPopup.qml
        qml/NotificationsPopup.qml
        qml/NotificationToast.qml
        qml/TrayMenuPopup.qml
        qml/Osd.qml
        qml/bar/BarButton.qml
        qml/bar/BarTray.qml
        qml/bar/BarStatus.qml
        qml/bar/BarTasks.qml
        qml/bar/BarMedia.qml
        qml/bar/BarVitals.qml
        qml/bar/BarClock.qml
        qml/bar/BarPro.qml
        qml/bar/BarPlasma.qml
        qml/bar/BarWindows11.qml
        qml/bar/BarCommandCenter.qml
)

target_include_directories(liteshell PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(liteshell PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::DBus
    KF6::GlobalAccel
    LayerShellQt::Interface
    PkgConfig::WAYLAND_CLIENT
)

install(TARGETS liteshell
    RUNTIME DESTINATION bin
)
install(FILES packaging/liteshell.service
    DESTINATION lib/systemd/user
)
install(FILES packaging/liteshell.desktop
    DESTINATION share/applications
)
