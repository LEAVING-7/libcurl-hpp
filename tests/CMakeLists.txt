find_package(doctest CONFIG REQUIRED)

add_executable(curl_hpp_tests test_curl_hpp.cpp)

target_link_libraries(
  curl_hpp_tests
  PRIVATE curl_hpp::curl_hpp doctest::doctest)

include(GNUInstallDirs)

add_test(NAME curl_hpp_tests COMMAND curl_hpp_tests)
