# FleetConfigTest writes its scratch files into this module's build directory.
battleship_add_tests(io
        LIBS battleship_core
        SOURCES
            FleetConfigTest.cpp)
