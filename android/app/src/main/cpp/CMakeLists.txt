cmake_minimum_required(VERSION 3.18)
project(dottios C)
set(CMAKE_C_FLAGS_RELWITHDEBINFO "-O2 -g0")
set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src)
add_library(dottios SHARED ${SRC}/android.c ${SRC}/host.c)
# android.c is the whole system without a C library, exactly as on the flashed phone and in the browser
set_source_files_properties(${SRC}/android.c PROPERTIES COMPILE_FLAGS "-std=gnu11 -O3 -ffast-math -ffreestanding -fno-builtin -w -isystem ${SRC}/stb/inc -I${SRC}" OBJECT_DEPENDS "${SRC}/apps.c;${SRC}/apps2.c;${SRC}/apps3.c;${SRC}/core.c;${SRC}/fs.c;${SRC}/gfx.c;${SRC}/icons.c;${SRC}/look.c;${SRC}/settings.c;${SRC}/setup.c;${SRC}/shell.c;${SRC}/real.c;${SRC}/png.c;${SRC}/lang.h;${SRC}/netui.c;${SRC}/../netsurf/dotti/ns.h")
set_source_files_properties(${SRC}/host.c PROPERTIES COMPILE_FLAGS "-std=gnu11 -O2 -Wall -Wno-unused-parameter")
target_compile_options(dottios PRIVATE -fvisibility=hidden)
target_link_options(dottios PRIVATE -Wl,-z,max-page-size=16384 -Wl,--exclude-libs,ALL)
# an object library: parts of NetSurf register themselves at start, and a static library would lose them
set(NETSURF_KIND OBJECT)
add_subdirectory(${SRC}/../netsurf netsurf)
target_link_libraries(dottios netsurf android aaudio log m z)
