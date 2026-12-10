# Share-link query flags (header-only, Qt Core only).
add_executable(link_flags_test ${CMAKE_CURRENT_LIST_DIR}/../link_flags_test.cpp)
target_include_directories(link_flags_test PRIVATE ${PROXOR_SRC})
target_link_libraries(link_flags_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME link_flags_test COMMAND link_flags_test)

# Hysteria2 port hopping fields for sing-box (header-only).
add_executable(hop_ports_test ${CMAKE_CURRENT_LIST_DIR}/../hop_ports_test.cpp)
target_include_directories(hop_ports_test PRIVATE ${PROXOR_SRC})
target_link_libraries(hop_ports_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME hop_ports_test COMMAND hop_ports_test)

# Lenient base64 decoding of subscription bodies (header-only).
add_executable(subscription_base64_test ${CMAKE_CURRENT_LIST_DIR}/../subscription_base64_test.cpp)
target_include_directories(subscription_base64_test PRIVATE ${PROXOR_SRC})
target_link_libraries(subscription_base64_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME subscription_base64_test COMMAND subscription_base64_test)

# Clash Hysteria bandwidth strings with units (header-only).
add_executable(clash_bandwidth_test ${CMAKE_CURRENT_LIST_DIR}/../clash_bandwidth_test.cpp)
target_include_directories(clash_bandwidth_test PRIVATE ${PROXOR_SRC})
target_link_libraries(clash_bandwidth_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME clash_bandwidth_test COMMAND clash_bandwidth_test)

# Custom core config carried by imported proxor:// profiles (header-only).
add_executable(imported_custom_config_test ${CMAKE_CURRENT_LIST_DIR}/../imported_custom_config_test.cpp)
target_include_directories(imported_custom_config_test PRIVATE ${PROXOR_SRC})
target_link_libraries(imported_custom_config_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME imported_custom_config_test COMMAND imported_custom_config_test)
