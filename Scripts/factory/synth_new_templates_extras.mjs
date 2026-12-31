/**
 * @file synth_new_templates_extras.mjs
 * @brief Plantillas WASM, CI Multi-OS y 4 documentos raíz obligatorios para synth:new.
 */

export function renderExtras(ctx) {
  const wasmCmake = `cmake_minimum_required(VERSION 3.22)
project(${ctx.repoName}_WASM LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(DEFINED ENV{ABDSHARED_CODE_DIR} AND NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "$ENV{ABDSHARED_CODE_DIR}")
endif()
if(NOT DEFINED ABDSHARED_CODE_DIR OR "\${ABDSHARED_CODE_DIR}" STREQUAL "")
    set(ABDSHARED_CODE_DIR "\${CMAKE_CURRENT_SOURCE_DIR}/../../ABDShared/Code")
endif()
get_filename_component(_root "\${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
include("\${_root}/DspSources.cmake")
include("\${ABDSHARED_CODE_DIR}/PluginWrapper/ABDRSynthTemplate.cmake")
abd_synth_template_wasm(
    TARGET ${ctx.productId}_dsp
    ROOT_DIR "\${_root}"
    ENGINE_LIB ${ctx.productId}_wasm_engine
    SOURCES \${${ctx.upperId}_ADAPTER_SOURCES}
    LINK_LIBS ABDShared::SynthCore ABDShared::DspCore ABDShared::DiagnosticProbe
    INITIAL_MEMORY 33554432
)
`;

  const wasmBat = [
    '@echo off',
    'setlocal',
    'if defined EMSDK if exist "%EMSDK%\\emsdk_env.bat" call "%EMSDK%\\emsdk_env.bat"',
    'cd /d "%~dp0"',
    'if not exist build_wasm mkdir build_wasm',
    'call emcmake cmake -G Ninja -S . -B build_wasm -DCMAKE_BUILD_TYPE=Release',
    'if errorlevel 1 exit /b 1',
    `cmake --build build_wasm --target ${ctx.productId}_dsp`,
    'if errorlevel 1 exit /b 1',
    'if not exist "..\\WebUI\\src\\wasm" mkdir "..\\WebUI\\src\\wasm"',
    `copy /Y "build_wasm\\${ctx.productId}_dsp.*" "..\\WebUI\\src\\wasm\\" >nul`,
    'echo [OK] WASM built for ' + ctx.repoName,
    '',
  ].join('\r\n');

  const ciYml = `name: ${ctx.repoName} CI
on:
  push:
    branches: [main, master]
  pull_request:
    branches: [main, master]
  workflow_dispatch:
jobs:
  synth-ci:
    uses: ABDSynths/ABDShared/.github/workflows/reusable-synth-ci.yml@v1.3.0
    with:
      synth_repo: ${ctx.repoName}
`;

  const releaseYml = `name: ${ctx.repoName} Release
on:
  push:
    tags:
      - 'v*'
  workflow_dispatch:
    inputs:
      version:
        description: 'Release SemVer (e.g. 0.1.0)'
        required: true
        default: '0.1.0'
permissions:
  contents: read
concurrency:
  group: ${ctx.repoName.toLowerCase()}-release-\${{ github.ref }}
  cancel-in-progress: false
jobs:
  synth-release:
    uses: ABDSynths/ABDShared/.github/workflows/reusable-synth-release.yml@v1.3.0
    with:
      synth_repo: ${ctx.repoName}
      product_id: ${ctx.productId}
      version: \${{ github.event.inputs.version || github.ref_name }}
`;

  const readme = `# ${ctx.title}\n\n${ctx.subtitle} — C++20 Zero-JUCE (` + '`CLAP` / `VST3` / `AUv2` / `Standalone` / `WASM`' + `).\n\n## Paso 0 — SDKs y Bancos (\`WORKING FOLDER\`)\n\n1. En un clon limpio de \`ABDShared\`, poblar los 7 SDKs fijados:\n   \`\`\`bash\n   node ../ABDShared/Scripts/ci/bootstrap_ci_workspace.mjs --skip-workspace\n   \`\`\`\n2. Hidratar bancos si aplica (o verificar con \`--check\`):\n   \`\`\`bash\n   node ../ABDShared/Scripts/abd-tools.mjs banks:hydrate --product ${ctx.productId}\n   \`\`\`\n\n## Build\n\n` + '```bat\nbuild.bat\n```\n';
  const changelog = `# Changelog\n\n## [0.1.0] - 2026-12-25\n- Initial Thin-Shell Gold Tier-1 release generated via \`abd-tools synth:new\`.\n`;
  const handoff = `# Handoff — ${ctx.title}\n\n- **Archetype:** \`dedicated_synth\` (\`SynthFactory.cmake\` + \`AudioPatchMailbox\` + \`Tier1Gate\`)\n- **Contract:** \`ABDShared/Contracts/${ctx.parameterSpecId}.json\`\n`;
  const roadmap = `# Roadmap — ${ctx.title}\n\n- [x] Thin-Shell C++20 + WebUI + WASM + CI scaffold\n- [ ] Tune Voice Blueprint & generate \`Tests/fixtures/golden_audio.json\`\n`;

  return { wasmCmake, wasmBat, ciYml, releaseYml, readme, changelog, handoff, roadmap };
}
