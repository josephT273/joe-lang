#include "joe/compiler.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static JoeSource source(const char *text) {
    return (JoeSource){"test.joe", text, strlen(text)};
}

static void test_lexer_keywords_and_comments(void) {
    JoeSource input = source("module main /* nested /* comment */ ok */ fn main() {}");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(tokens.count == 9);
    assert(tokens.items[0].kind == JOE_TOK_MODULE);
    assert(tokens.items[1].kind == JOE_TOK_IDENTIFIER);
    assert(tokens.items[2].kind == JOE_TOK_FN);
    assert(tokens.items[8].kind == JOE_TOK_EOF);
    joe_tokens_free(&tokens);
}

static void test_lexer_reports_invalid_character(void) {
    JoeSource input = source("module @");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    assert(!joe_lex(&input, &tokens, &diagnostics));
    assert(diagnostics.count == 1);
    assert(strcmp(diagnostics.items[0].code, "JOE1000") == 0);
    joe_tokens_free(&tokens);
}

static void test_parser_builds_declaration_tree(void) {
    JoeSource input = source(
        "module main\n"
        "import std.io\n"
        "struct User { name: String, age: u32 }\n"
        "fn main() -> i32 { let value: i32 = 1 + 2; return value; }\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(ast.root != JOE_AST_NONE);
    assert(ast.count >= 10);
    assert(ast.nodes[ast.root - 1].first_child != JOE_AST_NONE);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_parser_recovers_from_missing_field_comma(void) {
    JoeSource input = source("module main\nstruct Bad { first: i32 second: i32 }\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    (void)joe_lex(&input, &tokens, &diagnostics);
    (void)joe_parse(&input, &tokens, &ast, &diagnostics);
    assert(diagnostics.count > 0);
    assert(strcmp(diagnostics.items[0].code, "JOE2003") == 0);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_parser_accepts_advanced_declarations_and_expressions(void) {
    JoeSource input = source(
        "module advanced\n"
        "type Number = i32\n"
        "const ANSWER: i32 = 42\n"
        "enum Maybe<T> { None, Some(T), Named { value: T } }\n"
        "interface Display { fn show(value: i32) -> String; }\n"
        "impl Display for Number { fn show(value: i32) -> String { return \"n\" } }\n"
        "fn main() -> i32 {\n"
        "    let make = |value: i32| value + 1\n"
        "    let point: Point = Point { x: 1, y: 2 }\n"
        "    if true { return make(1) } else { return 0 }\n"
        "    match ANSWER { 42 => 1, _ => 0 }\n"
        "}\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(ast.count > 20);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_ast_preserves_operator_tokens(void) {
    JoeSource input = source("module main\nfn main() { let value = 1 + 2 }\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    bool found_plus = false;
    for (size_t i = 0; i < ast.count; ++i) {
        if (ast.nodes[i].kind == JOE_AST_BINARY) {
            found_plus = ast.nodes[i].token_kind == JOE_TOK_PLUS;
        }
    }
    assert(found_plus);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

#ifdef JOE_TEST_MAIN
int main(void) {
    test_lexer_keywords_and_comments();
    test_lexer_reports_invalid_character();
    test_parser_builds_declaration_tree();
    test_parser_recovers_from_missing_field_comma();
    test_parser_accepts_advanced_declarations_and_expressions();
    test_ast_preserves_operator_tokens();
    puts("joe foundation tests: ok");
    return 0;
}
#endif
