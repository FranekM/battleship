# The session tests use real sockets on localhost; the timeout stops a hung test
# from blocking the run.
battleship_add_tests(net
        LIBS battleship_net net_test_support
        TIMEOUT 60
        SOURCES
            ProtocolTest.cpp
            SafeTextTest.cpp
            NetworkGameTest.cpp
            HostSessionTest.cpp
            RemoteSessionTest.cpp)
