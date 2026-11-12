# The MCP server: protocol handling, text views and tools (with a LocalSession), plus
# a real guest joining a HostSession over localhost; hence the network libraries.
battleship_add_tests(mcp
        LIBS battleship_mcp battleship_net net_test_support
        TIMEOUT 60
        SOURCES
            McpServerTest.cpp
            TextViewTest.cpp
            GameToolsTest.cpp
            McpNetworkTest.cpp)
