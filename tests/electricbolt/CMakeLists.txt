# The electric bolt geometry is compiled straight into the harness with the presentation generator
# it draws from. The harness supplies the sync recorder hook, which a non-recording generator
# never records to.

opents_add_test(ElectricBolt
    NAME electricbolt
    SOURCES electricbolttest.cpp
    ENGINE
        electricboltgeometry.cpp
        _rand.cpp
        random.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    DOCTEST
)
