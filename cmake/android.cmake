target_sources(draiver PRIVATE src/platform/android/androidbridge.cpp)

math(EXPR _version_code "${DRAIVER_BUILD_NUMBER}")
set_target_properties(draiver PROPERTIES
    QT_ANDROID_PACKAGE_SOURCE_DIR "${PROJECT_SOURCE_DIR}/platform/android"
    QT_ANDROID_PACKAGE_NAME "io.github.saran0002.draiver"
    QT_ANDROID_APP_NAME "Draiver"
    QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
    QT_ANDROID_VERSION_CODE ${_version_code}
    QT_ANDROID_MIN_SDK_VERSION 28
    QT_ANDROID_TARGET_SDK_VERSION 35
)

# Qt for Android has no built-in TLS: HTTPS needs OpenSSL inside the APK.
# Pinned to a commit so builds are reproducible.
include(FetchContent)
FetchContent_Declare(android_openssl
    GIT_REPOSITORY https://github.com/KDAB/android_openssl.git
    GIT_TAG b71f1470962019bd89534a2919f5925f93bc5779
)
FetchContent_GetProperties(android_openssl)
if(NOT android_openssl_POPULATED)
    FetchContent_Populate(android_openssl)
endif()
include(${android_openssl_SOURCE_DIR}/android_openssl.cmake)
add_android_openssl_libraries(draiver)
