target_sources(draiver PRIVATE src/platform/ios/iosbridge.mm)
set_source_files_properties(src/platform/ios/iosbridge.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
target_link_libraries(draiver PRIVATE "-framework UIKit" "-framework Foundation")

set(ios_dir "${PROJECT_SOURCE_DIR}/platform/ios")
set(ios_resources
    "${ios_dir}/Assets.xcassets"
    "${ios_dir}/PrivacyInfo.xcprivacy")
target_sources(draiver PRIVATE ${ios_resources})
set_source_files_properties(${ios_resources} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

set_target_properties(draiver PROPERTIES
    OUTPUT_NAME "Draiver"
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST "${ios_dir}/Info.plist.in"
    MACOSX_BUNDLE_BUNDLE_NAME "Draiver"
    MACOSX_BUNDLE_GUI_IDENTIFIER "${DRAIVER_BUNDLE_ID}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${DRAIVER_BUILD_NUMBER}"
    QT_IOS_LAUNCH_SCREEN "${ios_dir}/LaunchScreen.storyboard"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${DRAIVER_BUNDLE_ID}"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
    XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "16.0"
    XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon"
)

# `xcodebuild archive` only keeps installed products.
set_target_properties(draiver PROPERTIES
    XCODE_ATTRIBUTE_SKIP_INSTALL NO
    XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)")
set_target_properties(draiver_core PROPERTIES XCODE_ATTRIBUTE_SKIP_INSTALL YES)

# Manual signing applies to the app target only: static libraries reject profiles.
if(DRAIVER_IOS_PROFILE_NAME)
    set_target_properties(draiver PROPERTIES
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual"
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${DRAIVER_IOS_TEAM_ID}"
        XCODE_ATTRIBUTE_PROVISIONING_PROFILE_SPECIFIER "${DRAIVER_IOS_PROFILE_NAME}"
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "${DRAIVER_IOS_SIGN_IDENTITY}")
endif()
