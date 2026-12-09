cmake_minimum_required(VERSION 3.14)

project(CMSC11_Machine_Problem LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Use a system-installed raylib when available. Otherwise fetch a compatible release.
find_package(raylib QUIET)
if(NOT raylib_FOUND)
    include(FetchContent)

    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_WAYLAND ON CACHE BOOL "" FORCE)
    set(GLFW_BUILD_X11 OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        raylib
        GIT_REPOSITORY "https://github.com/raysan5/raylib.git"
        GIT_TAG "99b0707988a581ca807c46e3ca686fa458eada01"
        GIT_PROGRESS TRUE
    )

    FetchContent_MakeAvailable(raylib)
endif()

set(PROJECT_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

set(PROJECT_SOURCES
    src/audio.c
    src/bubble.c
    src/campaign.c
    src/enemy.c
    src/game.c
    src/goalie.c
    src/input.c
    src/level.c
    src/level_loader.c
    src/library_hazards.c
    src/library_pillars.c
    src/library_tiles.c
    src/main.c
    src/menu.c
    src/paths.c
    src/player.c
    src/player_lee.c
    src/projectile.c
    src/save.c
    src/stage1_library.c
    src/ui.c
)

add_executable(CMSC11-Machine-Problem ${PROJECT_SOURCES})

target_include_directories(CMSC11-Machine-Problem PRIVATE ${PROJECT_INCLUDE_DIR})
target_link_libraries(CMSC11-Machine-Problem PRIVATE raylib)

target_compile_definitions(CMSC11-Machine-Problem PRIVATE
    PLATFORM_DESKTOP
    ASSETS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/Assets/"
    LEVELS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/levels/"
)

include(CTest)
if(BUILD_TESTING)
    add_executable(player_health_test tests/player_health_test.c src/player.c)
    target_include_directories(player_health_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(player_health_test PRIVATE raylib)
    add_test(NAME player_health COMMAND player_health_test)

    add_executable(walker_test tests/walker_test.c src/enemy.c src/player.c)
    target_include_directories(walker_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(walker_test PRIVATE raylib)
    add_test(NAME walker COMMAND walker_test)

    add_executable(bubble_test tests/bubble_test.c src/bubble.c src/player.c)
    target_include_directories(bubble_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(bubble_test PRIVATE raylib)
    add_test(NAME bubbles COMMAND bubble_test)

    add_executable(towel_glide_test tests/towel_glide_test.c src/player.c)
    target_include_directories(towel_glide_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(towel_glide_test PRIVATE raylib)
    add_test(NAME towel_glide COMMAND towel_glide_test)

    add_executable(projectile_test tests/projectile_test.c src/projectile.c src/enemy.c src/player.c)
    target_include_directories(projectile_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(projectile_test PRIVATE raylib)
    add_test(NAME projectile COMMAND projectile_test)

    add_executable(goalie_test tests/goalie_test.c src/goalie.c)
    target_include_directories(goalie_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(goalie_test PRIVATE raylib)
    add_test(NAME goalie COMMAND goalie_test)

    add_executable(library_pillars_test tests/library_pillars_test.c src/library_pillars.c src/paths.c)
    target_include_directories(library_pillars_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(library_pillars_test PRIVATE raylib)
    target_compile_definitions(library_pillars_test PRIVATE
        PLATFORM_DESKTOP
        ASSETS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/Assets/"
    )
    add_test(NAME library_pillars COMMAND library_pillars_test)

    add_executable(level_loader_test tests/level_loader_test.c src/level_loader.c src/paths.c)
    target_include_directories(level_loader_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(level_loader_test PRIVATE raylib)
    target_compile_definitions(level_loader_test PRIVATE
        PLATFORM_DESKTOP
        LEVELS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/levels/"
    )
    add_test(NAME level_loader COMMAND level_loader_test)

    add_executable(library_wind_test tests/library_wind_test.c src/library_hazards.c src/player.c src/paths.c)
    target_include_directories(library_wind_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(library_wind_test PRIVATE raylib)
    target_compile_definitions(library_wind_test PRIVATE
        PLATFORM_DESKTOP
        ASSETS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/Assets/"
    )
    add_test(NAME library_wind COMMAND library_wind_test)

    add_executable(level_transition_test tests/level_transition_test.c
        src/stage1_library.c src/library_tiles.c src/library_hazards.c
        src/library_pillars.c src/player_lee.c src/level_loader.c
        src/paths.c src/player.c src/goalie.c src/campaign.c)
    target_include_directories(level_transition_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(level_transition_test PRIVATE raylib)
    target_compile_definitions(level_transition_test PRIVATE
        PLATFORM_DESKTOP
        ASSETS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/Assets/"
        LEVELS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/levels/"
    )
    add_test(NAME level_transition COMMAND level_transition_test)

    add_executable(save_test tests/save_test.c src/save.c)
    target_include_directories(save_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(save_test PRIVATE raylib)
    add_test(NAME save COMMAND save_test)

    add_executable(campaign_test tests/campaign_test.c src/campaign.c)
    target_include_directories(campaign_test PRIVATE ${PROJECT_INCLUDE_DIR})
    add_test(NAME campaign COMMAND campaign_test)

    set(GAME_TEST_SOURCES ${PROJECT_SOURCES})
    list(REMOVE_ITEM GAME_TEST_SOURCES src/main.c)
    add_executable(encounter_reset_test tests/encounter_reset_test.c ${GAME_TEST_SOURCES})
    target_include_directories(encounter_reset_test PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(encounter_reset_test PRIVATE raylib)
    target_compile_definitions(encounter_reset_test PRIVATE
        PLATFORM_DESKTOP
        ASSETS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/Assets/"
        LEVELS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/levels/"
    )
    add_test(NAME encounter_reset COMMAND encounter_reset_test)
endif()

# Bundle the MSVC runtime next to the exe so the installer works on a clean PC.
if(MSVC)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
    include(InstallRequiredSystemLibraries)
endif()

install(TARGETS CMSC11-Machine-Problem RUNTIME DESTINATION .)
install(DIRECTORY Assets levels DESTINATION .)

message(STATUS "Configured ${PROJECT_NAME} with raylib support.")

