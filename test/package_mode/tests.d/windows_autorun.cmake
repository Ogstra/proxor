# Windows Run-key autostart value (Qt Core only, runs on every runner).
add_executable(windows_autorun_test
    ${CMAKE_CURRENT_LIST_DIR}/../windows_autorun_test.cpp
    ${PROXOR_SRC}/platform/WindowsAutorun.cpp)
target_include_directories(windows_autorun_test PRIVATE ${PROXOR_SRC})
target_link_libraries(windows_autorun_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME windows_autorun_test COMMAND windows_autorun_test)

# System Proxy bypass list for WinINet (header-only, runs on every OS).
add_executable(windows_proxy_bypass_test ${CMAKE_CURRENT_LIST_DIR}/../windows_proxy_bypass_test.cpp)
target_include_directories(windows_proxy_bypass_test PRIVATE ${PROXOR_SRC})
target_link_libraries(windows_proxy_bypass_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME windows_proxy_bypass_test COMMAND windows_proxy_bypass_test)

# Proxor's block in the Windows hosts file (header-only, runs on every OS).
add_executable(hosts_block_test ${CMAKE_CURRENT_LIST_DIR}/../hosts_block_test.cpp)
target_include_directories(hosts_block_test PRIVATE ${PROXOR_SRC})
target_link_libraries(hosts_block_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME hosts_block_test COMMAND hosts_block_test)

# Windows command-line quoting for elevated launches (header-only, runs on every OS).
add_executable(windows_command_line_test ${CMAKE_CURRENT_LIST_DIR}/../windows_command_line_test.cpp)
target_include_directories(windows_command_line_test PRIVATE ${PROXOR_SRC})
target_link_libraries(windows_command_line_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME windows_command_line_test COMMAND windows_command_line_test)
