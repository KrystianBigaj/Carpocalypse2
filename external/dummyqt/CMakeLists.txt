if(CARPOCALYPSE2_MATCHING)
    add_library(quicktime_dummy STATIC
        src/dummy.c
    )
else()
    add_library(quicktime_dummy STATIC
        src/qtcodec.c
        src/qtcodec.h
        src/quicktime.c
    )
    if(UNIX)
        target_link_libraries(quicktime_dummy PRIVATE m)
    endif()
endif()
add_library(QuickTime::Dummy ALIAS quicktime_dummy)
target_include_directories(quicktime_dummy PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(quicktime_dummy PUBLIC c2_hooks)
