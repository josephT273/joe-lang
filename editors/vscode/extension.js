const vscode = require("vscode");
const childProcess = require("child_process");
const fs = require("fs");
const path = require("path");
const { LanguageClient } = require("vscode-languageclient/node");

let client;
let output;

function shellQuote(value) {
  return `'${value.replace(/'/g, "'\\''")}'`;
}

function workspaceRoot() {
  return vscode.workspace.workspaceFolders
    ? vscode.workspace.workspaceFolders[0].uri.fsPath
    : undefined;
}

function compilerPath() {
  const configured = vscode.workspace.getConfiguration("joe")
    .get("compilerPath", "");
  if (configured) {
    return configured;
  }
  const root = workspaceRoot();
  const local = root ? path.join(root, "build", "joec") : undefined;
  return local && fs.existsSync(local) ? local : "joec";
}

function currentSource() {
  const editor = vscode.window.activeTextEditor;
  if (!editor || editor.document.languageId !== "joe") {
    vscode.window.showErrorMessage("Open a Joe source file first.");
    return undefined;
  }
  return editor.document.uri.fsPath;
}

function outputPath(source) {
  const root = workspaceRoot();
  if (!root) {
    return undefined;
  }
  const outputDirectory = path.join(root, "build");
  fs.mkdirSync(outputDirectory, { recursive: true });
  return path.join(outputDirectory, path.basename(source, path.extname(source)));
}

function buildSource(source) {
  const outputPathname = outputPath(source);
  if (!outputPathname) {
    return Promise.reject(new Error("Open a Joe workspace first."));
  }
  const compiler = compilerPath();
  if (!fs.existsSync(compiler) && compiler === compilerPath()) {
    output.appendLine(`Using compiler from PATH: ${compiler}`);
  }
  output.appendLine(`Building ${source}`);
  return new Promise((resolve, reject) => {
    childProcess.execFile(
      compiler,
      ["--build", "-o", outputPathname, source],
      (error, stdout, stderr) => {
        if (stdout) output.append(stdout);
        if (stderr) output.append(stderr);
        if (error) {
          reject(error);
        } else {
          resolve(outputPathname);
        }
      }
    );
  });
}

async function buildCommand() {
  const source = currentSource();
  if (!source) return;
  try {
    await buildSource(source);
    vscode.window.showInformationMessage("Joe build succeeded.");
  } catch (error) {
    vscode.window.showErrorMessage(`Joe build failed: ${error.message}`);
  }
}

async function checkCommand() {
  const source = currentSource();
  if (!source) return;
  output.appendLine(`Checking ${source}`);
  try {
    await new Promise((resolve, reject) => {
      childProcess.execFile(compilerPath(), [source], (error, stdout, stderr) => {
        if (stdout) output.append(stdout);
        if (stderr) output.append(stderr);
        if (error) reject(error);
        else resolve();
      });
    });
    vscode.window.showInformationMessage("Joe check succeeded.");
  } catch (error) {
    vscode.window.showErrorMessage(`Joe check failed: ${error.message}`);
  }
}

async function runCommand(debug) {
  const source = currentSource();
  if (!source) return;
  try {
    const executable = await buildSource(source);
    const terminal = vscode.window.createTerminal("Joe Debug");
    terminal.show();
    terminal.sendText(debug
      ? `gdb --args ${shellQuote(executable)}`
      : shellQuote(executable));
  } catch (error) {
    vscode.window.showErrorMessage(
      `Joe ${debug ? "debug" : "run"} failed: ${error.message}`
    );
  }
}

function activate(context) {
  output = vscode.window.createOutputChannel("Joe");
  context.subscriptions.push(output);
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
  context.subscriptions.push(
    vscode.commands.registerCommand("joe.build", buildCommand),
    vscode.commands.registerCommand("joe.check", checkCommand),
    vscode.commands.registerCommand("joe.run", () => runCommand(false)),
    vscode.commands.registerCommand("joe.debug", () => runCommand(true))
  );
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
