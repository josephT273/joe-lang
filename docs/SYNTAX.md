# Joe Syntax and Grammar

**Status:** Proposed v0.1 grammar

The grammar below is an implementation-oriented core grammar. It is written in
EBNF; lexical details such as Unicode identifiers and escape validation are
specified separately by the lexer design.

## Lexical conventions

Joe uses UTF-8 source text, line comments beginning with `//`, and nested block
comments `/* ... */`. Identifiers are ASCII in v0.1 (`[A-Za-z_][A-Za-z0-9_]*`).
Keywords cannot be used as identifiers. Whitespace separates tokens but is not
otherwise significant.

Literals include decimal integers, floating-point values, `true`, `false`,
character literals, and UTF-8 string literals. Strings are immutable values.
Double-quoted strings may contain `{expression}` interpolation; `{{` and `}}`
represent literal braces. Interpolation is formatting syntax, not arbitrary
code execution, and its accepted values must implement the formatting contract.

## Core grammar

```ebnf
source          = module_decl, { import_decl }, { declaration }, eof ;
module_decl     = "module", path, terminator ;
import_decl     = "import", path, [ "as", identifier ], terminator ;
terminator      = ";" | implicit_line_terminator ;

declaration     = struct_decl | enum_decl | interface_decl | impl_decl
                | fn_decl | const_decl | type_decl ;
struct_decl     = "struct", identifier, [ type_params ], "{", { field }, "}" ;
field           = identifier, ":", type, [ "," ] ;
enum_decl       = "enum", identifier, [ type_params ], "{", { variant }, "}" ;
variant         = identifier, [ "(", [ type_list ], ")" ]
                | identifier, "{", { field }, "}" ;
interface_decl  = "interface", identifier, [ type_params ], "{", { fn_sig }, "}" ;
impl_decl       = "impl", [ type_params ], type, [ "for", type ], "{",
                  { declaration }, "}" ;
fn_decl         = "fn", identifier, [ type_params ], "(", [ params ], ")",
                  [ "->", type ], block ;
fn_sig          = "fn", identifier, "(", [ params ], ")", [ "->", type ],
                  terminator ;
const_decl      = "const", identifier, ":", type, "=", expression, terminator ;
type_decl       = "type", identifier, [ type_params ], "=", type, terminator ;

block           = "{", { statement }, [ expression ], "}" ;
statement       = let_stmt | return_stmt | "break", terminator
                | "continue", terminator | expression, [ ";" ] ;
let_stmt        = "let", [ "mut" ], pattern, [ ":", type ], "=", expression,
                  terminator ;
return_stmt     = "return", [ expression ], terminator ;

expression      = assignment ;
assignment      = logic_or, [ assign_op, assignment ] ;
logic_or        = logic_and, { "||", logic_and } ;
logic_and       = equality, { "&&", equality } ;
equality        = comparison, { ("==" | "!="), comparison } ;
comparison      = additive, { ("<" | "<=" | ">" | ">="), additive } ;
additive        = multiplicative, { ("+" | "-"), multiplicative } ;
multiplicative  = unary, { ("*" | "/" | "%"), unary } ;
unary           = ("!" | "-" | "&" | "&" "mut" | "*" ), unary
                | postfix ;
postfix         = primary, { call | field_access | index } ;
call            = "(", [ arguments ], ")" ;
field_access    = ".", identifier ;
index           = "[", expression, "]" ;
primary         = literal | identifier | constructor | closure | block
                | "if", expression, block, [ "else", (block | "if", expression) ]
                | "match", expression, "{", { match_arm }, "}" ;
constructor     = identifier, "{", [ fields_init ], "}" ;
closure         = "|", [ params ], "|", expression ;
match_arm       = pattern, "=>", expression, [ "," ] ;
pattern         = identifier | "_" | literal | path
                | path, "(", [ patterns ], ")" | "{", [ fields_pattern ], "}" ;
type            = path | "&", [ "mut" ], type | "*", type
                | "[", type, "]" | "[", type, ";", integer, "]"
                | "fn", "(", [ type_list ], ")", "->", type
                | identifier, [ "<", type_list, ">" ] ;
```

For v0.1, an implicit line terminator is recognized at declaration and
statement boundaries. Newlines are not semantically significant inside
parentheses, brackets, or braces. A semicolon may always be used where a
terminator is accepted. The lexer retains source offsets for diagnostics but
does not expose newline tokens to later semantic phases.

## Deliberate syntax choices

- `let` is immutable by default; `let mut` opts into mutation.
- `&T` and `&mut T` distinguish shared and exclusive borrows.
- `*T` is a raw pointer type; dereference requires `unsafe`.
- Generic arguments use `<...>`; comparison parsing must use token context to
  disambiguate `x < y` from generic syntax.
- `if`, `match`, and blocks are expressions, but a statement can ignore a
  non-unit result explicitly.
- `class` is deferred. v0.1 uses composition, structs, interfaces, and methods.

Parser implementation should use recursive descent or Pratt parsing for
expressions. The grammar must be converted to parser tests before Phase 1.

