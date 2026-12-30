set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

if(CARPOCALYPSE2_MATCHING)
    # The original keeps the small static functions of this library separate
    set(CMAKE_C_FLAGS_RELEASE "/O2 /Ob1 /G5 /DNDEBUG /ML /Oy")
    set(CMAKE_C_FLAGS_RELWITHDEBINFO "/O2 /Ob1 /G5 /DNDEBUG /ML /Oy")
endif()

add_subdirectory(zlib EXCLUDE_FROM_ALL)

add_library(ZLIB::ZLIB ALIAS zlibstatic)
