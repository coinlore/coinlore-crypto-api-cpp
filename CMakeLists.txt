cmake_minimum_required(VERSION 3.16)

project(coinlore-crypto-api
  VERSION 1.0.0
  DESCRIPTION "Free cryptocurrency API client for C++: CoinLore API v2"
  HOMEPAGE_URL "https://github.com/coinlore/coinlore-crypto-api-cpp"
  LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(COINLORE_TOP_LEVEL ON)
else()
  set(COINLORE_TOP_LEVEL OFF)
endif()

option(COINLORE_BUILD_TESTS "Build the tests" ${COINLORE_TOP_LEVEL})
option(COINLORE_BUILD_EXAMPLES "Build the examples" ${COINLORE_TOP_LEVEL})
option(COINLORE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(COINLORE_INSTALL "Generate the install target" ON)

include(GNUInstallDirs)

find_package(CURL REQUIRED)
find_package(nlohmann_json 3.10 REQUIRED)

add_library(coinlore_crypto_api
  src/client.cpp
  src/curl_transport.cpp
  src/decimal.cpp
  src/models.cpp)
add_library(coinlore::crypto_api ALIAS coinlore_crypto_api)

target_compile_features(coinlore_crypto_api PUBLIC cxx_std_17)
target_include_directories(coinlore_crypto_api
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  PRIVATE src)
target_link_libraries(coinlore_crypto_api PUBLIC nlohmann_json::nlohmann_json PRIVATE CURL::libcurl)
set_target_properties(coinlore_crypto_api PROPERTIES
  EXPORT_NAME crypto_api
  OUTPUT_NAME coinlore-crypto-api
  VERSION ${PROJECT_VERSION}
  SOVERSION ${PROJECT_VERSION_MAJOR}
  WINDOWS_EXPORT_ALL_SYMBOLS ON)

function(coinlore_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /utf-8 $<$<BOOL:${COINLORE_WARNINGS_AS_ERRORS}>:/WX>)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow
      $<$<BOOL:${COINLORE_WARNINGS_AS_ERRORS}>:-Werror>)
  endif()
endfunction()
coinlore_warnings(coinlore_crypto_api)

if(COINLORE_INSTALL)
  include(CMakePackageConfigHelpers)
  set(COINLORE_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/coinlore-crypto-api)
  install(TARGETS coinlore_crypto_api EXPORT coinlore-crypto-api-targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(EXPORT coinlore-crypto-api-targets NAMESPACE coinlore:: DESTINATION ${COINLORE_CMAKE_DIR})
  configure_package_config_file(cmake/coinlore-crypto-api-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/coinlore-crypto-api-config.cmake
    INSTALL_DESTINATION ${COINLORE_CMAKE_DIR})
  write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/coinlore-crypto-api-config-version.cmake
    COMPATIBILITY SameMajorVersion)
  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/coinlore-crypto-api-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/coinlore-crypto-api-config-version.cmake
    DESTINATION ${COINLORE_CMAKE_DIR})
endif()

if(COINLORE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(COINLORE_BUILD_EXAMPLES)
  add_executable(coinlore_quickstart examples/quickstart.cpp)
  target_link_libraries(coinlore_quickstart PRIVATE coinlore::crypto_api)
  coinlore_warnings(coinlore_quickstart)
endif()
