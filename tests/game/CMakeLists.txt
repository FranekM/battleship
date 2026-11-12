battleship_add_tests(game
        LIBS battleship_core
        SOURCES
            ShipTest.cpp
            BoardTest.cpp
            MatchTest.cpp
            TrackingGridTest.cpp
            FleetTest.cpp
            FleetValidatorTest.cpp)
