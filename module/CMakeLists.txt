CMAKE_MINIMUM_REQUIRED(VERSION 3.14)

include(FetchContent)

message("building ${CMAKE_CURRENT_SOURCE_DIR}...")

#   In fact, this lists shows like REVERSED stack diagram.
#   it depicts the exactly dependencies for which program should be come first.
#   The faster, The lower on Stack diagram.
add_subdirectory(clog)
add_subdirectory(meta)
add_subdirectory(memlite)
add_subdirectory(stela)

# the package carries indep too, so that stela can be used on its own.
IF(NOT EMSCRIPTEN)
    FetchContent_GetProperties(indep_dep SOURCE_DIR indepSourceDir)
    by_package(
        TARGETS indep clog meta memlite stela
        HEADER_DIRS ${BY_MODULE_DIR} ${indepSourceDir}/module)
ENDIF(NOT EMSCRIPTEN)

if(PROJECT_IS_TOP_LEVEL)
    IF(NOT CMAKE_SYSTEM_NAME STREQUAL Windows)
        IF(NOT EMSCRIPTEN)
            add_subdirectory(test)
        ENDIF(NOT EMSCRIPTEN)
    ENDIF(NOT CMAKE_SYSTEM_NAME STREQUAL Windows)
ENDIF()
