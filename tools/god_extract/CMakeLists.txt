project("god_extract")

add_executable(god_extract
    "god_extract.cpp"
    "${CMAKE_SOURCE_DIR}/MarathonRecomp/install/xcontent_file_system.cpp"
    "${MARATHON_RECOMP_TOOLS_ROOT}/XenonRecomp/XenonUtils/memory_mapped_file.cpp"
)

target_include_directories(god_extract PRIVATE
    "${CMAKE_SOURCE_DIR}/MarathonRecomp/install"
    "${MARATHON_RECOMP_TOOLS_ROOT}/XenonRecomp/XenonUtils"
)
