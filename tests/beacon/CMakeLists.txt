# The beacon protocol and state machine are pure C++, so this harness compiles the module
# directly and runs without game data or a running engine.

opents_add_test(BeaconContract
    NAME beacon
    SOURCES beacontest.cpp
    ENGINE
        netbeacon.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    DOCTEST
)
