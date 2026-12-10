# Profile list sorting keys (header-only).
add_executable(group_sort_test ${CMAKE_CURRENT_LIST_DIR}/../group_sort_test.cpp)
target_include_directories(group_sort_test PRIVATE ${PROXOR_SRC})
target_link_libraries(group_sort_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME group_sort_test COMMAND group_sort_test)
