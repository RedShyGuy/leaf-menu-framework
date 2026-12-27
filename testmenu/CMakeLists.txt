# A menu with every building block of the framework and no cheats: to try the framework, and to copy from (README.md).
get_property(version GLOBAL PROPERTY LEAF_FRAMEWORK_VERSION)
leaf_add_menu(leaf-testmenu
    VERSION ${version}
    SOURCES src/dTestMenu.cpp
    MESSAGES assets/Str/LEAF_TEST.json)
