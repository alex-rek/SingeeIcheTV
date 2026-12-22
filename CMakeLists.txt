cmake_minimum_required(VERSION 3.21)
project(SingeeIcheTV VERSION 0.3.10 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Network Quick Qml)

# libmpv: pkg-config on Linux; on Windows point MPV_ROOT at an unpacked "mpv-dev" archive
# (it contains include/mpv/*.h and libmpv.dll.a or mpv.lib plus libmpv-2.dll).
if(WIN32)
    set(MPV_ROOT "" CACHE PATH "Directory of the unpacked mpv-dev archive")
    find_path(MPV_INCLUDE_DIR mpv/client.h HINTS "${MPV_ROOT}/include" REQUIRED)
    find_library(MPV_LIBRARY NAMES mpv libmpv mpv-2 libmpv-2 HINTS "${MPV_ROOT}" "${MPV_ROOT}/lib" REQUIRED)
    add_library(mpv_dep INTERFACE)
    target_include_directories(mpv_dep INTERFACE "${MPV_INCLUDE_DIR}")
    target_link_libraries(mpv_dep INTERFACE "${MPV_LIBRARY}")
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(MPV REQUIRED IMPORTED_TARGET mpv)
    add_library(mpv_dep INTERFACE)
    target_link_libraries(mpv_dep INTERFACE PkgConfig::MPV)
endif()

# QuickJS runs the YouTube challenge solver (Qt's own JS engine cannot parse the solver's parser library).
# Debian ships Bellard's QuickJS (<quickjs/quickjs.h>, libquickjs); on Windows use quickjs-ng
# built with MSVC (<quickjs.h>, qjs.lib): set QUICKJS_ROOT to its install prefix.
if(WIN32)
    set(QUICKJS_ROOT "" CACHE PATH "Install prefix of quickjs-ng")
    find_path(QUICKJS_INCLUDE_DIR quickjs.h HINTS "${QUICKJS_ROOT}/include")
    find_library(QUICKJS_LIBRARY qjs HINTS "${QUICKJS_ROOT}/lib")
    set(QUICKJS_HEADER_NG 1)
else()
    find_path(QUICKJS_INCLUDE_DIR quickjs/quickjs.h)
    find_library(QUICKJS_LIBRARY quickjs PATH_SUFFIXES quickjs)
endif()
if(NOT QUICKJS_INCLUDE_DIR OR NOT QUICKJS_LIBRARY)
    message(FATAL_ERROR "QuickJS not found (Debian: apt install libquickjs)")
endif()

qt_standard_project_setup(REQUIRES 6.5)

# Windows: a GUI program without a console window; -DSINGEEICHETV_CONSOLE=ON keeps the console for log output.
option(SINGEEICHETV_CONSOLE "Keep the console window on Windows (shows qDebug/qInfo output)" OFF)
if(WIN32)
    if(SINGEEICHETV_CONSOLE)
        qt_add_executable(singeeichetv src/main.cpp packaging/singeeichetv.rc)
    else()
        qt_add_executable(singeeichetv WIN32 src/main.cpp packaging/singeeichetv.rc)
    endif()
else()
    qt_add_executable(singeeichetv src/main.cpp)
endif()

set(SINGEEICHETV_QML Main Loc SidePanel CardGlyph SearchPage HomePage GridPage ChannelsPage Avatar SettingsPage SignInPage VideoCard CardStyle)
set_source_files_properties(qml/CardStyle.qml qml/Loc.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# Interface translations (tools/gen_i18n.py).
file(GLOB SINGEEICHETV_I18N_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS i18n/*.json)
foreach(tr IN LISTS SINGEEICHETV_I18N_FILES)
    get_filename_component(tr_name ${tr} NAME)
    set_source_files_properties(${tr} PROPERTIES QT_RESOURCE_ALIAS i18n/${tr_name})
endforeach()
set(SINGEEICHETV_QML_FILES)
foreach(name IN LISTS SINGEEICHETV_QML)
    set_source_files_properties(qml/${name}.qml PROPERTIES QT_RESOURCE_ALIAS ${name}.qml)
    list(APPEND SINGEEICHETV_QML_FILES qml/${name}.qml)
endforeach()

# Icons borrowed from SmartTube (GPL-3.0) and AndroidX Leanback (Apache-2.0); see NOTICE.
file(GLOB SINGEEICHETV_ICON_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/icons/*.png)
foreach(icon IN LISTS SINGEEICHETV_ICON_FILES)
    get_filename_component(icon_name ${icon} NAME)
    set_source_files_properties(${icon} PROPERTIES QT_RESOURCE_ALIAS icons/${icon_name})
endforeach()

# Solver for the "n" URL parameter: yt-dlp/ejs (Unlicense), meriyah and astring (ISC/MIT); see NOTICE.
file(GLOB SINGEEICHETV_JS_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS src/js/*.js)
foreach(js IN LISTS SINGEEICHETV_JS_FILES)
    get_filename_component(js_name ${js} NAME)
    set_source_files_properties(${js} PROPERTIES QT_RESOURCE_ALIAS js/${js_name})
endforeach()

set(SINGEEICHETV_PARSER_SOURCES
    src/innertube/ItemParser.cpp
    src/innertube/SearchParser.cpp
    src/innertube/BrowseParser.cpp
    src/innertube/CommentParser.cpp
    src/innertube/AuthParser.cpp
    src/innertube/PlayerParser.cpp
    src/CommunityParser.cpp)

qt_add_qml_module(singeeichetv
    URI SingeeIcheTV
    VERSION 1.0
    SOURCES
        src/MpvObject.h
        src/MpvObject.cpp
        src/SearchController.h
        src/SearchController.cpp
        src/AuthController.h
        src/AuthController.cpp
        src/SettingsController.h
        src/SettingsController.cpp
        src/NSigSolver.h
        src/NSigSolver.cpp
        src/StreamProxy.h
        src/StreamProxy.cpp
        src/StreamResolver.h
        src/StreamResolver.cpp
        src/ProfileController.h
        src/ProfileController.cpp
        src/CommentsController.h
        src/CommentsController.cpp
        src/RelatedController.h
        src/RelatedController.cpp
        src/VideoActionsController.h
        src/VideoActionsController.cpp
        src/DeArrow.h
        src/DeArrow.cpp
        src/SponsorBlockController.h
        src/SponsorBlockController.cpp
        src/CommunityParser.h
        src/FeedController.h
        src/FeedController.cpp
        src/ShelfListModel.h
        src/ShelfListModel.cpp
        src/VideoListModel.h
        src/VideoListModel.cpp
        src/innertube/VideoItem.h
        src/innertube/ItemParser.h
        src/innertube/SearchParser.h
        src/innertube/BrowseParser.h
        src/innertube/CommentParser.h
        src/innertube/AuthParser.h
        src/innertube/TvClient.h
        src/innertube/PlayerParser.h
        src/innertube/TvClient.cpp
        ${SINGEEICHETV_PARSER_SOURCES}
    QML_FILES
        ${SINGEEICHETV_QML_FILES}
    RESOURCES
        ${SINGEEICHETV_ICON_FILES}
        ${SINGEEICHETV_JS_FILES}
        ${SINGEEICHETV_I18N_FILES}
)

target_include_directories(singeeichetv PRIVATE src ${QUICKJS_INCLUDE_DIR})
target_compile_definitions(singeeichetv PRIVATE SINGEEICHETV_VERSION="${PROJECT_VERSION}")
target_link_libraries(singeeichetv PRIVATE Qt6::Core Qt6::Gui Qt6::Network Qt6::Quick Qt6::Qml mpv_dep ${QUICKJS_LIBRARY})
if(NOT WIN32)
    target_link_libraries(singeeichetv PRIVATE m ${CMAKE_DL_LIBS})
endif()
if(QUICKJS_HEADER_NG)
    target_compile_definitions(singeeichetv PRIVATE SINGEEICHETV_QUICKJS_NG)
endif()

install(TARGETS singeeichetv RUNTIME DESTINATION bin)
if(NOT WIN32)
    install(FILES packaging/singeeichetv.desktop DESTINATION share/applications)
    install(FILES packaging/singeeichetv.png DESTINATION share/icons/hicolor/192x192/apps)
endif()

# Unit tests for the parsers (no network, no mpv).
enable_testing()
find_package(Qt6 6.5 QUIET COMPONENTS Test)
if(Qt6Test_FOUND)
    foreach(test IN ITEMS searchparser browseparser authparser playerparser communityparser commentparser)
        qt_add_executable(tst_${test} tests/tst_${test}.cpp ${SINGEEICHETV_PARSER_SOURCES})
        target_include_directories(tst_${test} PRIVATE src)
        target_compile_definitions(tst_${test} PRIVATE
            TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
        target_link_libraries(tst_${test} PRIVATE Qt6::Core Qt6::Test)
        add_test(NAME ${test} COMMAND tst_${test})
    endforeach()
endif()

# `cpack -G DEB` builds a Debian package from the install rules above.
set(CPACK_PACKAGE_NAME "singeeichetv")
set(CPACK_PACKAGE_VENDOR "Artic Fox Apps")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "YouTube client for TV and desktop")
set(CPACK_PACKAGE_CONTACT "Artic Fox Apps")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# QML modules are loaded at run time, so shlibdeps cannot see them.
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-effects, qml6-module-qtquick-window, qml6-module-qtquick-layouts, qml6-module-qtqml-workerscript")
set(CPACK_DEBIAN_PACKAGE_SECTION "video")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-image-formats-plugins, curl")
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${CMAKE_CURRENT_SOURCE_DIR}/packaging/debian/postinst")
set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION ON)
include(CPack)
