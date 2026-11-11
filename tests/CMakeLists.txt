include(FetchContent)
FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.7.1
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Catch2)

add_executable(battleship_tests
        ShipTest.cpp
        BoardTest.cpp
        FleetValidatorTest.cpp
        FleetConfigTest.cpp
        FleetTest.cpp
        OptionsTest.cpp
        CommandTest.cpp
        MatchTest.cpp
        TrackingGridTest.cpp
        StrategyTest.cpp
        LocalSessionTest.cpp
        )
target_link_libraries(battleship_tests PRIVATE battleship_core Catch2::Catch2WithMain)
target_compile_options(battleship_tests PRIVATE ${BATTLESHIP_WARNINGS})

include(Catch)
catch_discover_tests(battleship_tests WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
