include("${PROJECT_SOURCE_DIR}/cmake/SpikeLibrary.cmake")

target_link_libraries(spike_sim
    PRIVATE
		glfw
        yaml-cpp
)

set(_dep_pdb_search_dirs "")
foreach(_dep_dir IN ITEMS "${glfw_BINARY_DIR}" "${yaml-cpp_BINARY_DIR}")
  if(_dep_dir)
    list(APPEND _dep_pdb_search_dirs "${_dep_dir}")
  endif()
endforeach()

add_custom_command(TARGET spike_sim POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:yaml-cpp> "${STAGED_BIN_DIR}/"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:glfw> "${STAGED_BIN_DIR}/"
  COMMAND ${CMAKE_COMMAND}
          "-DIS_DEBUG=$<CONFIG:Debug>"
          "-DDEP_DIRS=${_dep_pdb_search_dirs}"
          "-DDEST_DIR=${STAGED_BIN_DIR}"
          -P "${CMAKE_SOURCE_DIR}/cmake/CopyDebugPdbs.cmake"
  VERBATIM
)