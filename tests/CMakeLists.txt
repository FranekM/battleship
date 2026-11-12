include(FetchContent)
FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.7.1
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Catch2)
include(Catch)

# One test executable per module, mirroring src/:
#
#   battleship_add_tests(<module> LIBS <libs...> SOURCES <files...> [TIMEOUT <seconds>])
#
# builds battleship_<module>_tests and registers its test cases with ctest under
# the label <module>, so `ctest -L <module>` runs just that module. Each executable
# links only what its module needs.
function(battleship_add_tests module)
    cmake_parse_arguments(ARG "" "TIMEOUT" "LIBS;SOURCES" ${ARGN})
    set(target battleship_${module}_tests)

    add_executable(${target} ${ARG_SOURCES})
    # tests/ on the include path for the shared helpers in tests/support/.
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/tests)
    target_link_libraries(${target} PRIVATE ${ARG_LIBS} Catch2::Catch2WithMain)
    target_compile_options(${target} PRIVATE ${BATTLESHIP_WARNINGS})

    set(properties LABELS ${module})
    if(ARG_TIMEOUT)
        list(APPEND properties TIMEOUT ${ARG_TIMEOUT})
    endif()
    catch_discover_tests(${target} WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
                         PROPERTIES ${properties})
endfunction()

add_subdirectory(support)
add_subdirectory(game)
add_subdirectory(ai)
add_subdirectory(io)
add_subdirectory(app)
add_subdirectory(net)
add_subdirectory(mcp)
