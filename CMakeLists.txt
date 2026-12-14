cmake_minimum_required(VERSION 3.20)
project(sipcolon3 VERSION 0.1.0 LANGUAGES CXX)
add_definitions(-DAPP_VERSION="${PROJECT_VERSION}")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# dependencies
find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui Multimedia Sql Network)
find_package(PkgConfig REQUIRED)
find_package(Qt6Keychain REQUIRED)
find_package(KF6Notifications REQUIRED)

# pjproject ships .pc files on red hat distributions
pkg_check_modules(PJSIP REQUIRED IMPORTED_TARGET libpjproject)

# sources
set(SOURCES
    src/main.cpp
    src/core/AccountInfo.h
    src/core/SipManager.cpp
    src/core/SipManager.h
    src/core/SipAccount.cpp
    src/core/SipAccount.h
    src/core/SipCall.cpp
    src/core/SipCall.h
    src/core/SipErrors.cpp
    src/core/SipErrors.h
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/ui/DialPad.cpp
    src/ui/DialPad.h
    src/ui/CallWidget.cpp
    src/ui/CallWidget.h
    src/ui/AccountDialog.cpp
    src/ui/AccountDialog.h
    src/ui/AccountListDialog.cpp
    src/ui/AccountListDialog.h
    src/ui/RingtoneDialog.cpp
    src/ui/RingtoneDialog.h
    src/core/CallHistory.cpp
    src/core/CallHistory.h
    src/ui/CallHistoryWidget.cpp
    src/ui/CallHistoryWidget.h
    src/ui/ErrorBanner.cpp
    src/ui/ErrorBanner.h
    src/ui/CallBanner.cpp
    src/ui/CallBanner.h
    src/core/UpdateChecker.cpp
    src/core/UpdateChecker.h
)

qt6_add_resources(RESOURCES resources.qrc)

# target
add_executable(${PROJECT_NAME} ${SOURCES} ${RESOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Widgets
    Qt6::Core
    Qt6::Gui
    Qt6::Multimedia
    Qt6::Sql
    Qt6::Network
    PkgConfig::PJSIP
    qt6keychain
    KF6::Notifications
)

# install
set(APP_ID dev.mystically.sipcolon3)

install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(FILES ${APP_ID}.desktop DESTINATION share/applications)
install(FILES icons/sipcolon3-512.png
        DESTINATION share/icons/hicolor/512x512/apps RENAME ${APP_ID}.png)
install(FILES ${APP_ID}.metainfo.xml DESTINATION share/metainfo)
install(FILES sipcolon3.notifyrc DESTINATION share/knotifications6)
