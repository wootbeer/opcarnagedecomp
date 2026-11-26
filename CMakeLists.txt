cmake_minimum_required(VERSION 3.16)
project(Carnage CXX)

# Operation Carnage -- PC build of the decompiled game.
#
#   cmake -S . -B build
#   cmake --build build --config Release
#
# SDL2 is used from the system if CMake can find it (vcpkg, or -DSDL2_DIR=...).
# Otherwise it's downloaded and built statically, so a plain Windows + Visual
# Studio setup needs nothing extra.
# The game files are NOT part of the build: players use their own copy of
# Operation Carnage (put it next to the exe, in an OpCarna folder next to it,
# or pass the folder as the first argument).

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(CARNAGE_FETCH_SDL2 "Download and build SDL2 if it isn't found" ON)

find_package(SDL2 CONFIG QUIET)
if(NOT SDL2_FOUND AND CARNAGE_FETCH_SDL2)
	message(STATUS "SDL2 not found, fetching release-2.32.10")
	include(FetchContent)
	set(SDL_SHARED OFF CACHE BOOL "" FORCE)
	set(SDL_STATIC ON CACHE BOOL "" FORCE)
	set(SDL_TEST OFF CACHE BOOL "" FORCE)
	FetchContent_Declare(SDL2
		GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
		GIT_TAG release-2.32.10
		GIT_SHALLOW TRUE)
	FetchContent_MakeAvailable(SDL2)
endif()

# The game modules: the decompiled source, converted by tools/mkport.py
set(GAME_SOURCES
	src/game/XTERM1.CPP
	src/game/COLLIDE.CPP
	src/game/MONSTER.CPP
	src/game/OPTIONS.CPP
	src/game/SOUND.CPP)
set_source_files_properties(${GAME_SOURCES} PROPERTIES LANGUAGE CXX)

# The platform modules (graphics, keyboard, files, timer, XMS, sound card)
set(SYS_SOURCES
	src/sys/compat.cpp
	src/sys/glib1.cpp
	src/sys/keyboard.cpp
	src/sys/fileops.cpp
	src/sys/fastclok.cpp
	src/sys/myxms.cpp
	src/sys/dws.cpp
	src/sys/screen.cpp
	src/sys/input.cpp
	src/sys/settings.cpp
	src/sys/gl_api.cpp
	src/sys/draw2d.cpp
	src/sys/render.cpp
	src/sys/hud.cpp
	src/sys/menu.cpp
	src/sys/effects.cpp
	src/sys/plat_sdl.cpp
	src/sys/main.cpp)

add_executable(carnage WIN32 ${GAME_SOURCES} ${SYS_SOURCES})
target_include_directories(carnage PRIVATE src/sys src/game)

if(MSVC)
	target_compile_options(carnage PRIVATE /W3 /wd4244 /wd4245 /wd4305 /wd4309 /wd4838 /wd4996 /wd4267)
	target_compile_definitions(carnage PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
	# signed chars and wrapping ints, as on the original compiler
	target_compile_options(carnage PRIVATE -fsigned-char -fwrapv -fno-strict-aliasing
		-Wall -Wno-write-strings -Wno-char-subscripts -Wno-parentheses -Wno-unused
		-Wno-misleading-indentation -Wno-sign-compare -Wno-dangling-else -Wno-narrowing)
endif()

if(MINGW)
	# no MinGW runtime DLLs needed next to the exe
	target_link_options(carnage PRIVATE -static-libgcc -static-libstdc++ -static)
elseif(UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
	# only needs the system C library, so it runs on other distros and the Steam Deck
	target_link_options(carnage PRIVATE -static-libgcc -static-libstdc++)
endif()

if(TARGET SDL2::SDL2main)
	target_link_libraries(carnage PRIVATE SDL2::SDL2main)
endif()
if(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
	target_link_libraries(carnage PRIVATE SDL2::SDL2-static)
else()
	target_link_libraries(carnage PRIVATE SDL2::SDL2)
	if(WIN32)
		add_custom_command(TARGET carnage POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different
				$<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:carnage>)
	endif()
endif()
