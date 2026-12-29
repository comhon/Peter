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
	src/rt/CompNum.cpp src/rt/BufXFile.cpp src/rt/PlatAudio.cpp src/rt/Widget.cpp
	src/rt/Exec.cpp src/rt/ExecIco.cpp src/rt/ExecMap.cpp src/rt/ExecPic.cpp src/rt/ExecSpr.cpp src/rt/ExecMus.cpp src/rt/ExecTxt.cpp src/rt/ExecLog.cpp src/rt/ExecSnd.cpp src/rt/ExecNum.cpp src/rt/ExecCom.cpp
	src/rt/Main.cpp src/rt/MainFrm.cpp src/rt/BufD3D.cpp src/rt/D3NO.cpp src/rt/PlatRes.cpp src/rt/ExecNoNet.cpp src/rt/PlatFont.cpp src/rt/VMem.cpp src/rt/PlatAudioDecode.cpp
	src/rt/SoftGL.cpp src/rt/GLFixed.cpp src/rt/FxGLES.cpp src/rt/D3GL0.cpp src/rt/D3GL1.cpp src/rt/D3GL2.cpp src/rt/D3DXPort.cpp
)

# The platform backend: headless (no window, virtual time, scripted input) is the first one; SDL2 comes for Linux, Windows and Android.
set(PET_BACKEND "headless" CACHE STRING "platform backend: headless")
if(PET_BACKEND STREQUAL "headless")
	list(APPEND PET_CORE_SOURCES src/rt/PlatHeadless.cpp src/rt/PlatGLEgl.cpp)
endif()

add_library(petcore STATIC ${PET_CORE_SOURCES})
# the fonts are embedded into PlatFont.cpp (.incbin)
set_source_files_properties(src/rt/PlatFont.cpp PROPERTIES COMPILE_DEFINITIONS PET_FONT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fonts")
target_include_directories(petcore PUBLIC src/rt)
target_compile_options(petcore PRIVATE -fpermissive -w)

# The headless runner of the tests
add_executable(peterrt src/peterrt/main.cpp)
target_link_libraries(peterrt petcore ${CMAKE_DL_LIBS})
