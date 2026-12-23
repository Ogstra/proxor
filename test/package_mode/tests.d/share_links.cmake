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

# The real profile beans: share-link round trips and the outbound given to sing-box.
find_package(Qt6 REQUIRED COMPONENTS Gui Widgets Network)
add_executable(share_link_roundtrip_test ${CMAKE_CURRENT_LIST_DIR}/../share_link_roundtrip_test.cpp
        ${PROXOR_SRC}/fmt/Link2Bean.cpp
        ${PROXOR_SRC}/fmt/Bean2Link.cpp
        ${PROXOR_SRC}/fmt/Bean2CoreObj_box.cpp
        ${PROXOR_SRC}/fmt/Bean2External.cpp
        ${PROXOR_SRC}/fmt/AbstractBean.cpp
        ${PROXOR_SRC}/main/ProxorGui.cpp
        ${PROXOR_SRC}/main/ProxorGui_Utils.cpp
        ${PROXOR_SRC}/main/PackageMode.cpp
        ${PROXOR_SRC}/main/PackagePolicy.cpp
        ${PROXOR_SRC}/../3rdparty/base64.cpp)
target_include_directories(share_link_roundtrip_test PRIVATE ${PROXOR_SRC} ${PROXOR_SRC}/..)
target_link_libraries(share_link_roundtrip_test PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network Qt6::Test)
add_test(NAME share_link_roundtrip_test COMMAND share_link_roundtrip_test)
set_tests_properties(share_link_roundtrip_test PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
target_compile_definitions(share_link_roundtrip_test PRIVATE NKR_VERSION="0.0.0")
