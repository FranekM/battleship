cmake_minimum_required(VERSION 3.14)
project(battleship CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BATTLESHIP_BUILD_TESTS "Build the unit tests" ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(BATTLESHIP_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# Everything except terminal code, so the tests can link it.
add_library(battleship_core STATIC
        src/game/Ship.cpp
        src/game/Board.cpp
        src/game/Player.cpp
        src/game/Fleet.cpp
        src/game/FleetValidator.cpp
        src/game/Match.cpp
        src/game/TrackingGrid.cpp
        src/ai/ShotStrategy.cpp
        src/ai/RandomStrategy.cpp
        src/ai/HuntTargetStrategy.cpp
        src/ai/ProbabilityStrategy.cpp
        src/io/FleetConfig.cpp
        src/app/Options.cpp
        src/app/Command.cpp
        src/app/LocalSession.cpp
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

if(BATTLESHIP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
