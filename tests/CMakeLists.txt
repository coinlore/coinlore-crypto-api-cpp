add_executable(coinlore_tests main.cpp client_test.cpp)
# The tests use C++20 designated initializers; the library itself needs only C++17.
target_compile_features(coinlore_tests PRIVATE cxx_std_20)
target_link_libraries(coinlore_tests PRIVATE coinlore::crypto_api)
target_include_directories(coinlore_tests PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_compile_definitions(coinlore_tests PRIVATE COINLORE_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
coinlore_warnings(coinlore_tests)
add_test(NAME unit COMMAND coinlore_tests)

# Calls the real API when COINLORE_LIVE=1; passes without calling it otherwise.
add_executable(coinlore_live_tests main.cpp live_test.cpp)
target_link_libraries(coinlore_live_tests PRIVATE coinlore::crypto_api)
coinlore_warnings(coinlore_live_tests)
add_test(NAME live COMMAND coinlore_live_tests)

if(MSVC)
  target_compile_definitions(coinlore_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_compile_definitions(coinlore_live_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
