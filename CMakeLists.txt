cmake_minimum_required(VERSION 3.21)
project(leaf-menu-framework VERSION 0.1.0 LANGUAGES CXX ASM)

# (for the editor: .vscode/c_cpp_properties.json)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# the framework, and a menu to try it
add_subdirectory(framework)
add_subdirectory(testmenu)
