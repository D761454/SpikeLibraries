include("${PROJECT_SOURCE_DIR}/cmake/SpikeLibrary.cmake")

target_include_directories(spike_iocomp
	PRIVATE
		${zstd_SOURCE_DIR}/lib
)

target_link_libraries(spike_iocomp
    PRIVATE
        zlibstatic
		libzstd_static
)

add_dependencies(spike_iocomp zlibstatic libzstd_static)

set(_dep_pdb_search_dirs "")
foreach(_dep_dir IN ITEMS "${zlib_BINARY_DIR}" "${zstd_BINARY_DIR}")
  if(_dep_dir)
    list(APPEND _dep_pdb_search_dirs "${_dep_dir}")
  endif()
endforeach()

add_custom_command(TARGET spike_iocomp POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:zlibstatic> "${STAGED_BIN_DIR}/"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:libzstd_static> "${STAGED_BIN_DIR}/"
  COMMAND ${CMAKE_COMMAND}
          "-DIS_DEBUG=$<CONFIG:Debug>"
          "-DDEP_DIRS=${_dep_pdb_search_dirs}"
          "-DDEST_DIR=${STAGED_BIN_DIR}"
          -P "${CMAKE_SOURCE_DIR}/cmake/CopyDebugPdbs.cmake"
  VERBATIM
)