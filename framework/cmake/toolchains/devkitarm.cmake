# devkitARM (https://devkitpro.org): found through DEVKITARM or at its usual place
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(_roots "$ENV{DEVKITARM}" "C:/devkitPro/devkitARM" "/opt/devkitpro/devkitARM")
find_program(DEVKITARM_GXX arm-none-eabi-g++ PATHS ${_roots} PATH_SUFFIXES bin NO_DEFAULT_PATH REQUIRED)
get_filename_component(DEVKITARM_BIN "${DEVKITARM_GXX}" DIRECTORY)
get_filename_component(_suffix "${DEVKITARM_GXX}" EXT)

set(CMAKE_CXX_COMPILER "${DEVKITARM_GXX}")
set(CMAKE_C_COMPILER "${DEVKITARM_BIN}/arm-none-eabi-gcc${_suffix}")
set(CMAKE_ASM_COMPILER "${DEVKITARM_BIN}/arm-none-eabi-gcc${_suffix}")
# (a program for the console cannot be linked without our linker scripts)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
