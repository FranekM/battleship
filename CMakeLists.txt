cmake_minimum_required(VERSION 3.12)
project(battleship CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(battleship
        src/main.cpp
        src/game/Board.cpp
        src/game/Group.cpp
        src/game/Ship.cpp
        src/render/BasicASCII.cpp
        src/render/Drawable.cpp
        src/render/GraphicsContext.cpp
        src/render/Matrix.cpp
        src/render/Pixel.cpp
        )

target_include_directories(battleship PRIVATE ${CMAKE_SOURCE_DIR}/src)

# The game opens player1.txt / player2.txt from the working directory,
# so copy the fleet configs next to the binary after each build.
add_custom_command(TARGET battleship POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:battleship>)
