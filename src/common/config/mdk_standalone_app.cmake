# Unified CMake helper for mayhem-mdk standalone apps (with or without baseband).
#
# Minimal CMakeLists.txt for ANY new app:
#
#   cmake_minimum_required(VERSION 3.16)
#   if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/common/config/mdk_standalone_app.cmake")
#       include("${CMAKE_CURRENT_SOURCE_DIR}/common/config/mdk_standalone_app.cmake")
#   else()
#       include("${CMAKE_CURRENT_SOURCE_DIR}/../common/config/mdk_standalone_app.cmake")
#   endif()
#   mdk_standalone_app()
#
# Optional arguments:
#   mdk_standalone_app(
#       [NAME my_app]            # Default: current directory name
#       [BB_FLASH_SIZE 40k]      # M4 baseband code budget (default: 40k)
#       [BB_RAM_SIZE 36k]        # M4 baseband RAM budget  (default: 36k)
#       [LDSCRIPT <path>]        # Custom M0 linker script
#   )
#
# Behavior:
#   - Automatically finds all app *.c / *.cpp sources (no filenames needed).
#   - Links common/ui/*.cpp as a static library so unused UI modules cost 0 bytes.
#   - If a baseband/ subfolder with *.c / *.cpp exists:
#       1) Builds the Cortex-M4 .ppbb (auto-linking only used DSP modules)
#       2) Bundles M0 + M4 into one self-contained <name>.ppmp (128B aligned)
#       3) Generates <name>.h for I2C modules.
#   - If no baseband/ subfolder exists:
#       1) Outputs plain <name>.ppmp + <name>.h.

include(CheckCXXCompilerFlag)

macro(mdk_standalone_app)
    cmake_parse_arguments(MDK "" "NAME;BB_FLASH_SIZE;BB_RAM_SIZE;LDSCRIPT" "" ${ARGN})

    if(NOT MDK_BB_FLASH_SIZE)
        set(MDK_BB_FLASH_SIZE "40k")
    endif()
    if(NOT MDK_BB_RAM_SIZE)
        set(MDK_BB_RAM_SIZE "36k")
    endif()

    if(MDK_NAME)
        project(${MDK_NAME} CXX C ASM)
    elseif(NOT PROJECT_NAME OR PROJECT_NAME STREQUAL "Project")
        get_filename_component(_mdk_dir_name "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
        project(${_mdk_dir_name} CXX C ASM)
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/common/standalone_application.hpp")
        set(COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common")
    else()
        get_filename_component(COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../common" ABSOLUTE)
    endif()

    set(USE_OPT "-Os -g --specs=nano.specs --specs=nosys.specs")
    set(USE_COPT "-std=gnu99")

    check_cxx_compiler_flag("-std=c++20" cpp20_supported)
    if(cpp20_supported)
        set(USE_CPPOPT "-std=c++20")
    else()
        set(USE_CPPOPT "-std=c++17")
    endif()
    set(USE_CPPOPT "${USE_CPPOPT} -fno-rtti -fno-exceptions -Weffc++ -Wuninitialized -fno-use-cxa-atexit")

    set(USE_LINK_GC yes)
    set(USE_LTO no)
    set(USE_THUMB yes)
    set(USE_VERBOSE_COMPILE no)
    set(USE_FPU no)

    if(MDK_LDSCRIPT)
        set(LDSCRIPT "${MDK_LDSCRIPT}")
    else()
        set(LDSCRIPT "${COMMON_DIR}/config/standalone_application_baseband_linker_script.ld")
    endif()

    # Auto-discover app's own M0 sources (excluding common/, baseband/, build/)
    file(GLOB_RECURSE _app_c   "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
    file(GLOB_RECURSE _app_cpp "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
    foreach(_list _app_c _app_cpp)
        if(${_list})
            list(FILTER ${_list} EXCLUDE REGEX "^${CMAKE_CURRENT_SOURCE_DIR}/(common|baseband|build)/")
        endif()
    endforeach()

    set(CSRC ${_app_c})
    set(CPPSRC
        ${_app_cpp}
        "${COMMON_DIR}/standaloneviewmirror.cpp"
    )
    set(ACSRC)
    set(ACPPSRC)
    set(TCSRC)
    set(TCPPSRC)
    set(ASMSRC)

    set(INCDIR
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${COMMON_DIR}"
        "${COMMON_DIR}/ui"
    )

    set(MCU cortex-m0)
    set(AOPT)
    set(TOPT "-mthumb -DTHUMB")
    set(CWARN "-Wall -Wextra -Wstrict-prototypes")
    set(CPPWARN "-Wall -Wextra -Wno-psabi")
    set(DDEFS "-DLPC43XX -DLPC43XX_M0 -D__NEWLIB__ -DHACKRF_ONE -DTOOLCHAIN_GCC -DTOOLCHAIN_GCC_ARM -D_RANDOM_TCC=0")
    set(DADEFS)
    set(DINCDIR)
    set(DLIBDIR)
    set(DLIBS)
    set(UDEFS)
    set(UADEFS)
    set(UINCDIR)
    set(ULIBDIR)
    set(ULIBS)

    include("${COMMON_DIR}/config/rules.cmake")
    separate_arguments(_m0_defs UNIX_COMMAND "${DEFS}")

    # Compile common/ui/*.cpp as a static library so only referenced widgets/modules are linked.
    file(GLOB _common_ui_cpp "${COMMON_DIR}/ui/*.cpp")
    add_library(mdk_ui STATIC ${_common_ui_cpp})
    target_compile_options(mdk_ui PRIVATE ${_m0_defs})
    target_include_directories(mdk_ui PRIVATE "${COMMON_DIR}" "${COMMON_DIR}/ui")

    add_executable(${PROJECT_NAME}.ppsi ${CSRC} ${CPPSRC} ${ASMSRC})
    set_target_properties(${PROJECT_NAME}.ppsi PROPERTIES LINK_DEPENDS "${LDSCRIPT}")
    target_compile_options(${PROJECT_NAME}.ppsi PRIVATE ${_m0_defs})
    target_include_directories(${PROJECT_NAME}.ppsi PRIVATE . ${INCDIR})

    target_link_libraries(${PROJECT_NAME}.ppsi PRIVATE
        mdk_ui
        "-Wl,-Map=${PROJECT_NAME}.map"
        "-Wl,--print-memory-usage"
        "-Wl,-wrap,_malloc_r"
        "-Wl,-wrap,_free_r"
    )

    # Check if the app provides a baseband/ subfolder with M4 source files
    file(GLOB_RECURSE _bb_detect
        "${CMAKE_CURRENT_SOURCE_DIR}/baseband/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/baseband/*.c"
    )

    if(_bb_detect)
        set(MDK_APP_NAME "${PROJECT_NAME}")
        set(MDK_APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
        set(MDK_BB_OUT "${CMAKE_CURRENT_BINARY_DIR}/baseband/${PROJECT_NAME}.ppbb")
        set(MDK_BB_FLASH_SIZE "${MDK_BB_FLASH_SIZE}")
        set(MDK_BB_RAM_SIZE "${MDK_BB_RAM_SIZE}")

        add_subdirectory("${COMMON_DIR}/baseband/app_bb" "${CMAKE_CURRENT_BINARY_DIR}/baseband")

        add_custom_command(
            OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.ppmp"
            COMMAND ${CMAKE_OBJCOPY} -v -O binary "$<TARGET_FILE:${PROJECT_NAME}.ppsi>" "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.m0.bin"
            COMMAND python3 "${COMMON_DIR}/config/bundle_ppmp.py"
                "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.m0.bin"
                "${MDK_BB_OUT}"
                "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.ppmp"
            COMMAND python3 "${COMMON_DIR}/config/create_header.py"
                "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.ppmp"
                "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.h"
            DEPENDS ${PROJECT_NAME}.ppsi ${PROJECT_NAME}_bb "${MDK_BB_OUT}"
        )
    else()
        add_custom_command(
            OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.ppmp"
            COMMAND ${CMAKE_OBJCOPY} -v -O binary "$<TARGET_FILE:${PROJECT_NAME}.ppsi>" "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.ppmp"
            COMMAND python3 "${COMMON_DIR}/config/create_header.py"
                "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.ppmp"
                "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.h"
            DEPENDS ${PROJECT_NAME}.ppsi
        )
    endif()

    add_custom_target(
        ${PROJECT_NAME} ALL
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.ppmp"
    )
endmacro()
