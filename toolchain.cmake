set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR cortex-m4)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Toolchain location resolution (portable across machines / CI):
#   1) -DTOOLCHAIN_BIN=<dir> on the cmake command line, or
#   2) the STM32CubeIDE bundled toolchain (default below), or
#   3) fall back to arm-none-eabi-* found on PATH (Linux/CI: apt gcc-arm-none-eabi).
if(NOT DEFINED TOOLCHAIN_BIN)
    set(TOOLCHAIN_BIN "C:/ST/STM32CubeIDE_1.18.0/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.13.3.rel1.win32_1.0.0.202411081344/tools/bin")
endif()
set(PROJECT_ROOT "${CMAKE_CURRENT_LIST_DIR}")

if(EXISTS "${TOOLCHAIN_BIN}/arm-none-eabi-gcc.exe")
    set(_TC_PREFIX "${TOOLCHAIN_BIN}/")   # Windows / STM32CubeIDE bundle
    set(_TC_SUFFIX ".exe")
elseif(EXISTS "${TOOLCHAIN_BIN}/arm-none-eabi-gcc")
    set(_TC_PREFIX "${TOOLCHAIN_BIN}/")   # explicit dir, no .exe
    set(_TC_SUFFIX "")
else()
    set(_TC_PREFIX "")                    # rely on PATH (CI / Linux)
    set(_TC_SUFFIX "")
endif()

set(CMAKE_C_COMPILER   "${_TC_PREFIX}arm-none-eabi-gcc${_TC_SUFFIX}")
set(CMAKE_ASM_COMPILER "${_TC_PREFIX}arm-none-eabi-gcc${_TC_SUFFIX}")
set(CMAKE_CXX_COMPILER "${_TC_PREFIX}arm-none-eabi-g++${_TC_SUFFIX}")
set(CMAKE_AR           "${_TC_PREFIX}arm-none-eabi-ar${_TC_SUFFIX}")
set(CMAKE_RANLIB       "${_TC_PREFIX}arm-none-eabi-ranlib${_TC_SUFFIX}")
set(CMAKE_OBJCOPY      "${_TC_PREFIX}arm-none-eabi-objcopy${_TC_SUFFIX}")
set(CMAKE_OBJDUMP      "${_TC_PREFIX}arm-none-eabi-objdump${_TC_SUFFIX}")
set(CMAKE_SIZE         "${_TC_PREFIX}arm-none-eabi-size${_TC_SUFFIX}")

set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")
set(CMAKE_ASM_FLAGS_INIT "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -x assembler-with-cpp")
