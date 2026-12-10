# Share-link query flags (header-only, Qt Core only).
add_executable(link_flags_test ${CMAKE_CURRENT_LIST_DIR}/../link_flags_test.cpp)
target_include_directories(link_flags_test PRIVATE ${PROXOR_SRC})
target_link_libraries(link_flags_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME link_flags_test COMMAND link_flags_test)
