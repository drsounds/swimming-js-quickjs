cmake_minimum_required(VERSION 3.21)
project(swimming-js-quickjs VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

if(NOT TARGET swimming-js::swimming-js)
  find_package(swimming-js CONFIG REQUIRED)
endif()
find_package(qjs CONFIG REQUIRED)

add_library(swimming_js_quickjs
  src/quickjs_engine.cpp
)
add_library(swimming-js-quickjs::swimming-js-quickjs ALIAS swimming_js_quickjs)
set_target_properties(swimming_js_quickjs PROPERTIES EXPORT_NAME swimming-js-quickjs OUTPUT_NAME swimming_js_quickjs WINDOWS_EXPORT_ALL_SYMBOLS ON)
target_compile_features(swimming_js_quickjs PUBLIC cxx_std_17)
target_include_directories(swimming_js_quickjs PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(swimming_js_quickjs
  PUBLIC swimming-js::swimming-js
  PRIVATE qjs
)
if(MSVC)
  target_compile_options(swimming_js_quickjs PRIVATE /W4 /utf-8)
else()
  target_compile_options(swimming_js_quickjs PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
  add_executable(swimming_js_quickjs_tests tests/test_quickjs.cpp)
  target_link_libraries(swimming_js_quickjs_tests PRIVATE swimming-js-quickjs::swimming-js-quickjs)
  add_test(NAME swimming_js_quickjs_tests COMMAND swimming_js_quickjs_tests)
endif()

install(TARGETS swimming_js_quickjs EXPORT swimming-js-quickjsTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT swimming-js-quickjsTargets
  FILE swimming-js-quickjsTargets.cmake
  NAMESPACE swimming-js-quickjs::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/swimming-js-quickjs
)
configure_package_config_file(
  cmake/swimming-js-quickjsConfig.cmake.in
  "${CMAKE_CURRENT_BINARY_DIR}/swimming-js-quickjsConfig.cmake"
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/swimming-js-quickjs
)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/swimming-js-quickjsConfigVersion.cmake"
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/swimming-js-quickjsConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/swimming-js-quickjsConfigVersion.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/swimming-js-quickjs
)
