cmake_minimum_required(VERSION 3.16)
project(PeterPort CXX C)

# The portable port of Peter 2.50 (see docs/PORTING.md).  Sources are in src/rt (the runtime) and, later, src/editor.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# Sources that compile (the list grows as the files are ported; tools/survey.sh shows the state of all of them).
set(PET_CORE_SOURCES
	src/rt/Memory.cpp
	src/rt/File.cpp
	src/rt/PlatFile.cpp
	src/rt/BufInt.cpp
	src/rt/BufReal.cpp
	src/rt/BufList.cpp
	src/rt/BufMap.cpp
	src/rt/BufMus.cpp
	src/rt/BufSprt.cpp
)

add_library(petcore STATIC ${PET_CORE_SOURCES})
target_include_directories(petcore PUBLIC src/rt)
target_compile_options(petcore PRIVATE -fpermissive -w)
