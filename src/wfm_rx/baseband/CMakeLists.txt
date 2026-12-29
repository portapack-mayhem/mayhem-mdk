# Cortex-M4 standalone baseband (.ppbb) target — isolated directory scope so
# parent Cortex-M0 flags from rules.cmake never leak into M4 compilation.
set(CMAKE_C_FLAGS "")
set(CMAKE_CXX_FLAGS "")
set(CMAKE_ASM_FLAGS "")
set(CMAKE_EXE_LINKER_FLAGS "")

include("${COMMON_DIR}/baseband/standalone_baseband.cmake")

add_standalone_baseband(wfm_rx_bb
    OUTPUT "${CMAKE_BINARY_DIR}/wfm_rx.ppbb"
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/wfm_rx_bb.cpp"
        "${STANDALONE_BASEBAND_DSP_DIR}/audio_dma.cpp"
        "${STANDALONE_BASEBAND_DSP_DIR}/tone_gen.cpp"
        "${STANDALONE_BASEBAND_DSP_DIR}/dsp_decimate.cpp"
        "${STANDALONE_BASEBAND_DSP_DIR}/dsp_demodulate.cpp"
        "${STANDALONE_BASEBAND_DSP_DIR}/fxpt_atan2.cpp"
        "${STANDALONE_BASEBAND_COMMON_DIR}/buffer.cpp"
        "${STANDALONE_BASEBAND_COMMON_DIR}/dsp_fir_taps.cpp"
        "${STANDALONE_BASEBAND_COMMON_DIR}/dsp_iir.cpp"
    INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/.."
    FLASH_SIZE 40k
    RAM_SIZE 56k
)
