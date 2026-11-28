cmake_minimum_required(VERSION 3.18)
project(RainDefender LANGUAGES CXX)
set(RAIN_DEFAULT_SERVER_URL "http://localhost:8000" CACHE STRING "Default server URL baked into the desktop app")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/qt" "/usr/local/opt/qt")
find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia Network WebSockets)
add_executable(RainDefender WIN32 MACOSX_BUNDLE main.cpp Profile.cpp NetworkService.cpp NetworkService.h Menu.cpp Assets.cpp Player.cpp RainSystem.cpp ItemSystem.cpp HudRenderer.cpp GameWidget.cpp Screens.cpp Campaign.cpp ForgeStage.cpp FrozenPass.cpp SiegeStage.cpp)
set_target_properties(RainDefender PROPERTIES AUTOMOC ON)
target_link_libraries(RainDefender PRIVATE Qt6::Widgets Qt6::Multimedia Qt6::Network Qt6::WebSockets)
target_compile_definitions(RainDefender PRIVATE RAIN_DEFAULT_SERVER_URL=\"${RAIN_DEFAULT_SERVER_URL}\")
if(WIN32)
    target_compile_definitions(RainDefender PRIVATE NOMINMAX _USE_MATH_DEFINES)
endif()
qt_add_resources(RainDefender siege_audio PREFIX "/" FILES audio/bridge-lock.wav audio/wrench-snap.wav)

# Keep locally built macOS bundles self-contained just like the CI release bundle.
if(APPLE)
    add_custom_command(TARGET RainDefender POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/../assets"
            "$<TARGET_FILE_DIR:RainDefender>/../Resources/assets"
        VERBATIM)
endif()

# Preserve the historical lowercase executable name on other local CMake builds.
if(NOT WIN32 AND NOT APPLE)
    set_target_properties(RainDefender PROPERTIES OUTPUT_NAME rain_defender)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(campaign_test tests/CampaignTest.cpp Campaign.cpp)
    target_include_directories(campaign_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME campaign_transitions COMMAND campaign_test)
endif()
