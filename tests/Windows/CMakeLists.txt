# SPDX-License-Identifier: MPL-2.0
add_executable(CoreTest CoreTest.cpp)
target_compile_definitions(LyntraNet PRIVATE LT_PRINT_RETURN_OBJECT)
target_compile_definitions(LyntraNet PRIVATE LT_PRINT_RETURN_TO_STRING)
target_compile_definitions(LyntraNet PRIVATE LT_PRINT_RETURN_COMPLETED)
target_compile_definitions(LyntraNet PRIVATE LT_PRINT_RETURN_ERROR)
target_link_libraries(CoreTest PRIVATE LyntraNet)
target_include_directories(CoreTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(TestClient TestClient.cpp)
target_link_libraries(TestClient PRIVATE ws2_32)

add_test(NAME LyntraNetTests COMMAND CoreTest)
