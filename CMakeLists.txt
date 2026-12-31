cmake_minimum_required(VERSION 3.22)

set(DRAIVER_VERSION "1.0.0" CACHE STRING "Version as MAJOR.MINOR.PATCH")
set(DRAIVER_BUILD_NUMBER "1" CACHE STRING "Monotonic build number (Android versionCode, CFBundleVersion)")
set(DRAIVER_BUNDLE_ID "io.github.saran0002.draiver" CACHE STRING "iOS bundle identifier")
option(DRAIVER_BUILD_APP "Build the Qt Quick application" ON)
option(DRAIVER_BUILD_TESTS "Build unit tests (host only)" OFF)

project(Draiver VERSION ${DRAIVER_VERSION} LANGUAGES CXX)
if(IOS)
    enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.9 REQUIRED COMPONENTS Core Network)
qt_standard_project_setup(REQUIRES 6.9)

# ---- Shared business logic (no UI, no platform code) -------------------------
qt_add_library(draiver_core STATIC
    src/core/video.cpp
    src/youtube/youtubeapi.cpp
    src/youtube/youtubeclient.cpp
    src/storage/librarystore.cpp
    src/storage/appsettings.cpp
    src/player/playerservice.cpp
)
target_include_directories(draiver_core PUBLIC src)
target_link_libraries(draiver_core PUBLIC Qt6::Core Qt6::Network)

# ---- Application ----------------------------------------------------------------
if(DRAIVER_BUILD_APP)
    find_package(Qt6 REQUIRED COMPONENTS Gui Qml Quick QuickControls2 LinguistTools)
    if(ANDROID OR IOS)
        find_package(Qt6 REQUIRED COMPONENTS WebView)
    endif()

    qt_add_executable(draiver
        src/ui/main.cpp
        src/ui/appcontroller.cpp
        src/ui/videolistmodel.cpp
    )

    set(qml_files
        src/ui/qml/Main.qml
        src/ui/qml/Theme.qml
        src/ui/qml/AppButton.qml
        src/ui/qml/AppField.qml
        src/ui/qml/VideoGrid.qml
        src/ui/qml/SearchPage.qml
        src/ui/qml/DetailsPage.qml
        src/ui/qml/LibraryPage.qml
        src/ui/qml/SettingsPage.qml
    )
    if(TARGET Qt6::WebView)
        list(APPEND qml_files src/ui/qml/EmbeddedPlayer.qml)
    endif()
    foreach(file IN LISTS qml_files)
        get_filename_component(name ${file} NAME)
        set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
    endforeach()
    set_source_files_properties(src/ui/qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

    qt_add_qml_module(draiver
        URI Draiver
        VERSION 1.0
        QML_FILES ${qml_files}
    )

    qt_add_translations(draiver
        TS_FILES translations/draiver_en.ts translations/draiver_ru.ts translations/draiver_uk.ts
        RESOURCE_PREFIX "/i18n"
    )

    # Optional built-in API key, read from the environment so that it never shows
    # up on a command line or in build logs. It CAN be extracted from the binary.
    set(DRAIVER_BUILTIN_API_KEY "$ENV{DRAIVER_YOUTUBE_API_KEY}")
    if(DRAIVER_BUILTIN_API_KEY AND NOT DRAIVER_BUILTIN_API_KEY MATCHES "^[A-Za-z0-9_-]+$")
        message(FATAL_ERROR "DRAIVER_YOUTUBE_API_KEY contains unexpected characters")
    endif()
    configure_file(src/ui/buildconfig.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/buildconfig.h" @ONLY)
    target_include_directories(draiver PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(draiver PRIVATE draiver_core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)
    if(TARGET Qt6::WebView)
        target_link_libraries(draiver PRIVATE Qt6::WebView)
        target_compile_definitions(draiver PRIVATE DRAIVER_HAS_WEBVIEW)
    endif()

    if(ANDROID)
        include(cmake/android.cmake)
    elseif(IOS)
        include(cmake/ios.cmake)
    else()
        target_sources(draiver PRIVATE src/platform/desktop/desktopbridge.cpp)
    endif()
endif()

# ---- Tests ------------------------------------------------------------------------
if(DRAIVER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
