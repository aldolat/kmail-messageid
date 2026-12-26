# SPDX-License-Identifier: GPL-2.0-or-later

# Message-ID Tools for KMail: a single KMail main window plugin providing
#  - "Copy Message-ID" (message list, reading pane and reader window context menus, Message menu)
#  - "Find by Message-ID" (Tools menu, can be added to the toolbar)
kcoreaddons_add_plugin(kmail_messageidplugin INSTALL_NAMESPACE pim6/kmail/mainview)
target_sources(kmail_messageidplugin PRIVATE
    common/messageidsettings.cpp
    common/messageidsettings.h
    common/messageidutil.cpp
    common/messageidutil.h
    mainview/messageidconfiguredialog.cpp
    mainview/messageidconfiguredialog.h
    mainview/messageidplugin.cpp
    mainview/messageidplugin.h
    mainview/messageidplugininterface.cpp
    mainview/messageidplugininterface.h
    mainview/messageidservice.cpp
    mainview/messageidservice.h
    mainview/messagefinder.cpp
    mainview/messagefinder.h
    mainview/messagelocator.cpp
    mainview/messagelocator.h
)
ecm_qt_declare_logging_category(kmail_messageidplugin
    HEADER messageid_debug.h
    IDENTIFIER MESSAGEID_LOG
    CATEGORY_NAME org.kde.pim.kmail.messageid
)
target_include_directories(kmail_messageidplugin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/common)
target_link_libraries(kmail_messageidplugin
    Qt6::Widgets
    Qt6::DBus
    KF6::ConfigCore
    KF6::I18n
    KF6::XmlGui
    KF6::WidgetsAddons
    KF6::Mime
    KPim6::AkonadiCore
    KPim6::AkonadiMime
    KPim6::PimCommon
    KPim6::PimCommonAkonadi
    KPim6::MessageList
    KPim6::MessageViewer
)

add_subdirectory(linkhandler)
