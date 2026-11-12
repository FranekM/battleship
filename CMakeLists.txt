cmake_minimum_required(VERSION 3.14)
project(battleship CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BATTLESHIP_BUILD_TESTS "Build the unit tests" ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(BATTLESHIP_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# --- Third-party libraries ---------------------------------------------------
include(FetchContent)

# Give extracted downloads the extraction time, so a changed URL triggers a rebuild.
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# JSON for the network protocol.
FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)

# WebSocket client and server. Compression (zlib) isn't worth it for messages this
# small. TLS, needed for wss:// addresses such as Cloudflare tunnels, is turned on
# when OpenSSL is installed (Debian/Ubuntu: libssl-dev).
set(USE_ZLIB OFF CACHE BOOL "" FORCE)
set(IXWEBSOCKET_INSTALL OFF CACHE BOOL "" FORCE)
find_package(OpenSSL QUIET)
if(OpenSSL_FOUND)
    set(USE_TLS ON CACHE BOOL "" FORCE)
    set(USE_OPEN_SSL ON CACHE BOOL "" FORCE)
    message(STATUS "battleship: OpenSSL found, wss:// supported")
else()
    set(USE_TLS OFF CACHE BOOL "" FORCE)
    message(STATUS "battleship: OpenSSL not found, ws:// only (install libssl-dev for wss://)")
endif()
FetchContent_Declare(
        ixwebsocket
        GIT_REPOSITORY https://github.com/machinezone/IXWebSocket.git
        GIT_TAG v11.4.5
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(json ixwebsocket)

# Third-party code: its warnings are not ours to fix.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ixwebsocket PRIVATE -w)
endif()

# --- Our code ----------------------------------------------------------------

# Everything except terminal and socket code, so the tests can link it.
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
        src/net/Protocol.cpp
        src/net/SafeText.cpp
        src/app/Options.cpp
        src/app/Command.cpp
        src/app/LocalSession.cpp
        )
target_include_directories(battleship_core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(battleship_core PUBLIC nlohmann_json::nlohmann_json)
target_compile_options(battleship_core PRIVATE ${BATTLESHIP_WARNINGS})

# Online play: the sessions that talk over WebSocket.
add_library(battleship_net STATIC
        src/net/HostSession.cpp
        src/net/RemoteSession.cpp
        )
target_link_libraries(battleship_net PUBLIC battleship_core PRIVATE ixwebsocket)
target_compile_options(battleship_net PRIVATE ${BATTLESHIP_WARNINGS})

add_executable(battleship
        src/main.cpp
        src/app/Game.cpp
        src/render/Screen.cpp
        src/render/Views.cpp
        )
target_link_libraries(battleship PRIVATE battleship_net)
target_compile_options(battleship PRIVATE ${BATTLESHIP_WARNINGS})

# MCP server: lets an AI assistant (e.g. Claude Code) join a hosted game as the guest.
# The library has no sockets, so its tests can drive it with a LocalSession.
add_library(battleship_mcp STATIC
        src/mcp/TextView.cpp
        src/mcp/GameTools.cpp
        src/mcp/McpServer.cpp
        )
target_link_libraries(battleship_mcp PUBLIC battleship_core)
target_compile_options(battleship_mcp PRIVATE ${BATTLESHIP_WARNINGS})

add_executable(battleship-mcp src/mcp/main.cpp)
target_link_libraries(battleship-mcp PRIVATE battleship_mcp battleship_net)
target_compile_options(battleship-mcp PRIVATE ${BATTLESHIP_WARNINGS})

if(BATTLESHIP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
