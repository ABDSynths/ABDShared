# ==============================================================================
# ABDRSynthTemplate.cmake — Plantilla unica compartida para sintes ABDR/Thin-Shell
# ==============================================================================

# CMake requiere enable_language() en ámbito de fichero (no dentro de una function()).
# Sin esto, en macOS las variables CMAKE_OBJCXX_COMPILE_OBJECT se pierden al salir de
# abd_synth_template_dry() y falla la generación de targets AUv2/CHOC (.mm).
if(APPLE AND NOT EMSCRIPTEN)
    if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET OR "${CMAKE_OSX_DEPLOYMENT_TARGET}" STREQUAL "")
        set(CMAKE_OSX_DEPLOYMENT_TARGET "13.3" CACHE STRING "Minimum macOS deployment target" FORCE)
    endif()
    enable_language(OBJC OBJCXX)
endif()

function(abd_resolve_shared_code_dir DEFAULT_REL)
    if(DEFINED ENV{ABDSHARED_CODE_DIR} AND NOT DEFINED ABDSHARED_CODE_DIR)
        set(ABDSHARED_CODE_DIR "$ENV{ABDSHARED_CODE_DIR}")
    endif()
    if(NOT DEFINED ABDSHARED_CODE_DIR OR "${ABDSHARED_CODE_DIR}" STREQUAL "")
        set(ABDSHARED_CODE_DIR "${DEFAULT_REL}")
    endif()
    get_filename_component(_resolved "${ABDSHARED_CODE_DIR}" ABSOLUTE)
    if(NOT EXISTS "${_resolved}/CMakeLists.txt")
        message(FATAL_ERROR "ABDShared/Code no encontrado en ${_resolved} — pasa -DABDSHARED_CODE_DIR=<ruta>/ABDShared/Code o clona ABDShared como repositorio hermano.")
    endif()
    set(ABDSHARED_CODE_DIR "${_resolved}" CACHE PATH "Path to ABDShared Code directory" FORCE)
endfunction()

function(abd_preflight_workspace_and_banks ROOT_DIR)
    set(_manifest_path "${ROOT_DIR}/synth.manifest.json")
    if(NOT EXISTS "${_manifest_path}")
        message(FATAL_ERROR "Falta synth.manifest.json en ${ROOT_DIR}.")
    endif()
    file(READ "${_manifest_path}" _man_json)
    get_filename_component(_suite_dir "${ROOT_DIR}/.." ABSOLUTE)

    string(JSON _req_len ERROR_VARIABLE _req_err LENGTH "${_man_json}" "workspace" "requiredRepos")
    if(NOT _req_err AND _req_len GREATER 0)
        math(EXPR _req_last "${_req_len} - 1")
        set(_missing_repos "")
        foreach(_i RANGE 0 ${_req_last})
            string(JSON _repo_name GET "${_man_json}" "workspace" "requiredRepos" ${_i})
            if(NOT EXISTS "${_suite_dir}/${_repo_name}")
                list(APPEND _missing_repos "${_repo_name}")
            endif()
        endforeach()
        if(_missing_repos)
            string(REPLACE ";" ", " _missing_csv "${_missing_repos}")
            message(FATAL_ERROR "Faltan repositorios hermanos declarados en synth.manifest.json (${_missing_csv}) dentro de ${_suite_dir}.")
        endif()
    endif()

    abd_read_synth_manifest("${ROOT_DIR}" _PRE_MAN)
    if(_PRE_MAN_FACTORY_BANK)
        set(_found_bank FALSE)
        set(_candidates
            "${ROOT_DIR}/${_PRE_MAN_FACTORY_BANK}"
            "${_suite_dir}/WORKING FOLDER/ABDSynths/${_PRE_MAN_MODEL_FOLDER}/Banks/Factory/${_PRE_MAN_FACTORY_BANK}"
        )
        if(_PRE_MAN_FIXTURE_PATH)
            list(APPEND _candidates "${ROOT_DIR}/${_PRE_MAN_FIXTURE_PATH}")
        endif()
        if(DEFINED ENV{ABDSYNTHS_BANKS_DIR} AND NOT "$ENV{ABDSYNTHS_BANKS_DIR}" STREQUAL "")
            list(APPEND _candidates "$ENV{ABDSYNTHS_BANKS_DIR}/ABDSynths/${_PRE_MAN_MODEL_FOLDER}/Banks/Factory/${_PRE_MAN_FACTORY_BANK}")
        endif()
        foreach(_cand IN LISTS _candidates)
            if(EXISTS "${_cand}")
                set(_found_bank TRUE)
                break()
            endif()
        endforeach()
        if(NOT _found_bank)
            message(STATUS "[ABD Preflight] Banco '${_PRE_MAN_FACTORY_BANK}' no encontrado en WORKING FOLDER; hidrata con: node \"${_suite_dir}/ABDShared/Scripts/abd-tools.mjs\" banks:hydrate --product ${_PRE_MAN_PRODUCT_ID}")
        endif()
    endif()
endfunction()

function(abd_synth_template_headless)
    cmake_parse_arguments(HL "" "ROOT_DIR" "LINK_LIBS;COMPILE_DEFS" ${ARGN})
    if(NOT HL_ROOT_DIR)
        message(FATAL_ERROR "abd_synth_template_headless: ROOT_DIR is required")
    endif()
    abd_resolve_shared_code_dir("${HL_ROOT_DIR}/../ABDShared/Code")
    enable_testing()
    set(ABDSHARED_BUILD_HARDWAREDRIVERS OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_HARDWAREMIDIDETECT OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_BANKMANAGER OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_PLUGINWRAPPER OFF CACHE BOOL "" FORCE)
    add_subdirectory("${ABDSHARED_CODE_DIR}" "${CMAKE_BINARY_DIR}/ABDShared_build")
    include("${ABDSHARED_CODE_DIR}/PluginWrapper/SynthFactory.cmake")
    abd_preflight_workspace_and_banks("${HL_ROOT_DIR}")
endfunction()

function(abd_synth_template_dry)
    cmake_parse_arguments(DRY "SKIP_TIER1_GATE" "TARGET;ROOT_DIR;ENGINE_LIB;GOLDEN_FILE;OUTPUT_NAME" "SOURCES;LINK_LIBS;COMPILE_DEFS;EXTRA_LIBS" ${ARGN})
    if(NOT DRY_ROOT_DIR OR NOT DRY_TARGET OR NOT DRY_ENGINE_LIB)
        message(FATAL_ERROR "abd_synth_template_dry: TARGET, ROOT_DIR and ENGINE_LIB are required")
    endif()
    if(MSVC)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" PARENT_SCOPE)
    endif()
    abd_resolve_shared_code_dir("${DRY_ROOT_DIR}/../ABDShared/Code")
    include("${ABDSHARED_CODE_DIR}/PluginWrapper/PluginWrapper.cmake")
    abd_init_dry_project()
    add_subdirectory("${ABDSHARED_CODE_DIR}" "${CMAKE_BINARY_DIR}/ABDShared_build")
    include("${ABDSHARED_CODE_DIR}/PluginWrapper/SynthFactory.cmake")
    abd_preflight_workspace_and_banks("${DRY_ROOT_DIR}")

    abd_declare_synth_engine(
        TARGET ${DRY_ENGINE_LIB}
        ROOT_DIR "${DRY_ROOT_DIR}"
        SOURCES ${DRY_SOURCES}
        COMPILE_DEFS ${DRY_COMPILE_DEFS}
        LINK_LIBS ${DRY_LINK_LIBS}
    )

    set(_plg_args TARGET ${DRY_TARGET} ROOT_DIR "${DRY_ROOT_DIR}" ENGINE_LIB ${DRY_ENGINE_LIB})
    if(DRY_OUTPUT_NAME)
        list(APPEND _plg_args OUTPUT_NAME "${DRY_OUTPUT_NAME}")
    endif()
    if(DRY_EXTRA_LIBS)
        list(APPEND _plg_args EXTRA_LIBS ${DRY_EXTRA_LIBS})
    endif()
    abd_declare_synth_plugin_from_manifest(${_plg_args})

    enable_testing()
    if(NOT DRY_SKIP_TIER1_GATE AND DRY_GOLDEN_FILE AND EXISTS "${DRY_GOLDEN_FILE}")
        abd_add_synth_tier1_gate(
            TARGET ${DRY_TARGET}_Tier1Gate
            PLUGIN_TARGET ${DRY_TARGET}
            ENGINE_LIB ${DRY_ENGINE_LIB}
            GOLDEN_FILE "${DRY_GOLDEN_FILE}"
        )
    endif()
endfunction()

function(abd_synth_template_wasm)
    cmake_parse_arguments(WASM "" "TARGET;ROOT_DIR;ENGINE_LIB;INITIAL_MEMORY;OUTPUT_NAME" "SOURCES;LINK_LIBS;COMPILE_DEFS;EXTRA_LIBS;EXTRA_EXPORTED_FUNCTIONS" ${ARGN})
    if(NOT WASM_ROOT_DIR OR NOT WASM_TARGET OR NOT WASM_ENGINE_LIB)
        message(FATAL_ERROR "abd_synth_template_wasm: TARGET, ROOT_DIR and ENGINE_LIB are required")
    endif()
    if(NOT WASM_OUTPUT_NAME)
        set(WASM_OUTPUT_NAME "${WASM_TARGET}")
    endif()
    if(NOT WASM_INITIAL_MEMORY)
        set(WASM_INITIAL_MEMORY "33554432")
    endif()
    abd_resolve_shared_code_dir("${WASM_ROOT_DIR}/../ABDShared/Code")
    # Emscripten no compila tests de host C++: se mantienen OFF en el build WASM.
    set(ABDSHARED_BUILD_SYNTHCORE_TESTS OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_SYNTHENGINES_TESTS OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_DSPCORE_TESTS OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_DSPEFFECTS_TESTS OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_HARDWAREDRIVERS OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_HARDWAREMIDIDETECT OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_BANKMANAGER OFF CACHE BOOL "" FORCE)
    set(ABDSHARED_BUILD_PLUGINWRAPPER OFF CACHE BOOL "" FORCE)
    add_subdirectory("${ABDSHARED_CODE_DIR}" "${CMAKE_BINARY_DIR}/ABDShared_build")
    include("${ABDSHARED_CODE_DIR}/PluginWrapper/WasmWrapper.cmake")

    add_library(${WASM_ENGINE_LIB} STATIC ${WASM_SOURCES})
    target_include_directories(${WASM_ENGINE_LIB} PUBLIC
        "${WASM_ROOT_DIR}/Source"
        "${ABDSHARED_CODE_DIR}"
        "${ABDSHARED_CODE_DIR}/../SDKs/choc"
    )
    target_compile_definitions(${WASM_ENGINE_LIB} PUBLIC __EMSCRIPTEN__=1 ${WASM_COMPILE_DEFS})
    target_compile_options(${WASM_ENGINE_LIB} PRIVATE -ffp-contract=off)
    target_link_libraries(${WASM_ENGINE_LIB} PUBLIC ${WASM_LINK_LIBS})

    abd_add_wasm_plugin(
        TARGET ${WASM_TARGET}
        OUTPUT_NAME ${WASM_OUTPUT_NAME}
        ENGINE_LIB ${WASM_ENGINE_LIB}
        INITIAL_MEMORY ${WASM_INITIAL_MEMORY}
        EXTRA_LIBS ${WASM_EXTRA_LIBS}
        EXTRA_EXPORTED_FUNCTIONS ${WASM_EXTRA_EXPORTED_FUNCTIONS}
    )
endfunction()
