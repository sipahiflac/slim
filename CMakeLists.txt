cmake_minimum_required(VERSION 3.22)

if (APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS deployment version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS Universal Binary architectures")
endif()

project(SamplerPlugin VERSION 1.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    message(STATUS "Including local JUCE framework...")
    add_subdirectory(JUCE)
else()
    message(STATUS "Fetching JUCE 8.0.4 via FetchContent...")
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# Keep the WebView2 SDK self-contained in this project. JUCE's finder looks
# for Microsoft.Web.WebView2* package directories inside this location.
if (WIN32)
    set(JUCE_WEBVIEW2_PACKAGE_LOCATION
        "${CMAKE_CURRENT_SOURCE_DIR}/webview2_packages"
        CACHE PATH "Local WebView2 NuGet package location" FORCE)
endif()

if (APPLE)
    set(PLUGIN_FORMATS VST3 AU Standalone)
    set(WEBVIEW2_REQUIRED FALSE)
else()
    set(PLUGIN_FORMATS VST3 Standalone)
    set(WEBVIEW2_REQUIRED TRUE)
endif()

juce_add_plugin(SamplerPlugin
    COMPANY_NAME "Scrap Brain Audio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_AUTO_MANIFEST FALSE
    PLUGIN_MANUFACTURER_CODE Scrb
    PLUGIN_CODE Smpl
    BUNDLE_ID com.scrapbrainaudio.SamplerPlugin
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "WHORL"
    NEEDS_WEBVIEW2 ${WEBVIEW2_REQUIRED}
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/installer/assets/app_icon.png"
)

juce_generate_juce_header(SamplerPlugin)

target_sources(SamplerPlugin PRIVATE
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

if (WIN32)
    target_compile_definitions(SamplerPlugin PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2=1
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_USE_WINDOWS_MEDIA_FORMATS=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
    )
else()
    target_compile_definitions(SamplerPlugin PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
    )
endif()

target_link_libraries(SamplerPlugin PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
    juce::juce_data_structures
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

if (WIN32)
    set(WEBVIEW2_DLL "${CMAKE_CURRENT_SOURCE_DIR}/webview2_packages/Microsoft.Web.WebView2.1.0.2210.55/runtimes/win-x64/native/WebView2Loader.dll")

    add_custom_command(
        TARGET SamplerPlugin_Standalone POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/ui"
                "$<TARGET_FILE_DIR:SamplerPlugin_Standalone>/ui"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${WEBVIEW2_DLL}"
                "$<TARGET_FILE_DIR:SamplerPlugin_Standalone>/WebView2Loader.dll"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/logo.webp"
                "$<TARGET_FILE_DIR:SamplerPlugin_Standalone>/ui/logo.webp"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/License.webp"
                "$<TARGET_FILE_DIR:SamplerPlugin_Standalone>/ui/License.webp"
        COMMENT "Copying Web UI resources and WebView2Loader.dll to Standalone build folder..."
    )

    add_custom_command(
        TARGET SamplerPlugin_VST3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/ui"
                "$<TARGET_FILE_DIR:SamplerPlugin_VST3>/ui"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${WEBVIEW2_DLL}"
                "$<TARGET_FILE_DIR:SamplerPlugin_VST3>/WebView2Loader.dll"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/logo.webp"
                "$<TARGET_FILE_DIR:SamplerPlugin_VST3>/ui/logo.webp"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/License.webp"
                "$<TARGET_FILE_DIR:SamplerPlugin_VST3>/ui/License.webp"
        COMMENT "Copying Web UI resources and WebView2Loader.dll to VST3 build folder..."
    )
elseif (APPLE)
    # macOS: Copy UI resources and brand assets into bundle Resources/ui directory
    add_custom_command(
        TARGET SamplerPlugin_VST3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/ui"
                "$<TARGET_BUNDLE_DIR:SamplerPlugin_VST3>/Contents/Resources/ui"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/logo.webp"
                "$<TARGET_BUNDLE_DIR:SamplerPlugin_VST3>/Contents/Resources/ui/logo.webp"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/License.webp"
                "$<TARGET_BUNDLE_DIR:SamplerPlugin_VST3>/Contents/Resources/ui/License.webp"
        COMMENT "Copying Web UI resources and assets to VST3 bundle..."
    )

    add_custom_command(
        TARGET SamplerPlugin_AU POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/ui"
                "$<TARGET_BUNDLE_DIR:SamplerPlugin_AU>/Contents/Resources/ui"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/logo.webp"
                "$<TARGET_BUNDLE_DIR:SamplerPlugin_AU>/Contents/Resources/ui/logo.webp"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/License.webp"
                "$<TARGET_BUNDLE_DIR:SamplerPlugin_AU>/Contents/Resources/ui/License.webp"
        COMMENT "Copying Web UI resources and assets to AU bundle..."
    )

    add_custom_command(
        TARGET SamplerPlugin_Standalone POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/ui"
                "$<TARGET_BUNDLE_DIR:SamplerPlugin_Standalone>/Contents/Resources/ui"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/logo.webp"
                "$<TARGET_BUNDLE_DIR:SamplerPlugin_Standalone>/Contents/Resources/ui/logo.webp"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/Source/asset/License.webp"
                "$<TARGET_BUNDLE_DIR:SamplerPlugin_Standalone>/Contents/Resources/ui/License.webp"
        COMMENT "Copying Web UI resources and assets to Standalone App bundle..."
    )
endif()
