if(CARPOCALYPSE2_MATCHING)
    # The version in the original
    add_library(zlibstatic STATIC
        zlib-1.0.4/adler32.c
        zlib-1.0.4/compress.c
        zlib-1.0.4/crc32.c
        zlib-1.0.4/deflate.c
        zlib-1.0.4/gzio.c
        zlib-1.0.4/infblock.c
        zlib-1.0.4/infcodes.c
        zlib-1.0.4/inffast.c
        zlib-1.0.4/inflate.c
        zlib-1.0.4/inftrees.c
        zlib-1.0.4/infutil.c
        zlib-1.0.4/trees.c
        zlib-1.0.4/uncompr.c
        zlib-1.0.4/zutil.c
    )
    target_include_directories(zlibstatic PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.0.4")

    # The original keeps the small static functions of this library separate
    set(CMAKE_C_FLAGS_RELEASE "/O2 /Ob1 /G5 /DNDEBUG /ML /Oy")
    set(CMAKE_C_FLAGS_RELWITHDEBINFO "/O2 /Ob1 /G5 /DNDEBUG /ML /Oy")
else()
    set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

    add_subdirectory(zlib EXCLUDE_FROM_ALL)
endif()

add_library(ZLIB::ZLIB ALIAS zlibstatic)
