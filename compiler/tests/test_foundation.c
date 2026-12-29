#include "joe/compiler.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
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

static void test_lexer_validates_literals(void) {
    JoeSource input = source("0xff 0b1010 1_000 'x' \"ok\\n\" \"bad\\q\"");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    (void)joe_lex(&input, &tokens, &diagnostics);
    assert(diagnostics.count == 1);
    assert(strcmp(diagnostics.items[0].code, "JOE1004") == 0);
    assert(tokens.items[0].kind == JOE_TOK_INTEGER);
    assert(tokens.items[1].kind == JOE_TOK_INTEGER);
    assert(tokens.items[2].kind == JOE_TOK_INTEGER);
    joe_tokens_free(&tokens);
}

static void test_lexer_rejects_invalid_utf8(void) {
    const char bytes[] = {'m', 'o', 'd', 'u', 'l', 'e', ' ', (char)0xff};
    JoeSource input = {"invalid-utf8.joe", bytes, sizeof(bytes)};
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    assert(!joe_lex(&input, &tokens, &diagnostics));
    assert(diagnostics.count > 0);
    assert(strcmp(diagnostics.items[0].code, "JOE1005") == 0);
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

static void test_parser_accepts_loops_and_unsafe(void) {
    JoeSource input = source(
        "module loops\n"
        "unsafe fn raw() { unsafe { break } }\n"
        "fn main() {\n"
        "    while true { break }\n"
        "    for item in items { continue }\n"
        "}\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    bool found_while = false;
    bool found_for = false;
    bool found_unsafe = false;
    for (size_t i = 0; i < ast.count; ++i) {
        found_while |= ast.nodes[i].kind == JOE_AST_WHILE;
        found_for |= ast.nodes[i].kind == JOE_AST_FOR;
        found_unsafe |= ast.nodes[i].kind == JOE_AST_UNSAFE;
    }
    assert(found_while && found_for && found_unsafe);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_checks_basic_program(void) {
    JoeSource input = source(
        "module typed\n"
        "fn add(left: i32, right: i32) -> i32 { return left + right }\n"
        "fn main() -> i32 { let value: i32 = add(1, 2); return value }\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(joe_check(&input, &ast, &diagnostics));
    bool found_typed_binary = false;
    for (size_t i = 0; i < ast.count; ++i) {
        if (ast.nodes[i].kind == JOE_AST_BINARY &&
            ast.nodes[i].inferred_type == JOE_TYPE_INT) {
            found_typed_binary = true;
        }
    }
    assert(found_typed_binary);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_reports_basic_errors(void) {
    JoeSource input = source(
        "module typed\n"
        "fn main() -> i32 { let value: bool = 1; return missing }\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(!joe_check(&input, &ast, &diagnostics));
    bool found_binding_error = false;
    bool found_name_error = false;
    for (size_t i = 0; i < diagnostics.count; ++i) {
        found_binding_error |=
            strcmp(diagnostics.items[i].code, "JOE3014") == 0;
        found_name_error |= strcmp(diagnostics.items[i].code, "JOE3002") == 0;
    }
    assert(found_binding_error && found_name_error);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_checks_call_and_constant_types(void) {
    JoeSource input = source(
        "module typed\n"
        "const ANSWER: bool = 1\n"
        "fn add(value: i32) -> i32 { return value }\n"
        "fn main() -> i32 { return add(true) }\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(!joe_check(&input, &ast, &diagnostics));
    bool found_constant_error = false;
    bool found_argument_error = false;
    for (size_t i = 0; i < diagnostics.count; ++i) {
        found_constant_error |=
            strcmp(diagnostics.items[i].code, "JOE3014") == 0;
        found_argument_error |=
            strcmp(diagnostics.items[i].code, "JOE3017") == 0;
    }
    assert(found_constant_error && found_argument_error);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_requires_one_module(void) {
    JoeSource input = source("fn main() {}\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(!joe_check(&input, &ast, &diagnostics));
    assert(strcmp(diagnostics.items[0].code, "JOE3020") == 0);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_checks_struct_constructors(void) {
    JoeSource input = source(
        "module records\n"
        "struct Point { x: i32, y: bool }\n"
        "fn main() -> Point { return Point { x: true, y: 1 } }\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(!joe_check(&input, &ast, &diagnostics));
    bool found_field_error = false;
    for (size_t i = 0; i < diagnostics.count; ++i) {
        found_field_error |= strcmp(diagnostics.items[i].code, "JOE3025") == 0;
    }
    assert(found_field_error);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_checks_integer_literal_range(void) {
    JoeSource input = source(
        "module numbers\n"
        "fn main() -> i32 { let value: i32 = 2147483648; return value }\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(!joe_check(&input, &ast, &diagnostics));
    bool found_range_error = false;
    for (size_t i = 0; i < diagnostics.count; ++i) {
        found_range_error |= strcmp(diagnostics.items[i].code, "JOE3026") == 0;
    }
    assert(found_range_error);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_checks_single_file_imports(void) {
    JoeSource input = source(
        "module imports\n"
        "import app.other\n"
        "import app.other\n"
        "fn main() {}\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(!joe_check(&input, &ast, &diagnostics));
    bool found_unresolved = false;
    bool found_duplicate = false;
    for (size_t i = 0; i < diagnostics.count; ++i) {
        found_unresolved |= strcmp(diagnostics.items[i].code, "JOE3027") == 0;
        found_duplicate |= strcmp(diagnostics.items[i].code, "JOE3028") == 0;
    }
    assert(found_unresolved && found_duplicate);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_ir_rejects_control_outside_loop(void) {
    JoeSource input = source("module control\nfn main() -> i32 { break }\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    JoeIrModule *module = malloc(sizeof(*module));
    assert(module != NULL);
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(joe_check(&input, &ast, &diagnostics));
    assert(!joe_ir_build(&input, &ast, module, &diagnostics));
    bool found_loop_error = false;
    for (size_t i = 0; i < diagnostics.count; ++i) {
        found_loop_error |= strcmp(diagnostics.items[i].code, "JOE4013") == 0;
    }
    assert(found_loop_error);
    free(module);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_enforces_mutable_bindings(void) {
    JoeSource input = source(
        "module mutability\n"
        "fn main() -> i32 {\n"
        "    let value: i32 = 1\n"
        "    value = 2\n"
        "    let mut other: i32 = 1\n"
        "    other = 2\n"
        "    return other\n"
        "}\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(!joe_check(&input, &ast, &diagnostics));
    bool found_immutable_error = false;
    for (size_t i = 0; i < diagnostics.count; ++i) {
        found_immutable_error |=
            strcmp(diagnostics.items[i].code, "JOE3030") == 0;
    }
    assert(found_immutable_error);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_rejects_use_after_move(void) {
    JoeSource input = source(
        "module ownership\n"
        "fn main() -> String {\n"
        "    let first: String = \"joe\"\n"
        "    let second: String = first\n"
        "    return first\n"
        "}\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(!joe_check(&input, &ast, &diagnostics));
    bool found_move_error = false;
    for (size_t i = 0; i < diagnostics.count; ++i) {
        found_move_error |= strcmp(diagnostics.items[i].code, "JOE5001") == 0;
    }
    assert(found_move_error);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

static void test_sema_checks_basic_borrows(void) {
    JoeSource input = source(
        "module borrowing\n"
        "fn main() -> i32 {\n"
        "    let mut value: i32 = 1\n"
        "    let first = &value\n"
        "    let second = &value\n"
        "    value = 2\n"
        "    return value\n"
        "}\n");
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    JoeAst ast;
    joe_ast_init(&ast);
    assert(joe_lex(&input, &tokens, &diagnostics));
    assert(joe_parse(&input, &tokens, &ast, &diagnostics));
    assert(!joe_check(&input, &ast, &diagnostics));
    bool found_borrow_error = false;
    for (size_t i = 0; i < diagnostics.count; ++i) {
        found_borrow_error |= strcmp(diagnostics.items[i].code, "JOE5005") == 0;
    }
    assert(found_borrow_error);
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
}

#ifdef JOE_TEST_MAIN
int main(void) {
    test_lexer_keywords_and_comments();
    test_lexer_reports_invalid_character();
    test_lexer_validates_literals();
    test_lexer_rejects_invalid_utf8();
    test_parser_builds_declaration_tree();
    test_parser_recovers_from_missing_field_comma();
    test_parser_accepts_advanced_declarations_and_expressions();
    test_ast_preserves_operator_tokens();
    test_parser_accepts_loops_and_unsafe();
    test_sema_checks_basic_program();
    test_sema_reports_basic_errors();
    test_sema_checks_call_and_constant_types();
    test_sema_requires_one_module();
    test_sema_checks_struct_constructors();
    test_sema_checks_integer_literal_range();
    test_sema_checks_single_file_imports();
    test_ir_rejects_control_outside_loop();
    test_sema_enforces_mutable_bindings();
    test_sema_rejects_use_after_move();
    test_sema_checks_basic_borrows();
    puts("joe foundation tests: ok");
    return 0;
}
#endif
