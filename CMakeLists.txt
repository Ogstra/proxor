cmake_minimum_required(VERSION 3.10)
if (POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif ()
if (POLICY CMP0077)
    cmake_policy(SET CMP0077 NEW)
endif ()

project(proxor VERSION 1.6.18 LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(PROXOR_SRC_DIR "${CMAKE_SOURCE_DIR}/src")
set(PROXOR_ASSETS_DIR "${CMAKE_SOURCE_DIR}/assets")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif ()

# WINDOWS PDB FILE
if (WIN32)
    if (MSVC)
        set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /Zi")
        set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} /DEBUG /OPT:REF /OPT:ICF")
    endif ()
endif ()

# Find Qt
set(PROXOR_LOCAL_QT_DIR "${CMAKE_SOURCE_DIR}/qtsdk/Qt")
# qtsdk/Qt is the Windows MSVC Qt SDK and must never be used on macOS, even when it
# happens to exist on disk (e.g. a shared checkout also used for Windows builds).
if (NOT APPLE AND EXISTS "${PROXOR_LOCAL_QT_DIR}/lib/cmake")
    list(PREPEND CMAKE_PREFIX_PATH "${PROXOR_LOCAL_QT_DIR}")
endif ()

if (WIN32 AND MINGW AND EXISTS "${PROXOR_LOCAL_QT_DIR}/lib/cmake")
    message(FATAL_ERROR
        "The bundled Qt SDK at ${PROXOR_LOCAL_QT_DIR} is the Visual Studio runtime and cannot be linked with MinGW.\n"
        "Configure Proxor from a Visual Studio 2022 developer shell so CMake picks cl.exe,\n"
        "or override CMAKE_PREFIX_PATH/Qt6_DIR with a MinGW-compatible Qt SDK.")
endif ()

if (NOT QT_VERSION_MAJOR)
    if (DEFINED Qt5_DIR AND NOT DEFINED Qt6_DIR)
        set(QT_VERSION_MAJOR 5)
    else ()
        set(QT_VERSION_MAJOR 6)
    endif ()
endif ()
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network Svg)

if (NKR_CROSS)
    set_property(TARGET Qt${QT_VERSION_MAJOR}::moc PROPERTY IMPORTED_LOCATION /usr/bin/moc)
    set_property(TARGET Qt${QT_VERSION_MAJOR}::uic PROPERTY IMPORTED_LOCATION /usr/bin/uic)
    set_property(TARGET Qt${QT_VERSION_MAJOR}::rcc PROPERTY IMPORTED_LOCATION /usr/bin/rcc)
endif ()

#### Platform Variables ####
if (WIN32)
    include("cmake/windows/windows.cmake")
elseif (APPLE)
    include("cmake/macos/macos.cmake")
else ()
    include("cmake/linux/linux.cmake")
endif ()

#### default prefix path ####

if (NOT NKR_LIBS)
    if (NKR_PACKAGE)
        list(APPEND NKR_LIBS ${CMAKE_SOURCE_DIR}/libs/deps/package)
    else ()
        list(APPEND NKR_LIBS ${CMAKE_SOURCE_DIR}/libs/deps/built)
    endif ()
endif ()

if (NOT NKR_DISABLE_LIBS)
    list(APPEND CMAKE_PREFIX_PATH ${NKR_LIBS})
endif ()

message("[CMAKE_PREFIX_PATH] ${CMAKE_PREFIX_PATH}")

# for some cross toolchain
list(APPEND CMAKE_FIND_ROOT_PATH ${CMAKE_PREFIX_PATH})
message("[CMAKE_FIND_ROOT_PATH] ${CMAKE_FIND_ROOT_PATH}")

#### NKR ####

include("cmake/print.cmake")
include("cmake/nkr.cmake")

find_package(Threads)

#### NKR EXTERNAL ####

if (NKR_NO_EXTERNAL)
    set(NKR_NO_GRPC 1)
    set(NKR_NO_SQLITECPP 1)
    set(NKR_NO_YAML 1)
    set(NKR_NO_ZXING 1)
    set(NKR_NO_QHOTKEY 1)
endif ()

# grpc
if (NKR_NO_GRPC)
    nkr_add_compile_definitions(NKR_NO_GRPC)
else ()
    # My proto
    include("cmake/myproto.cmake")
    list(APPEND NKR_EXTERNAL_TARGETS myproto)
endif ()

# yaml-cpp
if (NKR_NO_YAML)
    nkr_add_compile_definitions(NKR_NO_YAML)
else ()
    find_package(yaml-cpp CONFIG REQUIRED) # only Release is built
    # 0.8 added the namespaced target and 0.10 removes the plain one.
    if (TARGET yaml-cpp::yaml-cpp)
        list(APPEND NKR_EXTERNAL_TARGETS yaml-cpp::yaml-cpp)
    else ()
        list(APPEND NKR_EXTERNAL_TARGETS yaml-cpp)
    endif ()
endif ()

# zxing-cpp
if (NKR_NO_ZXING)
    nkr_add_compile_definitions(NKR_NO_ZXING)
else ()
    find_package(ZXing CONFIG REQUIRED)
    list(APPEND NKR_EXTERNAL_TARGETS ZXing::ZXing)
endif ()

# QHotkey (static submodule)
if (NKR_NO_QHOTKEY)
    nkr_add_compile_definitions(NKR_NO_QHOTKEY)
else ()
    set(QT_DEFAULT_MAJOR_VERSION ${QT_VERSION_MAJOR})
    set(QHOTKEY_INSTALL OFF)
    set(BUILD_SHARED_LIBS OFF)
    add_subdirectory(3rdparty/QHotkey)
    list(APPEND NKR_EXTERNAL_TARGETS qhotkey)
endif ()

# SQLiteCpp (static submodule)
if (NKR_NO_SQLITECPP)
    nkr_add_compile_definitions(NKR_NO_SQLITECPP)
else ()
    set(SQLITECPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(SQLITECPP_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SQLITECPP_RUN_CPPLINT OFF CACHE BOOL "" FORCE)
    # Also off: SQLiteCpp auto-detects cppcheck and adds a target that lints the
    # vendored dependency on every build. Useless here, and it hard-fails the build on
    # machines whose cppcheck cannot locate its own std.cfg -- which is the case on the
    # GitHub Windows runners (the Strawberry Perl build has a bogus FILESDIR).
    set(SQLITECPP_RUN_CPPCHECK OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF)
    add_subdirectory(3rdparty/SQLiteCpp)
    list(APPEND NKR_EXTERNAL_TARGETS SQLiteCpp)
endif ()

#### debug print ####

if (DBG_CMAKE)
    print_all_variables()
    print_target_properties(myproto)
    print_target_properties(yaml-cpp)
    print_target_properties(ZXing::ZXing)
    set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE "${CMAKE_COMMAND} -E time")
    set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK "${CMAKE_COMMAND} -E time")
endif ()

# Camera QR scan: AVFoundation on macOS (listed in macos.cmake); Qt Multimedia elsewhere, only when the
# build has it. Without Qt Multimedia the menu entry is hidden and nothing else changes.
if (NOT APPLE)
    find_package(Qt${QT_VERSION_MAJOR} QUIET COMPONENTS Multimedia)
    if (Qt${QT_VERSION_MAJOR}Multimedia_FOUND)
        list(APPEND PLATFORM_SOURCES
                src/sys/camera/QtCameraCapture.h src/sys/camera/QtCameraCapture.cpp
                src/ui/dialog_scan_camera.h src/ui/dialog_scan_camera.cpp)
        list(APPEND PLATFORM_LIBRARIES Qt${QT_VERSION_MAJOR}::Multimedia)
        nkr_add_compile_definitions(NKR_QT_CAMERA)
        message(STATUS "Camera QR scan: Qt Multimedia")
    else ()
        message(STATUS "Camera QR scan: off (Qt Multimedia not found)")
    endif ()
endif ()

# Sources
# Cross-platform capability and policy modules (phase 54+). One directory, globbed, so parallel work
# adds files without editing this list.
file(GLOB PROXOR_PLATFORM_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/*.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/*.hpp)
set(PROJECT_SOURCES
        ${PLATFORM_SOURCES}
        ${PROXOR_PLATFORM_SOURCES}

        src/main/main.cpp
        src/main/ProxorGui.cpp
        src/main/PackageMode.cpp
        src/main/PackagePolicy.cpp
        src/main/ProxorGui_Utils.cpp
        src/main/Translations.cpp
        src/main/HTTPRequestHelper.cpp

        3rdparty/base64.cpp
        3rdparty/qrcodegen.cpp
        3rdparty/QtExtKeySequenceEdit.cpp

        3rdparty/qv2ray/v2/ui/QvAutoCompleteTextEdit.cpp
        3rdparty/qv2ray/v2/components/proxy/QvProxyConfigurator.cpp
        3rdparty/qv2ray/v2/ui/widgets/common/QJsonModel.cpp
        3rdparty/qv2ray/v2/ui/widgets/editors/w_JsonEditor.cpp
        3rdparty/qv2ray/v2/ui/widgets/editors/w_JsonEditor.hpp
        3rdparty/qv2ray/v2/ui/widgets/editors/w_JsonEditor.ui

        3rdparty/qv2ray/v3/components/GeositeReader/GeositeReader.cpp
        3rdparty/qv2ray/v3/components/GeositeReader/picoproto.cpp

        src/rpc/gRPC.cpp

        src/db/Database.cpp
        src/db/traffic/TrafficLooper.cpp
        src/db/ProfileFilter.cpp
        src/db/ConfigBuilder.cpp

        src/fmt/AbstractBean.cpp
        src/fmt/Bean2CoreObj_box.cpp
        src/fmt/Bean2External.cpp
        src/fmt/Bean2Link.cpp
        src/fmt/Link2Bean.cpp
        src/fmt/ChainBean.hpp # translate

        src/sub/GroupUpdater.cpp

        src/sys/ExternalProcess.cpp
        src/sys/LogFile.cpp
        src/sys/AutoRun.cpp
        src/sys/WifiMonitor.cpp
        src/sys/WifiMonitor.hpp

        src/ui/ThemeManager.cpp
        src/ui/Icon.cpp

        src/ui/mainwindow_grpc.cpp
        src/ui/mainwindow.cpp
        src/ui/mainwindow.h
        src/ui/dialog_update_progress.h
        src/ui/dialog_update_progress.cpp
        src/ui/dialog_update_available.h
        src/ui/dialog_update_available.cpp
        src/ui/dialog_update_available.ui
        src/ui/mainwindow.ui

        src/ui/edit/dialog_edit_profile.h
        src/ui/edit/dialog_edit_profile.cpp
        src/ui/edit/dialog_edit_profile.ui
        src/ui/edit/dialog_edit_group.h
        src/ui/edit/dialog_edit_group.cpp
        src/ui/edit/dialog_edit_group.ui

        src/ui/edit/edit_chain.h
        src/ui/edit/edit_chain.cpp
        src/ui/edit/edit_chain.ui
        src/ui/edit/edit_socks_http.h
        src/ui/edit/edit_socks_http.cpp
        src/ui/edit/edit_socks_http.ui
        src/ui/edit/edit_shadowsocks.h
        src/ui/edit/edit_shadowsocks.cpp
        src/ui/edit/edit_shadowsocks.ui
        src/ui/edit/edit_vmess.h
        src/ui/edit/edit_vmess.cpp
        src/ui/edit/edit_vmess.ui
        src/ui/edit/edit_trojan_vless.h
        src/ui/edit/edit_trojan_vless.cpp
        src/ui/edit/edit_trojan_vless.ui

        src/ui/edit/edit_naive.h
        src/ui/edit/edit_naive.cpp
        src/ui/edit/edit_naive.ui

        src/ui/edit/edit_quic.h
        src/ui/edit/edit_quic.cpp
        src/ui/edit/edit_quic.ui

        src/ui/edit/edit_custom.h
        src/ui/edit/edit_custom.cpp
        src/ui/edit/edit_custom.ui

        src/ui/dialog_basic_settings.cpp
        src/ui/dialog_basic_settings.h
        src/ui/dialog_basic_settings.ui

        src/ui/dialog_manage_groups.cpp
        src/ui/dialog_manage_groups.h
        src/ui/dialog_manage_groups.ui

        src/ui/dialog_manage_routes.cpp
        src/ui/dialog_manage_routes.h
        src/ui/dialog_manage_routes.ui

        src/ui/dialog_vpn_settings.cpp
        src/ui/dialog_vpn_settings.h
        src/ui/dialog_vpn_settings.ui

        src/ui/dialog_ssid_settings.cpp
        src/ui/dialog_ssid_settings.h
        src/ui/dialog_ssid_settings.ui

        src/ui/dialog_hotkey.cpp
        src/ui/dialog_hotkey.h
        src/ui/dialog_hotkey.ui

        src/ui/widget/ProxyItem.cpp
        src/ui/widget/ProxyItem.h
        src/ui/widget/ProxyItem.ui
        src/ui/widget/ProxyListView.cpp
        src/ui/widget/ProxyListView.h
        src/ui/widget/ProxyListFilterHeader.cpp
        src/ui/widget/ProxyListFilterHeader.h
        src/ui/widget/ProxyListVerticalHeader.cpp
        src/ui/widget/ProxyListVerticalHeader.h
        src/ui/model/GroupListModel.cpp
        src/ui/model/GroupListModel.h
        src/ui/model/ProxyListModel.cpp
        src/ui/model/ProxyListModel.h

        assets/res/proxor.qrc
        assets/res/qdarkstyle/darkstyle.qrc
        ${QV2RAY_RC}
  )

# A platform list (cmake/<os>/<os>.cmake) may replace a shared source with its own implementation.
if (PLATFORM_REPLACED_SOURCES)
    list(REMOVE_ITEM PROJECT_SOURCES ${PLATFORM_REPLACED_SOURCES})
endif ()

set(PROXOR_GUI_TARGET proxor)

# Qt exe
if (${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    if (WIN32)
        set(PROXOR_GUI_TARGET proxor_gui)
    endif ()
    qt_add_executable(${PROXOR_GUI_TARGET}
            MANUAL_FINALIZATION
            ${PROJECT_SOURCES}
    )
    # Define target properties for Android with Qt 6 as:
    #    set_property(TARGET proxor APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
    #                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
    # For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else ()
    if (ANDROID)
        add_library(${PROXOR_GUI_TARGET} SHARED
                ${PROJECT_SOURCES}
        )
        # Define properties for Android with Qt 5 after find_package() calls as:
        #    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else ()
        add_executable(${PROXOR_GUI_TARGET}
                ${PROJECT_SOURCES}
        )
    endif ()
endif ()

# Target

set_property(TARGET ${PROXOR_GUI_TARGET} PROPERTY AUTOUIC ON)
set_property(TARGET ${PROXOR_GUI_TARGET} PROPERTY AUTOMOC ON)
set_property(TARGET ${PROXOR_GUI_TARGET} PROPERTY AUTORCC ON)

set_target_properties(${PROXOR_GUI_TARGET} PROPERTIES
        WIN32_EXECUTABLE TRUE
)

if (WIN32)
    set_target_properties(${PROXOR_GUI_TARGET} PROPERTIES OUTPUT_NAME "app")

    add_executable(proxor WIN32
            src/main/windows_runtime_launcher.cpp
            ${QV2RAY_RC}
    )
    set_target_properties(proxor PROPERTIES
            WIN32_EXECUTABLE TRUE
    )
    if (MSVC)
        set_property(TARGET proxor PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        set_property(TARGET proxor APPEND_STRING PROPERTY LINK_FLAGS " /MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\"")
        set_property(TARGET ${PROXOR_GUI_TARGET} APPEND_STRING PROPERTY LINK_FLAGS " /MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\"")
    endif ()
endif ()

if (APPLE)
    set_target_properties(${PROXOR_GUI_TARGET} PROPERTIES
            MACOSX_BUNDLE TRUE
            OUTPUT_NAME "Proxor"
            MACOSX_BUNDLE_BUNDLE_NAME "Proxor"
            MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.Ogstra.Proxor"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${NKR_VERSION}"
            MACOSX_BUNDLE_BUNDLE_VERSION "${NKR_VERSION}"
            MACOSX_BUNDLE_ICON_FILE "proxor.icns"
    )
    # Location usage strings: macOS hides the Wi-Fi network name unless the app is authorized for
    # Location Services (phase 51, On-Demand). Idempotent, re-applied after every link.
    set(PROXOR_LOCATION_USAGE "Proxor reads the name of the Wi-Fi network you are connected to so On-Demand and per-network host rules can work. The name never leaves this Mac.")
    set(PROXOR_CAMERA_USAGE "Proxor reads QR codes shown to the camera to add profiles and subscriptions. Nothing is recorded or kept.")
    set(PROXOR_LOCAL_NETWORK_USAGE "Proxor connects to servers and local proxy tools on your network, and can reach devices on your local network when your rules need it.")
    # The template-generated Info.plist can be read-only (copied from a read-only source), so make it writable first.
    add_custom_command(TARGET ${PROXOR_GUI_TARGET} POST_BUILD
            COMMAND /bin/chmod u+w "$<TARGET_BUNDLE_CONTENT_DIR:${PROXOR_GUI_TARGET}>/Info.plist"
            COMMAND /usr/bin/plutil -replace NSLocationWhenInUseUsageDescription -string "${PROXOR_LOCATION_USAGE}" "$<TARGET_BUNDLE_CONTENT_DIR:${PROXOR_GUI_TARGET}>/Info.plist"
            COMMAND /usr/bin/plutil -replace NSLocationUsageDescription -string "${PROXOR_LOCATION_USAGE}" "$<TARGET_BUNDLE_CONTENT_DIR:${PROXOR_GUI_TARGET}>/Info.plist"
            COMMAND /usr/bin/plutil -replace NSLocalNetworkUsageDescription -string "${PROXOR_LOCAL_NETWORK_USAGE}" "$<TARGET_BUNDLE_CONTENT_DIR:${PROXOR_GUI_TARGET}>/Info.plist"
            COMMAND /usr/bin/plutil -replace NSCameraUsageDescription -string "${PROXOR_CAMERA_USAGE}" "$<TARGET_BUNDLE_CONTENT_DIR:${PROXOR_GUI_TARGET}>/Info.plist"
            COMMAND /usr/bin/plutil -replace NSBonjourServices -json "[\"_proxor-probe._tcp\"]" "$<TARGET_BUNDLE_CONTENT_DIR:${PROXOR_GUI_TARGET}>/Info.plist"
            VERBATIM)
endif ()

# Target Link

target_link_libraries(${PROXOR_GUI_TARGET} PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Network Qt${QT_VERSION_MAJOR}::Svg
        Threads::Threads
        ${NKR_EXTERNAL_TARGETS}
        ${PLATFORM_LIBRARIES}
)

target_include_directories(${PROXOR_GUI_TARGET} PRIVATE
        ${PROXOR_SRC_DIR}
        ${CMAKE_SOURCE_DIR}
)


if (WIN32)
    target_link_libraries(proxor PRIVATE
            ${PLATFORM_LIBRARIES}
            shell32
    )
endif ()

# Translations: translations/proxor_<lang>.ts compiled to .qm and embedded under :/i18n, where
# ProxorI18n::Install() loads them. English is the source language and has no file. Refresh the
# .ts files from the sources with:  cmake --build <build-dir> --target update_translations
# Without Qt LinguistTools the app builds English-only.
if (QT_VERSION_MAJOR EQUAL 6)
    find_package(Qt6 QUIET COMPONENTS LinguistTools)
endif ()
if (Qt6LinguistTools_FOUND)
    # Adding a language: list translations/proxor_<lang>.ts here (the update_translations target
    # creates it) and add the language to ProxorI18n::AvailableLanguages().
    set(PROXOR_TS_FILES
            translations/proxor_ru.ts)
    set(PROXOR_TRANSLATION_OPTIONS)
    if (Qt6_VERSION VERSION_GREATER_EQUAL 6.7)
        # The %n strings keep a separate n == 1 source string, so English needs no plurals file.
        list(APPEND PROXOR_TRANSLATION_OPTIONS NO_GENERATE_PLURALS_TS_FILE)
    endif ()
    # The other platforms' sources too, so one set of .ts files covers every platform's strings.
    file(GLOB PROXOR_TRANSLATION_EXTRA_SOURCES CONFIGURE_DEPENDS
            src/sys/linux/*.cpp src/sys/windows/*.cpp src/sys/macos/*.cpp src/sys/macos/*.mm
            src/sys/wifi/*.cpp src/sys/wifi/*.mm src/sys/camera/*.cpp src/ui/mac/*.mm
            src/ui/dialog_scan_camera.cpp)
    # Headers too: header-only helpers (src/sub/ImportedCustomConfig.hpp) are in no target's sources.
    file(GLOB_RECURSE PROXOR_TRANSLATION_HEADERS CONFIGURE_DEPENDS src/*.h src/*.hpp)
    list(APPEND PROXOR_TRANSLATION_EXTRA_SOURCES ${PROXOR_TRANSLATION_HEADERS})
    qt_add_translations(${PROXOR_GUI_TARGET}
            SOURCE_TARGETS ${PROXOR_GUI_TARGET}
            SOURCES ${PROXOR_TRANSLATION_EXTRA_SOURCES}
            TS_FILES ${PROXOR_TS_FILES}
            RESOURCE_PREFIX /i18n
            LUPDATE_OPTIONS -locations none -no-obsolete
            LRELEASE_OPTIONS -nounfinished
            ${PROXOR_TRANSLATION_OPTIONS})

    # Qt's own catalog for each shipped language (standard buttons, file dialogs), embedded when the
    # Qt installation has it; otherwise the app looks in the Qt installation at run time.
    # PROXOR_QT_TRANSLATIONS_DIR points elsewhere when the Qt installation has no catalogs
    # (Homebrew without qttranslations).
    set(PROXOR_QT_TRANSLATIONS_DIR "" CACHE PATH "Folder with Qt's qtbase_<lang>.qm catalogs (default: the Qt installation's)")
    set(_proxor_qt_translations "${PROXOR_QT_TRANSLATIONS_DIR}")
    if (NOT _proxor_qt_translations AND TARGET Qt6::qmake)
        get_target_property(_proxor_qmake Qt6::qmake IMPORTED_LOCATION)
        if (_proxor_qmake)
            execute_process(COMMAND "${_proxor_qmake}" -query QT_INSTALL_TRANSLATIONS
                    OUTPUT_VARIABLE _proxor_qt_translations OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        endif ()
    endif ()
    set(_proxor_qt_qm_files)
    foreach (_ts IN LISTS PROXOR_TS_FILES)
        string(REGEX REPLACE ".*proxor_(.*)\\.ts$" "\\1" _lang "${_ts}")
        if (_proxor_qt_translations AND EXISTS "${_proxor_qt_translations}/qtbase_${_lang}.qm")
            set(_dst "${CMAKE_CURRENT_BINARY_DIR}/qt_i18n/qtbase_${_lang}.qm")
            configure_file("${_proxor_qt_translations}/qtbase_${_lang}.qm" "${_dst}" COPYONLY)
            list(APPEND _proxor_qt_qm_files "${_dst}")
        endif ()
    endforeach ()
    if (_proxor_qt_qm_files)
        qt_add_resources(${PROXOR_GUI_TARGET} proxor_qt_translations
                PREFIX /i18n
                BASE "${CMAKE_CURRENT_BINARY_DIR}/qt_i18n"
                FILES ${_proxor_qt_qm_files})
    endif ()
    message(STATUS "Translations: ${PROXOR_TS_FILES} (Qt catalogs embedded: ${_proxor_qt_qm_files})")
else ()
    message(STATUS "Translations: off (Qt LinguistTools not found), English only")
endif ()

if (QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(${PROXOR_GUI_TARGET})
endif ()
