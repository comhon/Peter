# The editor (src/ed) for systems without Windows (Linux, later Android) on top of the shim of the Windows API (src/winshim).
#   cmake -DPET_EDITOR=ON -DCMAKE_CXX_COMPILER=clang++ ..
# The sources are written for the old Visual C++: clang with -fdelayed-template-parsing reads them, gcc does not.
option(PET_EDITOR "build the editor petedit (needs clang)" OFF)
if(PET_EDITOR)
	if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		message(FATAL_ERROR "the editor needs clang (-DCMAKE_CXX_COMPILER=clang++)")
	endif()
	file(GLOB PETED_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/ed/*.cpp)
	file(GLOB PETED_SHIM ${CMAKE_CURRENT_SOURCE_DIR}/src/winshim/*.cpp)
	# the code pages and the comparison of texts are the ones of the runtime (src/rt/PlatText.cpp)
	add_executable(petedit ${PETED_SOURCES} ${PETED_SHIM} src/rt/PlatText.cpp)
	target_include_directories(petedit PRIVATE src/winshim/include src/ed)
	target_compile_options(petedit PRIVATE -fdelayed-template-parsing -fms-extensions -fsigned-char -w)
	# the constructors of the global objects of the editor are run by the editor itself (see petinit.ld)
	target_link_options(petedit PRIVATE -Wl,-T,${CMAKE_CURRENT_SOURCE_DIR}/src/winshim/petinit.ld)
	set_target_properties(petedit PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)
endif()
