# The software blitters and the buffers they wrap are compiled straight into the harness.
# It lives outside code/ so that the recursive glob building OpenTS cannot pick this
# target's entry point up.

opents_add_test(BlitSimd
    NAME blitsimd
    SOURCES blitsimdtest.cpp
    ENGINE
        zbuffer.cpp
        abuffer.cpp
        xsurface.cpp
        blit.cpp
        buff.cpp
        _zbuffer.cpp
        _alpha.cpp
        alphalighting.cpp
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    FLOAT
    DOCTEST
)

# The benchmark is built on request and not registered with CTest, so normal test runs
# stay quick. Build it with: cmake --build <build> --target BlitSimdBench --config Release
add_executable(BlitSimdBench EXCLUDE_FROM_ALL
    blitsimdbench.cpp
    "${CMAKE_SOURCE_DIR}/code/zbuffer.cpp"
    "${CMAKE_SOURCE_DIR}/code/abuffer.cpp"
    "${CMAKE_SOURCE_DIR}/code/xsurface.cpp"
    "${CMAKE_SOURCE_DIR}/code/blit.cpp"
    "${CMAKE_SOURCE_DIR}/code/buff.cpp"
    "${CMAKE_SOURCE_DIR}/code/_zbuffer.cpp"
    "${CMAKE_SOURCE_DIR}/code/_alpha.cpp"
    "${CMAKE_SOURCE_DIR}/code/alphalighting.cpp"
)
set_target_properties(BlitSimdBench PROPERTIES FOLDER "Tests")
opents_test_compile_options(BlitSimdBench)
target_include_directories(BlitSimdBench PRIVATE "${CMAKE_SOURCE_DIR}/code")
target_compile_definitions(BlitSimdBench PRIVATE WIN32 _WINDOWS _MBCS NOMINMAX)
if(MSVC)
    target_compile_options(BlitSimdBench PRIVATE $<$<CONFIG:Release>:/O2>)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        target_compile_options(BlitSimdBench PRIVATE /arch:SSE2)
    endif()
endif()
