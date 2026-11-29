include("${PROJECT_SOURCE_DIR}/cmake/SpikeLibrary.cmake")

target_link_libraries(spike_assetimp
    PRIVATE
        jsoncpp_static
)

set(_dep_pdb_search_dirs "")
foreach(_dep_dir IN ITEMS "${jsoncpp_BINARY_DIR}")
  if(_dep_dir)
    list(APPEND _dep_pdb_search_dirs "${_dep_dir}")
  endif()
endforeach()

add_custom_command(TARGET spike_assetimp POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:jsoncpp_static> "${STAGED_BIN_DIR}/"
  COMMAND ${CMAKE_COMMAND}
          "-DIS_DEBUG=$<CONFIG:Debug>"
          "-DDEP_DIRS=${_dep_pdb_search_dirs}"
          "-DDEST_DIR=${STAGED_BIN_DIR}"
          -P "${CMAKE_SOURCE_DIR}/cmake/CopyDebugPdbs.cmake"
  VERBATIM
)

if (_ASSETIMP_FBX)
	target_link_libraries(spike_assetimp
    PRIVATE
		fbx::sdk
	)
	
	add_compile_definitions(_USING_FBX)
endif()