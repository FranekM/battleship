# Helpers for the network tests: session set-up, and raw clients and servers that
# play hostile peers. TestSupport.h is header-only and needs no target.
add_library(net_test_support STATIC NetTestSupport.cpp)
target_include_directories(net_test_support PUBLIC ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(net_test_support PUBLIC battleship_net ixwebsocket Catch2::Catch2)
target_compile_options(net_test_support PRIVATE ${BATTLESHIP_WARNINGS})
