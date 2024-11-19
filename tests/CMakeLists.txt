include(use_string_version)

set(test_name "rt_test")
add_executable(
    ${test_name}
    # main.cpp
)

target_include_directories(${test_name} PRIVATE ${PROJECT_SOURCE_DIR}/src)

target_link_libraries(${test_name} PRIVATE GTest::gtest_main gen_server
                                           proactor rpc_server stun sml)
if(NOT MSVC)
    target_link_libraries(${test_name} PRIVATE -static-libstdc++ -static-libgcc)
endif()

add_test(NAME ${test_name} COMMAND $<TARGET_FILE:${test_name}>)
