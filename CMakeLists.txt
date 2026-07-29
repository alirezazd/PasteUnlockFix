cmake_minimum_required(VERSION 3.10)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
  else()
    message(FATAL_ERROR "VITASDK is not set - run ./build.sh, which points it at toolchain/vitasdk")
  endif()
endif()

project(PasteUnlockFix C)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wl,-q -Wall -O3 -std=c99 -nostdlib")

add_executable(${PROJECT_NAME} main.c)

target_link_libraries(${PROJECT_NAME}
  taihen_stub
  SceLibKernel_stub
)

set_target_properties(${PROJECT_NAME} PROPERTIES LINK_FLAGS "-nostdlib")

vita_create_self(${PROJECT_NAME}.suprx ${PROJECT_NAME}
  CONFIG ${CMAKE_SOURCE_DIR}/exports.yml
  UNSAFE
)
