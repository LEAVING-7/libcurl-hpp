cmake_minimum_required(VERSION 3.21)

project(curl_hpp VERSION 0.1.0 LANGUAGES CXX)

add_library(curl_hpp INTERFACE)
add_library(curl_hpp::curl_hpp ALIAS curl_hpp)

target_include_directories(
  curl_hpp
  INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

target_compile_features(curl_hpp INTERFACE cxx_std_17)

find_package(CURL REQUIRED)

target_link_libraries(curl_hpp INTERFACE CURL::libcurl)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(
  TARGETS curl_hpp
  EXPORT curl_hppTargets)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(
  EXPORT curl_hppTargets
  FILE curl_hppTargets.cmake
  NAMESPACE curl_hpp::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/curl_hpp)

configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/curl_hppConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/curl_hppConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/curl_hpp)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/curl_hppConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion)

install(
  FILES
    ${CMAKE_CURRENT_BINARY_DIR}/curl_hppConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/curl_hppConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/curl_hpp)

include(CTest)

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
