# SPDX-License-Identifier: GPL-2.0-or-later
cmake_minimum_required(VERSION 3.22)

project(kmail-messageid VERSION 1.2.0 DESCRIPTION "Message-ID Tools for KMail" LANGUAGES CXX)

set(QT_MIN_VERSION "6.7.0")
set(KF_MIN_VERSION "6.10.0")

find_package(ECM ${KF_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(ECMQtDeclareLoggingCategory)
include(FeatureSummary)

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core Gui Widgets DBus)
find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS Config CoreAddons I18n XmlGui WidgetsAddons Mime)

find_package(KPim6Akonadi REQUIRED)
find_package(KPim6AkonadiMime REQUIRED)
find_package(KPim6PimCommon REQUIRED)
find_package(KPim6PimCommonAkonadi REQUIRED)
find_package(KPim6MessageList REQUIRED)
find_package(KPim6MessageViewer REQUIRED)

add_definitions(-DTRANSLATION_DOMAIN=\"kmail_messageid\")

add_subdirectory(src)

ki18n_install(po)

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
