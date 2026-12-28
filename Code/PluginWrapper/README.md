# PluginWrapper

- **Que es:** Host unificado C++20 JUCE-free que compila un `ISoundEngine` / `IPluginEngine` a CLAP, VST3, VST2, AUv2 y Standalone.
- **Que expone:** Target `ABDShared::PluginWrapper` / `abd-plugin-wrapper`, `ABDShared::WasmPluginBridgeHeaders`, `abd_add_synth_plugin()` y `abd_init_dry_project()`.
- **De que depende:** `SDKs/{clap,clap-wrapper,vst3sdk,libremidi,choc,miniaudio,vst2sdk}` y `Scripts/webui/embed_resources.py`.
