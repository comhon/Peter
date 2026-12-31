# The making of separate programs (EXE, ELF, APK) from a program of Peter: the library petexport and the tool petmake.
option(PET_EXPORT "build the library of exports and the tool petmake" ON)
if(PET_EXPORT)
	add_library(petexport STATIC
		src/export/PetCrypto.cpp src/export/PetZip.cpp src/export/PetApk.cpp src/export/PetInflate.cpp src/export/PetAxml.cpp src/export/PetExport.cpp src/export/PetExportC.cpp)
	target_include_directories(petexport PUBLIC src/export)
	set_target_properties(petexport PROPERTIES CXX_STANDARD 17)
	if(NOT CMAKE_SYSTEM_NAME STREQUAL "Android")
		add_executable(petmake src/export/petmake.cpp)
		target_link_libraries(petmake petexport)
	endif()
endif()
