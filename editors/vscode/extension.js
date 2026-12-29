const vscode = require("vscode");
const path = require("path");
const { LanguageClient } = require("vscode-languageclient/node");

let client;

function activate(context) {
  const command = vscode.workspace
    .getConfiguration("joe")
    .get("lspPath", "joe-lsp");
  const serverOptions = {
    command,
    args: []
  };
  const clientOptions = {
    documentSelector: [{ scheme: "file", language: "joe" }],
    synchronize: {
      fileEvents: vscode.workspace.createFileSystemWatcher("**/*.joe")
    }
  };
  client = new LanguageClient(
    "joeLanguageServer",
    "Joe Language Server",
    serverOptions,
    clientOptions
  );
  context.subscriptions.push(client.start());
}

function deactivate() {
  return client ? client.stop() : undefined;
}

module.exports = { activate, deactivate };
