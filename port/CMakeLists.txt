cmake_minimum_required(VERSION 3.16)
project(PeterPort CXX C)

# The portable port of Peter 2.50 (see docs/PORTING.md).  Sources are in src/rt (the runtime) and, later, src/editor.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# Sources that compile (the list grows as the files are ported; tools/survey.sh shows the state of all of them).
set(PET_CORE_SOURCES
	src/rt/Memory.cpp src/rt/File.cpp src/rt/PlatFile.cpp src/rt/PlatText.cpp
	src/rt/Bitmap.cpp src/rt/Compress.cpp src/rt/JPEG.cpp src/rt/Load.cpp
	src/rt/BufInt.cpp src/rt/BufReal.cpp src/rt/BufList.cpp src/rt/BufMap.cpp src/rt/BufMus.cpp src/rt/BufSprt.cpp
	src/rt/BufText.cpp src/rt/BufIcon.cpp src/rt/BufPic.cpp src/rt/BufSnd.cpp src/rt/Bufwin.cpp
	src/rt/Comp.cpp src/rt/CompCom.cpp src/rt/CompIco.cpp src/rt/CompLog.cpp src/rt/CompMap.cpp src/rt/CompMus.cpp
	src/rt/CompPic.cpp src/rt/CompSnd.cpp src/rt/CompSpr.cpp src/rt/CompTxt.cpp
	src/rt/CompNum.cpp src/rt/BufXFile.cpp src/rt/Widget.cpp
	src/rt/Exec.cpp src/rt/ExecIco.cpp src/rt/ExecMap.cpp src/rt/ExecPic.cpp src/rt/ExecSpr.cpp src/rt/ExecMus.cpp src/rt/ExecTxt.cpp src/rt/ExecLog.cpp src/rt/ExecSnd.cpp src/rt/ExecNum.cpp src/rt/ExecCom.cpp
	src/rt/Main.cpp src/rt/MainFrm.cpp src/rt/BufD3D.cpp src/rt/D3NO.cpp src/rt/PlatRes.cpp src/rt/ExecNoNet.cpp src/rt/PlatFont.cpp src/rt/VMem.cpp src/rt/PlatAudioDecode.cpp
	src/rt/SoftGL.cpp src/rt/GLFixed.cpp src/rt/FxGLES.cpp src/rt/D3GL0.cpp src/rt/D3GL1.cpp src/rt/D3GL2.cpp src/rt/D3DXPort.cpp
)

# The platform backend: headless (no window, virtual time, scripted input; for tests) or sdl2 (window, keyboard, mouse, sound, hardware 3D
# for Linux and Windows; the native Android backend comes separately).
#   cmake -DPET_BACKEND=sdl2 [-DSDL2_INCLUDE_DIR=.../include/SDL2 -DSDL2_LIBRARY=.../libSDL2.so]
set(PET_BACKEND "headless" CACHE STRING "platform backend: headless | sdl2 | android")
set(PET_EXTRA_LIBS "")
if(PET_BACKEND STREQUAL "headless")
	list(APPEND PET_CORE_SOURCES src/rt/PlatHeadless.cpp src/rt/PlatGLEgl.cpp src/rt/PlatAudio.cpp)
elseif(PET_BACKEND STREQUAL "android")
	list(APPEND PET_CORE_SOURCES src/rt/PlatAndroid.cpp src/rt/PlatAudioAndroid.cpp src/rt/PlatGLEgl.cpp)
elseif(PET_BACKEND STREQUAL "android-host")
	# the Android backend on a PC for tests: the JNI and the native window are faked (tools/androidhost), the sound is the one of the headless backend
	list(APPEND PET_CORE_SOURCES src/rt/PlatAndroid.cpp src/rt/PlatAudio.cpp src/rt/PlatGLEgl.cpp)
elseif(PET_BACKEND STREQUAL "sdl2")
	list(APPEND PET_CORE_SOURCES src/rt/PlatSDL.cpp src/rt/PlatAudioSDL.cpp src/rt/PlatGLSDL.cpp)
	if(SDL2_INCLUDE_DIR AND SDL2_LIBRARY)
		set(PET_SDL_INCLUDE ${SDL2_INCLUDE_DIR})
		set(PET_EXTRA_LIBS ${SDL2_LIBRARY})
	else()
		find_package(SDL2 CONFIG REQUIRED)
		if(TARGET SDL2::SDL2)
			set(PET_EXTRA_LIBS SDL2::SDL2)
		else()
			set(PET_SDL_INCLUDE ${SDL2_INCLUDE_DIRS})
			set(PET_EXTRA_LIBS ${SDL2_LIBRARIES})
		endif()
	endif()
else()
	message(FATAL_ERROR "PET_BACKEND must be headless, sdl2, android or android-host")
endif()

add_library(petcore STATIC ${PET_CORE_SOURCES})
# the fonts are embedded into PlatFont.cpp (.incbin)
set_source_files_properties(src/rt/PlatFont.cpp PROPERTIES COMPILE_DEFINITIONS PET_FONT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fonts")
target_include_directories(petcore PUBLIC src/rt)
target_compile_options(petcore PRIVATE -fpermissive -w -fsigned-char)	# the original assumes the char of Windows (signed); ARM has unsigned
if(MINGW)
	target_compile_options(petcore PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/src/rt/PetMingw.h)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	# clang makes the casts of pointers to DWORD (used for comparing) an error; g++ -fpermissive does not
	target_compile_options(petcore PRIVATE -Wno-error=pointer-to-int-cast -Wno-pointer-to-int-cast -Wno-error=int-to-pointer-cast -Wno-int-to-pointer-cast -Wno-error)
endif()
if(PET_BACKEND STREQUAL "android" OR PET_BACKEND STREQUAL "android-host")
	target_compile_definitions(petcore PRIVATE PET_BACKEND_MESSAGES=1 PET_BACKEND_ANDROID=1)
endif()
if(PET_BACKEND STREQUAL "android-host")
	# PET_ANDROID_HEADERS: a folder with jni.h and android/*.h of the NDK, and hostcompat.h (see tools/androidhost/README.md)
	target_include_directories(petcore PRIVATE ${PET_ANDROID_HEADERS})
	target_compile_options(petcore PRIVATE -include ${PET_ANDROID_HEADERS}/hostcompat.h)
endif()
if(PET_BACKEND STREQUAL "sdl2")
	target_compile_definitions(petcore PRIVATE PET_BACKEND_MESSAGES=1)
	if(PET_SDL_INCLUDE)
		target_include_directories(petcore PRIVATE ${PET_SDL_INCLUDE})
	endif()
	target_link_libraries(petcore PUBLIC ${PET_EXTRA_LIBS})
endif()

# The runner of the tests (headless), the player (sdl2) or the library of the Android app (android: libpeter.so, loaded by Java)
if(PET_BACKEND STREQUAL "android")
	add_library(peter SHARED src/peterrt/android_stub.cpp)
	target_link_libraries(peter -Wl,--whole-archive petcore -Wl,--no-whole-archive log android OpenSLES ${CMAKE_DL_LIBS} -Wl,--no-undefined)
	target_compile_options(peter PRIVATE -O2)
elseif(PET_BACKEND STREQUAL "android-host")
	add_executable(androidhost tools/androidhost/harness.cpp)
	target_include_directories(androidhost PRIVATE ${PET_ANDROID_HEADERS})
	target_compile_options(androidhost PRIVATE -include ${PET_ANDROID_HEADERS}/hostcompat.h)
	target_link_libraries(androidhost -Wl,--whole-archive petcore -Wl,--no-whole-archive pthread ${CMAKE_DL_LIBS})
elseif(PET_BACKEND STREQUAL "sdl2")
	add_executable(peter src/peterrt/main.cpp)
	target_link_libraries(peter petcore ${CMAKE_DL_LIBS})
	if(MINGW)
		# one exe that needs only SDL2.dll next to it, and no console window (the games are windows programs)
		target_link_options(peter PRIVATE -static -mwindows)
	endif()
else()
	add_executable(peterrt src/peterrt/main.cpp)
	target_link_libraries(peterrt petcore ${CMAKE_DL_LIBS})
endif()

include(export.cmake)
include(editor.cmake)
