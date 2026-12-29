const vscode = require("vscode");
const fs = require("fs");
const path = require("path");
const { LanguageClient } = require("vscode-languageclient/node");

let client;

function activate(context) {
  const configuredCommand = vscode.workspace
    .getConfiguration("joe")
    .get("lspPath", "");
  const workspace = vscode.workspace.workspaceFolders
    ? vscode.workspace.workspaceFolders[0].uri.fsPath
    : undefined;
  const workspaceServer = workspace
    ? path.join(workspace, "build", "joe-lsp")
    : undefined;
  const command = configuredCommand ||
    (workspaceServer && fs.existsSync(workspaceServer)
      ? workspaceServer
      : "joe-lsp");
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
