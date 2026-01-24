
FUNCTION(set_platform_output)

	IF (APPLE)
		set(C74_LIBRARY_OUTPUT_DIRECTORY 
		"${CMAKE_CURRENT_LIST_DIR}/build/_Package_/simple-resample~/externals/OSX"
		PARENT_SCOPE)
	ELSE()
		set(C74_LIBRARY_OUTPUT_DIRECTORY
		"${CMAKE_CURRENT_LIST_DIR}/build/_Package_/simple-resample~/externals/WIN"
		PARENT_SCOPE)
	ENDIF()

ENDFUNCTION()


# Must be called after including max-pretarget.cmake from the base SDK

FUNCTION(set_platform_overrides)

	IF (APPLE)
		set(CMAKE_OSX_ARCHITECTURES x86_64 arm64 PARENT_SCOPE)
	ENDIF()
	
	IF (WIN32)
		IF (CMAKE_GENERATOR MATCHES "Visual Studio")
			set(CMAKE_C_FLAGS_DEBUG            "/D_DEBUG /MDd /Zi /Ob0 /Od /Gy /GF /RTC1"   PARENT_SCOPE)
			set(CMAKE_C_FLAGS_MINSIZEREL       "/MD /O1 /Ob1 /Gy /GF /D NDEBUG"             PARENT_SCOPE)
			set(CMAKE_C_FLAGS_RELEASE          "/MD /Ox /Gy /GF /D NDEBUG"                  PARENT_SCOPE)
			set(CMAKE_C_FLAGS_RELWITHDEBINFO   "/MD /Zi /Ox /Gy /GF /D NDEBUG" 	        		PARENT_SCOPE)

			set(CMAKE_CXX_FLAGS_DEBUG          "/D_DEBUG /MDd /Zi /Ob0 /Od /Gy /GF /RTC1"   PARENT_SCOPE)
			set(CMAKE_CXX_FLAGS_MINSIZEREL     "/MD /O1 /Ob1 /Gy /GF /D NDEBUG"             PARENT_SCOPE)
			set(CMAKE_CXX_FLAGS_RELEASE        "/MD /Ox /Gy /GF /D NDEBUG"                  PARENT_SCOPE)
			set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "/MD /Zi /Ox /Gy /GF /D NDEBUG"              PARENT_SCOPE)

			add_compile_options(
				$<$<CONFIG:>:/MD>
				$<$<CONFIG:Debug>:/MDd>
				$<$<CONFIG:Release>:/MD>
				$<$<CONFIG:MinSizeRel>:/MD>
				$<$<CONFIG:RelWithDebInfo>:/MD>
			)	
		ENDIF()	
	ENDIF()
	
ENDFUNCTION()