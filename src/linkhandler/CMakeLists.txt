# SPDX-License-Identifier: GPL-2.0-or-later

# Handler of "mid:" links, registered through its desktop file
add_executable(kmail-messageid-open main.cpp)
target_link_libraries(kmail-messageid-open
    Qt6::Widgets
    Qt6::DBus
    KF6::I18n
    KF6::WidgetsAddons
)
install(TARGETS kmail-messageid-open ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES io.github.aldolat.kmail_messageid.desktop DESTINATION ${KDE_INSTALL_APPDIR})
