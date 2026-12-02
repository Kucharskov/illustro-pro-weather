cmake_minimum_required(VERSION 3.19)
project(pogoda LANGUAGES CXX)

set(MAKESIS "" CACHE FILEPATH "Path to the x86-64 GnuPoc makesis")
set(RCOMP "" CACHE FILEPATH "Path to GnuPoc rcomp with Symbian 6 resource support")
if(NOT EXISTS "${MAKESIS}" OR NOT EXISTS "${RCOMP}")
  message(FATAL_ERROR "Run ./build.sh to prepare the Symbian 6 packaging tools")
endif()

set(app_uid 0x0f7d9a64)
set(app_sources src/main.cpp src/view.cpp src/fetch.cpp src/weather.cpp)
add_executable(pogoda ${app_sources})
target_compile_definitions(pogoda PRIVATE WEATHER_UID=${app_uid})
ngage_gcc2_sources(${app_sources})
ngage_app(pogoda UID3 ${app_uid})
target_link_libraries(pogoda PRIVATE euser apparc cone eikcore gdi ws32 fbscli efsrv esock insock charconv)

add_custom_command(
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pogoda.rsc"
  COMMAND "${CMAKE_COMMAND}" -E env "LD_LIBRARY_PATH=${NGAGESDK_ROOT}/llvm/lib"
          "${NGAGESDK_ROOT}/llvm/bin/clang" -E -P -x c -nostdinc -undef -D_UNICODE -DLANGUAGE_SC
          -ivfsoverlay "${NGAGESDK_ROOT}/sdk-overlay/vfs.yaml" -Wno-nonportable-include-path
          -I "${S60_SDK_ROOT}/Series60/Epoc32/Include"
          "${CMAKE_CURRENT_SOURCE_DIR}/pogoda.rss" -o pogoda.rpp
  COMMAND "${RCOMP}" -6 "-{0,0}" -opogoda.rsc -spogoda.rpp
  DEPENDS pogoda.rss "${RCOMP}"
  BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/pogoda.rpp"
  VERBATIM)

find_program(PYTHON3 python3 REQUIRED)
add_custom_command(
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pogoda.aif"
  COMMAND "${PYTHON3}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/make-icon.py" icons
  COMMAND "${NGAGE_PNG2MBM}" -o pogoda.mbm icons/icon42x29.png icons/icon44x44.png
  COMMAND "${SDK_ROOT}/tools/genaif" -u "${app_uid}"
          "${CMAKE_CURRENT_SOURCE_DIR}/pogoda.aifspec" pogoda.aif
  DEPENDS tools/make-icon.py pogoda.aifspec
  BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/pogoda.mbm"
             "${CMAKE_CURRENT_BINARY_DIR}/icons/icon42x29.png"
             "${CMAKE_CURRENT_BINARY_DIR}/icons/icon44x44.png"
  VERBATIM)

set(weather_icons)
foreach(set day night)
  foreach(index 00 01 02 03 04 05 06 07 08 09 10)
    list(APPEND weather_icons "${CMAKE_CURRENT_BINARY_DIR}/weather-icons/${set}-${index}.png")
  endforeach()
endforeach()
add_custom_command(
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/weather.mbm"
  COMMAND "${PYTHON3}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/make-weather-icons.py" weather-icons
  COMMAND "${NGAGE_PNG2MBM}" --no-mask -o weather.mbm ${weather_icons}
  DEPENDS tools/make-weather-icons.py
  BYPRODUCTS ${weather_icons}
  VERBATIM)

configure_file(pogoda.pkg pogoda.pkg COPYONLY)
configure_file(pogoda.ini pogoda.ini COPYONLY)
add_custom_command(
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pogoda.sis"
  COMMAND "${MAKESIS}" pogoda.pkg pogoda.sis
  DEPENDS pogoda
          "${MAKESIS}"
          "${CMAKE_CURRENT_BINARY_DIR}/pogoda.aif"
          "${CMAKE_CURRENT_BINARY_DIR}/pogoda.rsc"
          "${CMAKE_CURRENT_BINARY_DIR}/pogoda.ini"
          "${CMAKE_CURRENT_BINARY_DIR}/weather.mbm"
          "${CMAKE_CURRENT_BINARY_DIR}/pogoda.pkg"
  VERBATIM)
add_custom_target(package_sis ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/pogoda.sis")
