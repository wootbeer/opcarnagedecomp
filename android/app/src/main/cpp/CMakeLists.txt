cmake_minimum_required(VERSION 3.10)
project(opcarnage CXX)

# The game and the emulated PC are shared with the PC build (src/ at the top
# of the repo); only the shell and the plat.h layer are Android's own.
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../../..)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GAME_SOURCES
	${ROOT}/src/game/XTERM1.CPP
	${ROOT}/src/game/COLLIDE.CPP
	${ROOT}/src/game/MONSTER.CPP
	${ROOT}/src/game/OPTIONS.CPP
	${ROOT}/src/game/SOUND.CPP)
set_source_files_properties(${GAME_SOURCES} PROPERTIES LANGUAGE CXX)

set(SYS_SOURCES
	${ROOT}/src/sys/compat.cpp
	${ROOT}/src/sys/glib1.cpp
	${ROOT}/src/sys/keyboard.cpp
	${ROOT}/src/sys/fileops.cpp
	${ROOT}/src/sys/fastclok.cpp
	${ROOT}/src/sys/myxms.cpp
	${ROOT}/src/sys/dws.cpp
	${ROOT}/src/sys/screen.cpp
	${ROOT}/src/sys/input.cpp
	${ROOT}/src/sys/settings.cpp
	${ROOT}/src/sys/draw2d.cpp
	${ROOT}/src/sys/render.cpp
	${ROOT}/src/sys/hud.cpp
	${ROOT}/src/sys/menu.cpp
	${ROOT}/src/sys/effects.cpp)

add_library(opcarnage SHARED ${GAME_SOURCES} ${SYS_SOURCES}
	android_main.cpp
	plat_android.cpp
	touch.cpp)
target_include_directories(opcarnage PRIVATE ${ROOT}/src/sys ${ROOT}/src/game ${CMAKE_CURRENT_SOURCE_DIR})

# signed chars and wrapping ints, as on the original compiler (char is
# unsigned by default on ARM)
target_compile_options(opcarnage PRIVATE -fsigned-char -fwrapv -fno-strict-aliasing
	-Wall -Wno-write-strings -Wno-char-subscripts -Wno-parentheses -Wno-unused
	-Wno-misleading-indentation -Wno-sign-compare -Wno-dangling-else -Wno-c++11-narrowing)

target_link_libraries(opcarnage android log EGL GLESv2 OpenSLES)
