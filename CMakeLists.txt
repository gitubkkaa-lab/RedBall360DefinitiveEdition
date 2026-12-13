cmake_minimum_required(VERSION 3.20)
project(RedBall360 C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

file(GLOB BOX2D_SOURCES third_party/box2d/*/*.cpp third_party/box2d/*/*/*.cpp)
# Box2D 2.1.2 (Red Ball 3's physics: Box2DFlash 2.1a), in namespace b21 beside the 2.0 above; included as <Box2D/...>
file(GLOB_RECURSE BOX2D21_SOURCES third_party/box2d21/Box2D/*.cpp)
# Box2D 2.4.1 (Red Ball 4's: Unity's 2D physics), in namespace b24; included as "box2d/..."
file(GLOB_RECURSE BOX2D24_SOURCES third_party/box2d24/src/*.cpp)
file(GLOB GAME_SOURCES src/engine/*.cpp src/rb1/*.cpp src/rb2/*.cpp src/rb3/*.cpp src/rb4/*.cpp src/rb4f/*.cpp src/launcher/*.cpp)

add_library(box2d STATIC ${BOX2D_SOURCES})
target_include_directories(box2d PUBLIC third_party/box2d)
target_compile_definitions(box2d PUBLIC NDEBUG)

add_library(box2d21 STATIC ${BOX2D21_SOURCES})
target_include_directories(box2d21 PUBLIC third_party/box2d21)
target_compile_definitions(box2d21 PUBLIC NDEBUG)

add_library(box2d24 STATIC ${BOX2D24_SOURCES})
target_include_directories(box2d24 PUBLIC third_party/box2d24/include PRIVATE third_party/box2d24/src)
target_compile_definitions(box2d24 PUBLIC NDEBUG)

add_library(game STATIC ${GAME_SOURCES})
target_include_directories(game PUBLIC third_party third_party/box2d)
target_link_libraries(game PUBLIC box2d box2d21 box2d24)

if(XSDK)
	# Xbox 360: cmake -DCMAKE_TOOLCHAIN_FILE=<xsdk>/cmake/xsdk.cmake
	add_executable(redball360 platform/xbox/main_xbox.cpp)
	target_link_libraries(redball360 PRIVATE game)
	xsdk_add_shaders(redball360 platform/xbox/sprite.vert platform/xbox/sprite.frag)
	target_include_directories(redball360 PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
	xsdk_add_xex(redball360 TITLE_ID 0x52423630 NAME "Red Ball 360 Definitive Edition" VERSION 1.0.0.0)
else()
	find_package(SDL3 REQUIRED)
	add_executable(redball360 platform/pc/main_sdl.cpp)
	target_link_libraries(redball360 PRIVATE game SDL3::SDL3)
endif()
