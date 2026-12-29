# The tab mapping and tab state are header-only, so the harness compiles nothing from code/.

opents_add_test(SidebarTabsTest
    NAME sidebartabs
    SOURCES sidebartabstest.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    DOCTEST
)
