# Per-server DNS strategies as sing-box 1.14 accepts them (header-only).
add_executable(dns_strategy_test ${CMAKE_CURRENT_LIST_DIR}/../dns_strategy_test.cpp)
target_include_directories(dns_strategy_test PRIVATE ${PROXOR_SRC})
target_link_libraries(dns_strategy_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME dns_strategy_test COMMAND dns_strategy_test)
