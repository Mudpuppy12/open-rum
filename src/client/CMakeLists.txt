message("Creating rum_client")

add_definitions(-DRUM_CLIENT)

file(GLOB_RECURSE src_files RELATIVE ${CMAKE_CURRENT_LIST_DIR}
     *.cpp *.hpp *.c *.h *.inl *.rc)

if(NOT USE_FMOD)
  list(FILTER src_files EXCLUDE REGEX "c_sound_fmod\\.(cpp|h)$")
endif()

if(NOT WIN32)
  list(FILTER src_files EXCLUDE REGEX "\\.rc$")
endif()

set(src_files ${src_files} ${SDK_PATH}/iniparser/iniparser.c)
set(src_files ${src_files} ${SDK_PATH}/md5/md5.cpp)
set(src_files ${src_files} ${SDK_PATH}/glad/src/glad.c)

include_directories(${SDK_PATH}/imgui)
file(GLOB imgui_files ${SDK_PATH}/imgui
     ${SDK_PATH}/imgui/*.h
     ${SDK_PATH}/imgui/*.cpp)

# GLFW PRE --------------------------------------------------------------------

if(USE_GLFW)
  message(STATUS "Including GLFW")
  add_definitions(-DUSE_GLFW)
  add_definitions(-DFREEIMAGE_LIB)
  include_directories(${SDK_PATH}/glad/include)
  if(WIN32)
    include_directories(${SDK_PATH}/directx7/include)
    include_directories(${SDK_PATH}/FreeImage)
    include_directories(${SDK_PATH}/glfw/include)
  endif()
  if(CMAKE_CL_64)
    link_directories(${SDK_PATH}/FreeImage/lib/x64)
    link_directories(${SDK_PATH}/glfw/lib/x64)
    link_directories(${SDK_PATH}/libpng/lib/x64)
  endif()

  file(GLOB imgui_files ${SDK_PATH}/imgui/backends
       ${SDK_PATH}/imgui/backends/*.h
       ${SDK_PATH}/imgui/backends/*.cpp)
endif()

# NO-OP AUDIO PRE -------------------------------------------------------------

if(NOT USE_FMOD)
  message(STATUS "Including no-op client audio")
  add_definitions(-DRUM_NO_AUDIO)
endif()

# FMOD PRE --------------------------------------------------------------------

if(USE_FMOD)
  message(STATUS "Including FMOD")
  add_definitions(-DUSE_FMOD)
  include_directories(${SDK_PATH}/fmod/api/inc)
  link_directories(${SDK_PATH}/fmod/api/lib)
endif()

# FREETYPE PRE ----------------------------------------------------------------

if(WIN32)
  include_directories(${SDK_PATH}/freetype/include)
endif()
if(CMAKE_CL_64)
  link_directories(${SDK_PATH}/freetype/lib/x64)
endif()

# CLIENT ----------------------------------------------------------------------

add_executable(rum_client ${src_files} ${imgui_files})

if(MSVC)
  target_compile_options(rum_client PRIVATE
                         $<$<CONFIG:Debug>:/EHsc /MTd /Zi /Od>
                         $<$<CONFIG:Release>:/EHsc /MT /DNDEBUG>)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
  target_compile_options(rum_client PRIVATE -fpermissive)
endif()

if(MSVC)
  set(CMAKE_EXE_LINKER_FLAGS_DEBUG "/SAFESEH:NO /SUBSYSTEM:CONSOLE /ENTRY:\"mainCRTStartup\" /NODEFAULTLIB:libc.lib /NODEFAULTLIB:libcmt.lib /NODEFAULTLIB:msvcrt.lib /INCREMENTAL /DEBUG /MANIFESTUAC:NO")
  set(CMAKE_EXE_LINKER_FLAGS_RELEASE "/SAFESEH:NO /SUBSYSTEM:WINDOWS /ENTRY:\"mainCRTStartup\" /NODEFAULTLIB:libc.lib /NODEFAULTLIB:msvcrt.lib /MANIFESTUAC:NO")
endif()

# Use C++ 17 by default
set_target_properties(rum_client PROPERTIES
                      DEBUG_POSTFIX "_debug"
                      CXX_STANDARD 17)

add_dependencies(rum_client rum_lib rum_debugger)

# CUO LINK --------------------------------------------------------------------

if(WIN32)
  target_link_libraries(rum_client optimized rum_lib debug rum_lib_debug)
else()
  target_link_libraries(rum_client rum_lib)
endif()

# DEBUGGER LINK ---------------------------------------------------------------

if(WIN32)
  target_link_libraries(rum_client optimized rum_debugger debug rum_debugger_debug)
else()
  target_link_libraries(rum_client rum_debugger)
endif()

# GLFW LINK -------------------------------------------------------------------

#target_link_libraries(rum_client ddraw.lib dsound.lib dinput.lib dxguid.lib)

if(USE_GLFW)
  if(WIN32)
    target_link_libraries(rum_client glfw3)
    target_link_libraries(rum_client LibPNG)
    target_link_libraries(rum_client optimized FreeImageLib debug FreeImageLibD)
  elseif(APPLE)
    find_package(glfw3 REQUIRED)
    find_library(FREEIMAGE_LIBRARY freeimage FreeImage REQUIRED)
    find_path(FREEIMAGE_INCLUDE_DIR FreeImage.h freeimage.h REQUIRED)
    find_library(OPENGL_FRAMEWORK OpenGL REQUIRED)
    find_library(COCOA_FRAMEWORK Cocoa REQUIRED)
    find_library(IOKIT_FRAMEWORK IOKit REQUIRED)
    find_library(COREVIDEO_FRAMEWORK CoreVideo REQUIRED)

    target_include_directories(rum_client PRIVATE ${FREEIMAGE_INCLUDE_DIR})
    target_link_libraries(rum_client glfw ${FREEIMAGE_LIBRARY} ${OPENGL_FRAMEWORK} ${COCOA_FRAMEWORK}
                          ${IOKIT_FRAMEWORK} ${COREVIDEO_FRAMEWORK})
  endif()
endif()

# FMOD LINK -------------------------------------------------------------------

if(USE_FMOD)
  if(${CMAKE_CL_64})
    target_link_libraries(rum_client fmodex64_vc)
  else()
    target_link_libraries(rum_client fmodex_vc)
  endif()
endif()

if(WIN32)
  target_link_libraries(rum_client freetype)
elseif(APPLE)
  find_package(Freetype REQUIRED)
  target_link_libraries(rum_client Freetype::Freetype)
else()
  target_link_libraries(rum_client freetype)
endif()

# SQLITE LINK -----------------------------------------------------------------

if(WIN32)
  target_link_libraries(rum_client sqlite3)
else()
  target_link_libraries(rum_client ${SQLITE3_LIBRARY})
endif()

# SQUIRREL LINK ---------------------------------------------------------------

if(WIN32)
  target_link_libraries(rum_client optimized sqstdlib debug sqstdlibD)
  target_link_libraries(rum_client optimized squirrel debug squirrelD)
else()
  target_link_libraries(rum_client ${SQSTDLIB_LIBRARY} ${SQUIRREL_LIBRARY})
endif()

# ZLIB LINK -------------------------------------------------------------------

if(WIN32)
  target_link_libraries(rum_client ZLib)
else()
  target_link_libraries(rum_client ZLIB::ZLIB)
endif()

# WINDOWS LINK ----------------------------------------------------------------

if(WIN32)
  target_link_libraries(rum_client gdi32 ole32 winmm ws2_32)
elseif(UNIX)
  target_link_libraries(rum_client Threads::Threads)
endif()

# POST BUILD ------------------------------------------------------------------

if(WIN32)
  # Copy the executable file to root
  add_custom_command(TARGET rum_client POST_BUILD
                     COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:rum_client>" ${PROJECT_SOURCE_DIR})

  # Copy the .pdb over, but only in debug mode. For release mode, this will attempt to copy the client executable again,
  # which won't happen because they won't be different
  add_custom_command(TARGET rum_client POST_BUILD
                     COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<$<CONFIG:debug>:$<TARGET_FILE_DIR:rum_client>/rum_client_debug.pdb>$<$<CONFIG:release>:$<TARGET_FILE:rum_client>>" "$<$<CONFIG:debug>:${PROJECT_SOURCE_DIR}/rum_client_debug.pdb>$<$<CONFIG:release>:${PROJECT_SOURCE_DIR}>")
endif()

target_precompile_headers(rum_client PRIVATE
                          "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_SOURCE_DIR}/src/client/c_pch.h>")
