# Automatic Cortex-M4 standalone baseband (.ppbb) builder invoked by
# common/config/mdk_standalone_app.cmake whenever an app has a baseband/ folder.
# Runs in its own directory scope so parent M0 flags never leak into M4 builds.

set(CMAKE_C_FLAGS "")
set(CMAKE_CXX_FLAGS "")
set(CMAKE_ASM_FLAGS "")
set(CMAKE_EXE_LINKER_FLAGS "")

include("${COMMON_DIR}/baseband/standalone_baseband.cmake")

file(GLOB_RECURSE _app_bb_cpp "${MDK_APP_DIR}/baseband/*.cpp")
file(GLOB_RECURSE _app_bb_c   "${MDK_APP_DIR}/baseband/*.c")

# Compile all bundled pure M4 DSP + common support modules into a static archive.
# Linker --gc-sections + archive resolution pulls ONLY symbols the app actually uses
# (0 bytes overhead for apps like ADS-B that don't use audio_dma / FIR filters).
set(_bb_dsp_sources
    "${STANDALONE_BASEBAND_DSP_DIR}/audio_dma.cpp"
    "${STANDALONE_BASEBAND_DSP_DIR}/tone_gen.cpp"
    "${STANDALONE_BASEBAND_DSP_DIR}/fxpt_atan2.cpp"
    "${STANDALONE_BASEBAND_DSP_DIR}/dsp_decimate.cpp"
    "${STANDALONE_BASEBAND_DSP_DIR}/dsp_demodulate.cpp"
    "${STANDALONE_BASEBAND_DSP_DIR}/dsp_goertzel.cpp"
    "${STANDALONE_BASEBAND_DSP_DIR}/dsp_hilbert.cpp"
    "${STANDALONE_BASEBAND_DSP_DIR}/dsp_squelch.cpp"
    "${STANDALONE_BASEBAND_COMMON_DIR}/buffer.cpp"
    "${STANDALONE_BASEBAND_COMMON_DIR}/dsp_fir_taps.cpp"
    "${STANDALONE_BASEBAND_COMMON_DIR}/dsp_iir.cpp"
)

add_library(mdk_bb_dsp STATIC ${_bb_dsp_sources})
target_include_directories(mdk_bb_dsp PRIVATE
    "${STANDALONE_BASEBAND_SDK_DIR}"
    "${COMMON_DIR}"
    "${STANDALONE_BASEBAND_COMMON_DIR}"
    "${STANDALONE_BASEBAND_DSP_DIR}"
    "${STANDALONE_BASEBAND_SDK_DIR}/chibios/os/ports/common/ARMCMx/CMSIS/include"
    "${STANDALONE_BASEBAND_SDK_DIR}/chibios/os/ports/common/ARMCMx"
    "${STANDALONE_BASEBAND_SDK_DIR}/chibios/os/ports/GCC/ARMCMx"
    "${STANDALONE_BASEBAND_SDK_DIR}/chibios-portapack/os/ports/GCC/ARMCMx/LPC43xx_M4"
    "${STANDALONE_BASEBAND_SDK_DIR}/chibios/os/kernel/include"
    "${STANDALONE_BASEBAND_SDK_DIR}/chibios/os/hal/include"
    "${STANDALONE_BASEBAND_SDK_DIR}/chibios-portapack/os/hal/platforms/LPC43xx_M4"
    "${STANDALONE_BASEBAND_SDK_DIR}/chibios-portapack/os/hal/platforms/LPC43xx"
    "${STANDALONE_BASEBAND_SDK_DIR}/chibios-portapack/boards/PORTAPACK_BASEBAND"
)
target_compile_definitions(mdk_bb_dsp PRIVATE
    LPC43XX
    LPC43XX_M4
    __NEWLIB__
    TOOLCHAIN_GCC
    TOOLCHAIN_GCC_ARM
    CORTEX_USE_FPU=TRUE
    THUMB
    THUMB_PRESENT
    THUMB_NO_INTERWORKING
)
target_compile_options(mdk_bb_dsp PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mno-thumb-interwork
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -fsingle-precision-constant
    -O3
    -ffunction-sections
    -fdata-sections
    -fno-common
    -fno-math-errno
    --specs=nano.specs
    -std=c++17
    -fno-rtti
    -fno-exceptions
    -fno-use-cxa-atexit
    -Wno-register
)

add_standalone_baseband(${MDK_APP_NAME}_bb
    OUTPUT "${MDK_BB_OUT}"
    SOURCES ${_app_bb_c} ${_app_bb_cpp}
    INCLUDES "${MDK_APP_DIR}" "${MDK_APP_DIR}/baseband"
    FLASH_SIZE "${MDK_BB_FLASH_SIZE}"
    RAM_SIZE "${MDK_BB_RAM_SIZE}"
    LIBS mdk_bb_dsp
)
