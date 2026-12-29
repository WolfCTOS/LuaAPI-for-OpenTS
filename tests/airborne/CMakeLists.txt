# The airborne index is header-only, so the harness compiles nothing from code/. It
# supplies plain objects, since the index only stores and compares their addresses.

opents_add_test(AirborneIndexTest
    NAME airborneindex
    SOURCES airborneindextest.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    DOCTEST
)
