cmake_minimum_required(VERSION 3.24)
project(rpp_infodash_preview LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "The dashboard preview uses LVGL's native Windows driver.")
endif()

include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h" CACHE PATH "" FORCE)

FetchContent_Declare(lvgl
    URL https://github.com/lvgl/lvgl/archive/refs/tags/v9.5.0.tar.gz
    URL_HASH SHA256=34a955cdf3a2d005507b704e87357af669a114523b6d3f77b5344fdc68717bc6
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(lvgl)

add_executable(dashboard_preview
    main.cpp
    ../src/views/weather_conditions.cpp
    ../src/views/dashboard_view.cpp
    ../src/views/fonts/weather_icons_font.cpp
)
target_compile_features(dashboard_preview PRIVATE cxx_std_17)
target_include_directories(dashboard_preview PRIVATE ../include)
target_link_libraries(dashboard_preview PRIVATE lvgl::lvgl user32 gdi32)

if(MSVC)
    target_compile_options(lvgl PRIVATE /utf-8)
    target_compile_options(dashboard_preview PRIVATE /utf-8 /W4)
    target_compile_definitions(lvgl PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(weather_conditions_test ../tests/weather_conditions_test.cpp ../src/views/weather_conditions.cpp)
    target_include_directories(weather_conditions_test PRIVATE ../include)
    target_compile_features(weather_conditions_test PRIVATE cxx_std_17)
    add_test(NAME weather_conditions COMMAND weather_conditions_test)

    add_executable(refresh_policy_test ../tests/refresh_policy_test.cpp
        ../src/app/refresh_policy.cpp)
    target_include_directories(refresh_policy_test PRIVATE ../include)
    target_compile_features(refresh_policy_test PRIVATE cxx_std_17)
    add_test(NAME refresh_policy COMMAND refresh_policy_test)

    add_executable(renderer_state_test ../tests/renderer_state_test.cpp
        ../src/views/dashboard_view.cpp ../src/views/fonts/weather_icons_font.cpp)
    target_include_directories(renderer_state_test PRIVATE ../include)
    target_compile_features(renderer_state_test PRIVATE cxx_std_17)
    target_link_libraries(renderer_state_test PRIVATE lvgl::lvgl user32 gdi32)
    add_test(NAME renderer_states COMMAND renderer_state_test)
    add_executable(display_bridge_test ../tests/display_bridge_test.cpp
        ../src/hardware/epaper_display.cpp ../src/views/dashboard_view.cpp ../src/views/fonts/weather_icons_font.cpp)
    target_include_directories(display_bridge_test PRIVATE ../tests/display_stubs ../include)
    target_compile_features(display_bridge_test PRIVATE cxx_std_17)
    target_link_libraries(display_bridge_test PRIVATE lvgl::lvgl user32 gdi32)
    add_test(NAME display_bridge COMMAND display_bridge_test)
endif()
