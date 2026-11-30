cmake_minimum_required(VERSION 3.20)
project(SnookerResourceValidation LANGUAGES NONE)
find_program(NODE_EXECUTABLE NAMES node REQUIRED)
get_filename_component(SNOOKER_SOURCE "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
enable_testing()
add_test(NAME ue_resource_layout COMMAND "${NODE_EXECUTABLE}"
    "${SNOOKER_SOURCE}/tools/ue/verify_resource_layout.cjs" "${SNOOKER_SOURCE}")
add_test(NAME ue_lfs_packages COMMAND "${NODE_EXECUTABLE}"
    "${SNOOKER_SOURCE}/tools/ue/verify_lfs_packages.cjs" "${SNOOKER_SOURCE}")
