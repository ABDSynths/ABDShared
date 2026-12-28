# Packages/WebView2Bridge

- **Que es:** Scripts guard y autotests JS/MJS que verifican la direccion del puente WebView2 y el uso unico de `webView2UserDataFolder`.
- **Que expone:** `testing/webviewBridgeDirection.js`, `testing/runGuard.mjs`, `testing/webView2UserDataFolderGate.mjs`.
- **De que depende:** Node.js >= 20 (`node:fs`, `node:test`) y `Code/WebView2Bridge/WebView2UserDataFolder.h`.
