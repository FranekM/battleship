cmake_minimum_required(VERSION 3.14)
project(battleship CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BATTLESHIP_BUILD_TESTS "Build the unit tests" ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(BATTLESHIP_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# Game rules and config I/O, with no terminal code, so the tests can link it.
add_library(battleship_core STATIC
        src/game/Types.cpp
        src/game/Ship.cpp
        src/game/Board.cpp
        src/game/Player.cpp
        src/game/FleetValidator.cpp
        src/io/FleetConfig.cpp
        )
target_include_directories(battleship_core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_compile_options(battleship_core PRIVATE ${BATTLESHIP_WARNINGS})

add_executable(battleship
        src/main.cpp
        src/app/Game.cpp
        src/render/Screen.cpp
        src/render/Views.cpp
        )
target_link_libraries(battleship PRIVATE battleship_core)
target_compile_options(battleship PRIVATE ${BATTLESHIP_WARNINGS})

# The game opens player1.txt / player2.txt from the working directory,
# so copy the fleet configs next to the binary after each build.
add_custom_command(TARGET battleship POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:battleship>)

if(BATTLESHIP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
