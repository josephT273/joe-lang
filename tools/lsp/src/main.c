#define _POSIX_C_SOURCE 200809L

#include "joe/compiler.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LSP_MAX_DOCUMENT 1048576

typedef struct {
    char uri[1024];
    char text[LSP_MAX_DOCUMENT];
    size_t length;
    int version;
} LspDocument;

static LspDocument document;

static bool valid_span(JoeSpan span) {
    return span.end > span.start && span.end <= document.length;
}

static bool same_name_text(JoeSpan left, JoeSpan right) {
    return valid_span(left) && valid_span(right) &&
        left.end - left.start == right.end - right.start &&
        memcmp(document.text + left.start, document.text + right.start,
               left.end - left.start) == 0;
}

static bool copy_document_span(JoeSpan span, char *output, size_t capacity) {
    if (!valid_span(span) || span.end - span.start + 1 > capacity) {
        return false;
    }
    size_t length = span.end - span.start;
    memcpy(output, document.text + span.start, length);
    output[length] = '\0';
    return true;
}

static void json_string(FILE *output, const char *text) {
    fputc('"', output);
    for (const char *cursor = text; *cursor != '\0'; ++cursor) {
        unsigned char c = (unsigned char)*cursor;
        if (c == '"' || c == '\\') {
            fputc('\\', output);
            fputc(c, output);
        } else if (c == '\n') {
            fputs("\\n", output);
        } else if (c == '\r') {
            fputs("\\r", output);
        } else if (c == '\t') {
            fputs("\\t", output);
        } else if (c < 0x20) {
            fprintf(output, "\\u%04x", c);
        } else {
            fputc(c, output);
        }
    }
    fputc('"', output);
}

static void send_message(const char *body) {
    printf("Content-Length: %zu\r\n\r\n%s", strlen(body), body);
    fflush(stdout);
}

static const char *json_value(const char *json, const char *key) {
    char needle[128];
    (void)snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char *position = strstr(json, needle);
    if (position == NULL) {
        return NULL;
    }
    position = strchr(position + strlen(needle), ':');
    return position == NULL ? NULL : position + 1;
}

static bool json_string_value(const char *json, const char *key, char *output,
                              size_t capacity) {
    const char *value = json_value(json, key);
    if (value == NULL) {
        return false;
    }
    while (isspace((unsigned char)*value) != 0) {
        ++value;
    }
    if (*value != '"') {
        return false;
    }
    ++value;
    size_t written = 0;
    while (*value != '\0' && *value != '"' && written + 1 < capacity) {
        if (*value == '\\' && value[1] != '\0') {
            ++value;
            output[written++] = *value == 'n' ? '\n' :
                *value == 'r' ? '\r' : *value == 't' ? '\t' : *value;
        } else {
            output[written++] = *value;
        }
        ++value;
    }
    output[written] = '\0';
    return *value == '"';
}

static int json_int_value(const char *json, const char *key, int fallback) {
    const char *value = json_value(json, key);
    if (value == NULL) {
        return fallback;
    }
    return (int)strtol(value, NULL, 10);
}

static void position_at(size_t offset, size_t *line, size_t *character) {
    *line = 0;
    *character = 0;
    size_t limit = offset < document.length ? offset : document.length;
    for (size_t i = 0; i < limit; ++i) {
        if (document.text[i] == '\n') {
            ++*line;
            *character = 0;
        } else {
            ++*character;
        }
    }
}

static size_t offset_at(size_t line, size_t character) {
    size_t current_line = 0;
    size_t current_character = 0;
    for (size_t i = 0; i < document.length; ++i) {
        if (current_line == line && current_character == character) {
            return i;
        }
        if (document.text[i] == '\n') {
            ++current_line;
            current_character = 0;
        } else {
            ++current_character;
        }
    }
    return document.length;
}

static void compile_document(JoeTokenArray *tokens, JoeAst *ast,
                             JoeDiagnosticBag *diagnostics) {
    JoeSource source = {document.uri, document.text, document.length};
    joe_diagnostics_init(diagnostics);
    joe_lex(&source, tokens, diagnostics);
    joe_ast_init(ast);
    joe_parse(&source, tokens, ast, diagnostics);
    if (diagnostics->count == 0) {
        joe_check(&source, ast, diagnostics);
    }
}

static void publish_diagnostics(const JoeDiagnosticBag *diagnostics) {
    char body[65536];
    FILE *stream = fmemopen(body, sizeof(body), "w");
    if (stream == NULL) {
        return;
    }
    fputs("{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\","
          "\"params\":{\"uri\":", stream);
    json_string(stream, document.uri);
    fputs(",\"diagnostics\":[", stream);
    for (size_t i = 0; i < diagnostics->count; ++i) {
        const JoeDiagnostic *diagnostic = &diagnostics->items[i];
        size_t start_line;
        size_t start_character;
        size_t end_line;
        size_t end_character;
        position_at(diagnostic->span.start, &start_line, &start_character);
        position_at(diagnostic->span.end, &end_line, &end_character);
        if (i != 0) {
            fputc(',', stream);
        }
        fprintf(stream, "{\"range\":{\"start\":{\"line\":%zu,\"character\":%zu},"
                "\"end\":{\"line\":%zu,\"character\":%zu}},\"severity\":%d,"
                "\"code\":", start_line, start_character, end_line,
                end_character, diagnostic->severity == JOE_DIAG_ERROR ? 1 : 2);
        json_string(stream, diagnostic->code);
        fputs(",\"source\":\"joe\",\"message\":", stream);
        json_string(stream, diagnostic->message);
        fputc('}', stream);
    }
    fputs("]}}", stream);
    fclose(stream);
    send_message(body);
}

static JoeAstId node_at_offset(const JoeAst *ast, size_t offset) {
    JoeAstId result = JOE_AST_NONE;
    for (JoeAstId id = 1; id <= ast->count; ++id) {
        JoeSpan span = ast->nodes[id - 1].span;
        JoeSpan name_span = ast->nodes[id - 1].name_span;
        if (((offset >= span.start && offset <= span.end &&
              ast->nodes[id - 1].kind == JOE_AST_NAME) ||
             (valid_span(name_span) && offset >= name_span.start &&
              offset <= name_span.end))) {
            result = id;
        }
    }
    return result;
}

static void send_completion(const JoeAst *ast, int id) {
    static const char *keywords[] = {
        "module", "import", "struct", "enum", "interface", "impl", "fn",
        "let", "mut", "const", "type", "if", "else", "while", "for",
        "in", "match", "return", "break", "continue", "unsafe"
    };
    static const char *types[] = {
        "bool", "char", "String", "str", "i8", "i16", "i32", "i64",
        "i128", "u8", "u16", "u32", "u64", "u128", "f32", "f64",
        "usize", "isize"
    };
    static const char *builtins[] = {"print", "println"};
    char body[32768];
    FILE *stream = fmemopen(body, sizeof(body), "w");
    if (stream == NULL) {
        return;
    }
    fprintf(stream, "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":"
            "{\"isIncomplete\":false,\"items\":[", id);
    bool first = true;
    for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); ++i) {
        if (!first) {
            fputc(',', stream);
        }
        first = false;
        fputs("{\"label\":", stream);
        json_string(stream, keywords[i]);
        fputs(",\"kind\":14}", stream);
    }
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); ++i) {
        if (!first) {
            fputc(',', stream);
        }
        first = false;
        fputs("{\"label\":", stream);
        json_string(stream, types[i]);
        fputs(",\"kind\":25}", stream);
    }
    for (size_t i = 0; i < sizeof(builtins) / sizeof(builtins[0]); ++i) {
        if (!first) {
            fputc(',', stream);
        }
        first = false;
        fputs("{\"label\":", stream);
        json_string(stream, builtins[i]);
        fputs(",\"kind\":3,\"detail\":\"Joe standard builtin\","
              "\"insertText\":", stream);
        json_string(stream, builtins[i]);
        fputs("}", stream);
    }
    for (JoeAstId id = 1; id <= ast->count; ++id) {
        JoeAstNode node = ast->nodes[id - 1];
        if (!valid_span(node.name_span)) {
            continue;
        }
        char name[128];
        size_t length = node.name_span.end - node.name_span.start;
        if (length >= sizeof(name)) {
            continue;
        }
        memcpy(name, document.text + node.name_span.start, length);
        name[length] = '\0';
        if (!first) {
            fputc(',', stream);
        }
        first = false;
        fputs("{\"label\":", stream);
        json_string(stream, name);
        fputs(",\"kind\":6}", stream);
    }
    fputs("]}}", stream);
    fclose(stream);
    send_message(body);
}

static void send_signature_help(int id) {
    char body[2048];
    (void)snprintf(body, sizeof(body),
        "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":{\"signatures\":["
        "{\"label\":\"println(value: String)\",\"documentation\":"
        "\"Print a string followed by a newline.\",\"parameters\":["
        "{\"label\":\"value: String\"}]},"
        "{\"label\":\"print(value: String)\",\"documentation\":"
        "\"Print a string without a newline.\",\"parameters\":["
        "{\"label\":\"value: String\"}]}],\"activeSignature\":0,"
        "\"activeParameter\":0}}", id);
    send_message(body);
}

static void send_definition(const JoeAst *ast, int id, const char *message) {
    const char *params = json_value(message, "params");
    size_t line = params == NULL ? 0 : (size_t)json_int_value(params, "line", 0);
    size_t character = params == NULL ? 0 :
        (size_t)json_int_value(params, "character", 0);
    JoeAstId reference = node_at_offset(ast, offset_at(line, character));
    char body[4096];
    if (reference == JOE_AST_NONE) {
        (void)snprintf(body, sizeof(body),
                       "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":null}", id);
        send_message(body);
        return;
    }
    JoeSpan reference_span = valid_span(ast->nodes[reference - 1].name_span) ?
        ast->nodes[reference - 1].name_span : ast->nodes[reference - 1].span;
    JoeAstId definition = JOE_AST_NONE;
    for (JoeAstId candidate = 1; candidate <= ast->count; ++candidate) {
        if (valid_span(ast->nodes[candidate - 1].name_span) &&
            same_name_text(reference_span,
                           ast->nodes[candidate - 1].name_span)) {
            definition = candidate;
            break;
        }
    }
    if (definition == JOE_AST_NONE) {
        (void)snprintf(body, sizeof(body),
                       "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":null}", id);
        send_message(body);
        return;
    }
    size_t start_line;
    size_t start_character;
    size_t end_line;
    size_t end_character;
    position_at(ast->nodes[definition - 1].name_span.start, &start_line,
                &start_character);
    position_at(ast->nodes[definition - 1].name_span.end, &end_line,
                &end_character);
    (void)reference_span;
    (void)snprintf(body, sizeof(body),
                   "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":{\"uri\":"
                   "%s,\"range\":{\"start\":{\"line\":%zu,\"character\":%zu},"
                   "\"end\":{\"line\":%zu,\"character\":%zu}}}}",
                   id, "\"\"", start_line, start_character, end_line,
                   end_character);
    /* The URI is escaped separately to keep the location JSON valid. */
    FILE *stream = fmemopen(body, sizeof(body), "w");
    if (stream == NULL) {
        return;
    }
    fprintf(stream, "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":{\"uri\":", id);
    json_string(stream, document.uri);
    fprintf(stream, ",\"range\":{\"start\":{\"line\":%zu,\"character\":%zu},"
            "\"end\":{\"line\":%zu,\"character\":%zu}}}}", start_line,
            start_character, end_line, end_character);
    fclose(stream);
    send_message(body);
}

static void send_symbols(const JoeAst *ast, int id) {
    char body[16384];
    FILE *stream = fmemopen(body, sizeof(body), "w");
    if (stream == NULL) {
        return;
    }
    fprintf(stream, "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":[", id);
    bool first = true;
    for (JoeAstId candidate = 1; candidate <= ast->count; ++candidate) {
        const JoeAstNode *node = &ast->nodes[candidate - 1];
        if (!valid_span(node->name_span)) {
            continue;
        }
        size_t start_line;
        size_t start_character;
        size_t end_line;
        size_t end_character;
        position_at(node->name_span.start, &start_line, &start_character);
        position_at(node->name_span.end, &end_line, &end_character);
        char name[128];
        if (!copy_document_span(node->name_span, name, sizeof(name))) {
            continue;
        }
        if (!first) {
            fputc(',', stream);
        }
        first = false;
        fprintf(stream, "{\"name\":");
        json_string(stream, name);
        fprintf(stream, ",\"kind\":%d,\"range\":{\"start\":{\"line\":%zu,"
                "\"character\":%zu},\"end\":{\"line\":%zu,\"character\":%zu}},"
                "\"selectionRange\":{\"start\":{\"line\":%zu,\"character\":%zu},"
                "\"end\":{\"line\":%zu,\"character\":%zu}}}", 12, start_line,
                start_character, end_line, end_character, start_line,
                start_character, end_line, end_character);
    }
    fputs("]}", stream);
    fclose(stream);
    send_message(body);
}

static void respond_hover(const JoeAst *ast, int id, const char *method) {
    size_t line = 0;
    size_t character = 0;
    const char *params = json_value(method, "params");
    if (params != NULL) {
        line = (size_t)json_int_value(params, "line", 0);
        character = (size_t)json_int_value(params, "character", 0);
    }
    size_t offset = offset_at(line, character);
    JoeAstId node = node_at_offset(ast, offset);
    char body[4096];
    if (node == JOE_AST_NONE) {
        (void)snprintf(body, sizeof(body),
                       "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":null}", id);
    } else {
        const JoeAstNode *ast_node = &ast->nodes[node - 1];
        char name[128];
        JoeSpan hover_span = valid_span(ast_node->name_span) ?
            ast_node->name_span : ast_node->span;
        size_t length = hover_span.end - hover_span.start;
        if (length >= sizeof(name)) {
            length = sizeof(name) - 1;
        }
        memcpy(name, document.text + hover_span.start, length);
        name[length] = '\0';
        (void)snprintf(body, sizeof(body),
                       "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":{\"contents\":"
                       "{\"kind\":\"markdown\",\"value\":\"**Joe symbol** `%s`\"}}}",
                       id, name);
    }
    send_message(body);
}

static void handle_message(const char *message) {
    char method[128];
    if (!json_string_value(message, "method", method, sizeof(method))) {
        return;
    }
    int id = json_int_value(message, "id", -1);
    if (strcmp(method, "initialize") == 0) {
        char response[1024];
        (void)snprintf(response, sizeof(response),
                       "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":"
                       "{\"capabilities\":{\"textDocumentSync\":{\"openClose\":true,"
                       "\"change\":1},"
                       "\"completionProvider\":{\"triggerCharacters\":[\".\",\":\"]},"
                       "\"signatureHelpProvider\":{\"triggerCharacters\":[\"(\",\",\"]},"
                       "\"hoverProvider\":true,"
                       "\"definitionProvider\":true,"
                       "\"documentSymbolProvider\":true}}}", id);
        send_message(response);
    } else if (strcmp(method, "shutdown") == 0) {
        char response[128];
        (void)snprintf(response, sizeof(response),
                       "{\"jsonrpc\":\"2.0\",\"id\":%d,\"result\":null}", id);
        send_message(response);
    } else if (strcmp(method, "exit") == 0) {
        exit(0);
    } else if (strcmp(method, "textDocument/didOpen") == 0) {
        const char *params = json_value(message, "params");
        if (params != NULL) {
            (void)json_string_value(params, "uri", document.uri,
                                    sizeof(document.uri));
            char text[LSP_MAX_DOCUMENT];
            if (json_string_value(params, "text", text, sizeof(text))) {
                document.length = strlen(text);
                memcpy(document.text, text, document.length + 1);
            }
            document.version = json_int_value(params, "version", 0);
        }
        JoeTokenArray tokens;
        JoeAst ast;
        JoeDiagnosticBag diagnostics;
        compile_document(&tokens, &ast, &diagnostics);
        publish_diagnostics(&diagnostics);
        joe_ast_free(&ast);
        joe_tokens_free(&tokens);
    } else if (strcmp(method, "textDocument/didChange") == 0) {
        const char *params = json_value(message, "params");
        if (params != NULL) {
            (void)json_string_value(params, "uri", document.uri,
                                    sizeof(document.uri));
            char text[LSP_MAX_DOCUMENT];
            if (json_string_value(params, "text", text, sizeof(text))) {
                document.length = strlen(text);
                memcpy(document.text, text, document.length + 1);
            }
            document.version = json_int_value(params, "version",
                                              document.version);
        }
        JoeTokenArray tokens;
        JoeAst ast;
        JoeDiagnosticBag diagnostics;
        compile_document(&tokens, &ast, &diagnostics);
        publish_diagnostics(&diagnostics);
        joe_ast_free(&ast);
        joe_tokens_free(&tokens);
    } else if (strcmp(method, "textDocument/didClose") == 0) {
        document.text[0] = '\0';
        document.length = 0;
        document.uri[0] = '\0';
    } else if (strcmp(method, "textDocument/definition") == 0) {
        JoeTokenArray tokens;
        JoeAst ast;
        JoeDiagnosticBag diagnostics;
        compile_document(&tokens, &ast, &diagnostics);
        send_definition(&ast, id, message);
        joe_ast_free(&ast);
        joe_tokens_free(&tokens);
    } else if (strcmp(method, "textDocument/documentSymbol") == 0) {
        JoeTokenArray tokens;
        JoeAst ast;
        JoeDiagnosticBag diagnostics;
        compile_document(&tokens, &ast, &diagnostics);
        send_symbols(&ast, id);
        joe_ast_free(&ast);
        joe_tokens_free(&tokens);
    } else if (strcmp(method, "textDocument/completion") == 0) {
        JoeTokenArray tokens;
        JoeAst ast;
        JoeDiagnosticBag diagnostics;
        compile_document(&tokens, &ast, &diagnostics);
        send_completion(&ast, id);
        joe_ast_free(&ast);
        joe_tokens_free(&tokens);
    } else if (strcmp(method, "textDocument/signatureHelp") == 0) {
        send_signature_help(id);
    } else if (strcmp(method, "textDocument/hover") == 0) {
        JoeTokenArray tokens;
        JoeAst ast;
        JoeDiagnosticBag diagnostics;
        compile_document(&tokens, &ast, &diagnostics);
        respond_hover(&ast, id, message);
        joe_ast_free(&ast);
        joe_tokens_free(&tokens);
    }
}

int main(void) {
    char header[256];
    while (fgets(header, sizeof(header), stdin) != NULL) {
        if (strncmp(header, "Content-Length:", 15) != 0) {
            continue;
        }
        size_t length = (size_t)strtoul(header + 15, NULL, 10);
        while (fgets(header, sizeof(header), stdin) != NULL &&
               strcmp(header, "\r\n") != 0 && strcmp(header, "\n") != 0) {
        }
        char *message = malloc(length + 1);
        if (message == NULL || fread(message, 1, length, stdin) != length) {
            free(message);
            return 1;
        }
        message[length] = '\0';
        handle_message(message);
        free(message);
    }
    return 0;
}
