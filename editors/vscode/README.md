# Joe VS Code Extension

## Install for development

1. Build the language server from the repository root:

   ```sh
   make lsp
   ```

2. Install extension dependencies:

   ```sh
   cd editors/vscode
   npm install
   ```

3. In VS Code, open this `editors/vscode` folder and press `F5`.

4. Open the repository root in VS Code. The extension automatically uses
   `<workspace>/build/joe-lsp`. If the server is elsewhere, set `joe.lspPath`
   to its absolute path.

The extension provides `.joe` file association, syntax coloring, bracket
handling, diagnostics, completion, hover, go to definition, and document
symbols through the Joe LSP server.
