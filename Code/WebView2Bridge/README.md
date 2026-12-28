# WebView2Bridge (Legacy C++)

- **Que es:** Adaptador legacy JUCE/WebView2 conservado unicamente para compatibilidad de hosts antiguos (deprecado por ADR-010 frente a `ChocWebViewHost`).
- **Que expone:** Target opt-in `ABDShared::WebView2Bridge` (`ABDSHARED_ENABLE_LEGACY_WEBVIEW2_BRIDGE=ON`).
- **De que depende:** `juce::juce_core` / `juce::juce_gui_extra` cuando se habilita.
