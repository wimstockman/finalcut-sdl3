# Builds libmain.so for the APK: the app, FINAL CUT, SDL3 and SDL3_ttf in one
# library. Used by build.sh; the settings of the app are in app.cmake.
cmake_minimum_required(VERSION 3.16)
project(finalcut_app C CXX)

set(APP_FONT_SIZE 14)
set(APP_ORIENTATION "")
set(APP_CXX_STANDARD 14)
set(APP_AUDIO OFF)
include(${CMAKE_CURRENT_SOURCE_DIR}/app.cmake)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_ANDROID_JAR OFF CACHE BOOL "" FORCE)
set(SDL_AUDIO ${APP_AUDIO} CACHE BOOL "" FORCE)
set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
add_subdirectory(${DEPS}/SDL SDL EXCLUDE_FROM_ALL)

set(BUILD_SHARED_LIBS OFF)
set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
set(SDLTTF_HARFBUZZ OFF CACHE BOOL "" FORCE)
set(SDLTTF_PLUTOSVG OFF CACHE BOOL "" FORCE)
set(SDLTTF_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLTTF_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(${DEPS}/SDL_ttf SDL_ttf EXCLUDE_FROM_ALL)

# FINAL CUT, with the same source list as its own Makefile
file(STRINGS ${FINALCUT}/configure.ac FC_INIT REGEX "^AC_INIT")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" FC_VERSION "${FC_INIT}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/fconfig.h
  "#pragma once\n#define F_HAVE_SDL3 1\n#define F_VERSION \"${FC_VERSION}\"\n")
configure_file(${CMAKE_CURRENT_BINARY_DIR}/fconfig.h
  ${CMAKE_CURRENT_BINARY_DIR}/include/final/fconfig.h COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${FINALCUT}/final/Makefile.am)
file(READ ${FINALCUT}/final/Makefile.am FC_MAKEFILE)
string(REGEX MATCHALL "\n[ \t]+[a-z][A-Za-z0-9_/]*\\.cpp" FC_LINES "${FC_MAKEFILE}")
set(FC_SOURCES)
foreach(line IN LISTS FC_LINES)
  string(STRIP "${line}" name)
  list(APPEND FC_SOURCES ${FINALCUT}/final/${name})
endforeach()
list(REMOVE_DUPLICATES FC_SOURCES)

add_library(final STATIC ${FC_SOURCES})
target_compile_features(final PUBLIC cxx_std_14)
target_compile_definitions(final PRIVATE COMPILE_FINAL_CUT FINALCUT_THEME_DIR="/nonexistent")
target_include_directories(final BEFORE PUBLIC ${FINALCUT}/android/include
  ${CMAKE_CURRENT_BINARY_DIR}/include ${FINALCUT} PRIVATE ${FINALCUT}/final)
target_link_libraries(final PUBLIC SDL3_ttf::SDL3_ttf SDL3::SDL3)

# The app
get_filename_component(APP_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
foreach(list APP_SOURCES APP_INCLUDES)
  set(paths)
  foreach(path IN LISTS ${list})
    get_filename_component(path "${path}" ABSOLUTE BASE_DIR ${APP_ROOT})
    list(APPEND paths "${path}")
  endforeach()
  set(${list} ${paths})
endforeach()
add_library(main SHARED android_main.cpp ${APP_SOURCES})
target_compile_features(main PRIVATE cxx_std_${APP_CXX_STANDARD})
target_include_directories(main PRIVATE ${APP_INCLUDES})
target_compile_definitions(main PRIVATE ${APP_DEFINES})
set_property(SOURCE android_main.cpp PROPERTY COMPILE_DEFINITIONS
  APP_FONT_SIZE="${APP_FONT_SIZE}" APP_ORIENTATION="${APP_ORIENTATION}")
target_link_libraries(main PRIVATE final SDL3::Headers ${APP_LIBRARIES})
target_link_options(main PRIVATE -Wl,-z,max-page-size=16384 -Wl,--no-undefined
  -Wl,-Bsymbolic         # main() must be the one of the app
  -Wl,-u,JNI_OnLoad      # Java looks this up by name
  -Wl,--gc-sections)
