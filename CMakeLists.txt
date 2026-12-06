cmake_minimum_required(VERSION 3.16)
project(game1945 C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(FetchContent)

# ============================================================================
# 1. Dipendenze esterne (raylib + clove-unit)
# ============================================================================

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        5.5
        GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(raylib)

FetchContent_Declare(
        clove_unit
        GIT_REPOSITORY https://github.com/fdefelici/clove-unit.git
        GIT_TAG        master
        GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(clove_unit)

# ============================================================================
# 2. Libreria aiv-collections (in extern/aiv-collections)
# ============================================================================

add_library(aiv_collections STATIC
        extern/aiv-collections/aiv_vector.c
        extern/aiv-collections/aiv_list.c
        extern/aiv-collections/aiv_dictionary.c
)
target_include_directories(aiv_collections PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/extern/aiv-collections
)

# ============================================================================
# 3. Libreria core (logica di gioco condivisa tra eseguibile e unit test)
# ============================================================================

add_library(game1945_core STATIC
        src/game.c
        src/entities.c
        src/audio.c
        src/assets.c
)
target_include_directories(game1945_core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(game1945_core PUBLIC
        raylib
        aiv_collections
)

if (UNIX AND NOT APPLE)
    target_link_libraries(game1945_core PUBLIC m)
endif()

if (MSVC)
    target_compile_options(game1945_core PRIVATE /W4)
else()
    target_compile_options(game1945_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ============================================================================
# 4. Eseguibile principale del gioco
# ============================================================================

set(GAME_SOURCES src/main.c)
if(WIN32)
    list(APPEND GAME_SOURCES assets/app.rc)
endif()

add_executable(game1945 ${GAME_SOURCES})
target_link_libraries(game1945 PRIVATE game1945_core)

# Copia automatica della cartella assets accanto all'eseguibile (se presente)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET game1945 POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:game1945>/assets"
    )
endif()

# ============================================================================
# 5. Unit Test con CLove-Unit + CTest
# ============================================================================

option(BUILD_TESTS "Compila gli unit test con clove-unit" ON)

if (BUILD_TESTS)
    enable_testing()

    add_executable(game1945_tests
            tests/main_test.c
            tests/test_entities.c
    )
    target_include_directories(game1945_tests PRIVATE
            ${clove_unit_SOURCE_DIR}
    )
    target_link_libraries(game1945_tests PRIVATE
            game1945_core
    )

    add_test(NAME Game1945UnitTests COMMAND game1945_tests)
endif()