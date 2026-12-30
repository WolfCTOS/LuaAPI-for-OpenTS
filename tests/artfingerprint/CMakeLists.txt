# The shroud and fog art fingerprint and shape-file validation are compiled straight into
# this asset-free harness. They live in code/ but have no engine dependencies, so the harness
# compiles them alone. The entry point stays here so the recursive glob building OpenTS
# cannot pick it up.

opents_add_test(ArtFingerprint
    NAME artfingerprint
    SOURCES artfingerprinttest.cpp
    ENGINE
        artfingerprint.cpp
        sha256.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    DOCTEST
)
