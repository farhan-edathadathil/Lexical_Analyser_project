/*

NAME : FARHAN E
ID   : 26018_199
DATE : 14/12/2026

============================================================================
Project Name : LEXICAL ANALYZER FOR C

Description  :
    This project implements a Lexical Analyzer in C that scans a C source
    file (.c) character by character, strips comments and whitespace, and
    classifies the source code into valid C tokens while tracking exact
    line numbers.

    In addition to tokenization, the analyzer validates lexical rules for
    numeric literals, escape sequences, string and character constants,
    identifiers, multi-line comments, and nested brackets using a stack.
    When a lexical error is encountered, it prints a color-coded error
    message with the offending lexeme and exact line number.

Supported Tokens :
    1. Preprocessor Directives :
        - Single-line directives (#include, #define, #ifndef, #endif, etc.)
        - Multi-line macros joined with backslash (\) line continuation

    2. Keywords (31 standard C keywords, case-sensitive) :
        - Storage/Type : auto, register, static, extern, const, volatile,
                         signed, unsigned, short, long, int, char, float,
                         double, void, struct, union, enum, typedef
        - Control Flow : if, else, for, while, do, switch, case, default,
                         break, continue, goto, return

    3. Identifiers :
        - Valid C identifiers starting with a letter or underscore
          (e.g., sum_all, for1, _, __tmp, sizeof_arr)
        - Structure member access splitting on '.' (e.g., n.val)

    4. Integer Constants :
        - Decimal     : 0, 10, 42U, 100L, 100UL, 100LU, 100LL, 100ULL, 100LLU
        - Octal       : 00, 075, 075UL, 075ULL
        - Hexadecimal : 0x0, 0x1F, 0XdeadBEEFU, 0xFFULL, 0x1e5
        - Binary      : 0b0, 0b1010, 0B1101UL

    5. Floating-Point Constants :
        - Standard & dot forms : 3.14f, 3.14F, 3.14L, 5., .867, 089.5
        - Scientific notation  : 1e5, 1E5, 089e2, 1.5e-3, .5E+2, 3.14e+1f,
                                 3.14e7f, 2.5e-1l
        - Hexadecimal floats   : 0x...p/P with signed/unsigned exponents

    6. Character Constants :
        - Plain characters : 'A', ' '
        - Standard escapes : '\a', '\b', '\f', '\n', '\r', '\t', '\v',
                             '\\', '\'', '\"', '\?'
        - Octal & Hex      : '\0', '\7', '\377', '\xA', '\x7F'

    7. String Literals :
        - Empty strings, embedded comment sequences ("http://...", "/ *...* /"),
          escaped quotes/backslashes ("C:\\Users\\test\\"), octal/hex escapes

    8. Operators :
        - Single-char : + - * / % = < > ~ & | ^ ! ? , . sizeof
        - Multi-char  : ++ -- == != <= >= && || << >> += -= *= /= %=
                        &= |= ^= -> <<= >>=
        - Greedy maximal-munch splitting for chained operators (a+++b -> ++, +)
        - Context-aware ':' (classified as Operator inside ternary ? :)

    9. Symbols / Punctuators :
        - Brackets & delimiters : { } ( ) [ ] ;
        - Non-ternary ':' (bit-fields, switch case/default, goto labels)
        - Variadic ellipsis     : ...

    10. Comments (Stripped with Line Tracking) :
        - Single-line (//) and multi-line (slash-star) comments

Error Detection :
    - Command-line & file errors : Missing/extra arguments, non-.c extension,
                                   unopenable file, empty file
    - Character constant errors  : Missing closing quote ('ab, '', 'a),
                                   unknown/invalid escapes ('\z, '\09),
                                   empty/out-of-range octal & hex escapes
    - String literal errors      : Unclosed string at newline/EOF, invalid
                                   or unknown escape sequences
    - Numeric literal errors     : Empty hex/binary prefix (0x, 0b), invalid
                                   hex/binary/octal digits (0x1G, 0b102, 089,
                                   075f), malformed floats (1.2.3, 1e2.5,
                                   1e2e3, 5f), missing exponent digits
                                   (1e+, 1.5e), invalid suffixes (100ULLL)
    - Identifier & char errors   : Identifier starting with digit (1num),
                                   illegal characters (@, $, #)
    - Bracket & comment errors   : Mismatched/unexpected/unclosed brackets,
                                   unclosed multi-line comment at EOF

Working Logic :
    1. Receives the target C source filename via command-line arguments.

    2. Validates argument count, verifies the ".c" file extension using
       validate_file(), and opens a non-empty file using file_open().

    3. Initializes Analyse_info with line_no = 1 and bracket stack top = -1.

    4. Calls analyse() to read the input stream character by character:
       - Captures '#' preprocessor directives at global scope (top == -1).
       - Detects single-line and multi-line comments, skips their body, and updates line_no.
       - Reads up to 3 consecutive operator characters and resolves 3-char,
         2-char, and 1-char operators using greedy maximal-munch matching.
       - Tracks '{', '(', '[' on a stack with line numbers and validates
         matching closing brackets '}', ')', ']'.
       - Scans string literals and character constants while validating
         standard, octal, and hexadecimal escape sequences.
       - Buffers identifier/numeric lexemes and invokes check_str() on
         delimiters to classify keywords, sizeof, numbers, symbols, or
         identifiers.

    5. At EOF, calls check_brackets() to report any unclosed opening brackets.

Output :
    Displays each recognized token in aligned key-value columns:

        <Token Category>  : <lexeme>

    On lexical errors, prints a formatted diagnostic with line number and
    terminates:

        [ERROR] Line-<no> : <lexeme> - <reason>

    Sample output:

    $ ./lexical.exe py.c
    Preprocess Dir    : #include <stdio.h>
    Keyword           : int
    Identifier        : main
    Symbol            : (
    Keyword           : void
    Symbol            : )
    Symbol            : {
    Keyword           : float
    Identifier        : f1
    Operator          : =
    Float Constant    : 3.14e+1f
    Symbol            : ;
    Keyword           : return
    Int Constant      : 0
    Symbol            : ;
    Symbol            : }

    $ ./lexical.exe test.c
    [ERROR] Line-15   : 0x - hex prefix with no digits
    [ERROR] Line-23   : 1e+ - exponent with no digits
    [ERROR] Line-43   : ) - Mismatched bracket

Data Structures :
    bracket :
        Stores an opening bracket character ('{', '(', '[') along with the
        source line number where it appeared.

    Analyse_info :
        Maintains the current source line number (line_no), a fixed-size
        bracket stack (stk[256]) with its top index (top), and the input
        file stream pointer (src_fptr).

    Tok_type / Status (enums) :
        Represent token classification results (e_keyword, e_operator,
        e_escape, e_oct, e_hex, e_invalid) and operation outcomes
        (e_success, e_failure).

============================================================================
*/
#include"analyse.h"

int main(int argc,char **argv)
{
    /*
    ============================================================================
    Function    : main
    Description : Entry point of the C Lexical Analyzer. Validates command-line
                  arguments, initializes analyzer state, opens the source file,
                  and starts lexical analysis.

    Logic       :
    1. Checks argc to ensure exactly one source filename argument is passed.
    2. Displays a command-line error and returns e_failure if arguments are
       missing or excessive.
    3. Initializes Analyse_info with line_no set to 1 and stack top set to -1.
    4. Calls validate_file() to verify the ".c" extension.
    5. Calls file_open() to open the file and confirm it is not empty.
    6. Calls analyse() to tokenize and validate the entire source file.

    Benefit     : Keeps startup validation cleanly separated from scanning logic
                  so invalid invocations fail immediately before file I/O.

    Parameters  :
        argc - Number of command-line arguments.
        argv - Array of command-line argument strings (argv[1] is the .c file).

    Return      : int
        e_failure - Invalid argument count.
        0         - Normal completion after lexical analysis.
    ============================================================================
    */
    if(argc < 2)
    {
        display_comerror("Not enough arguments");
        display_help();
        return e_failure;
    }
    else if(argc > 2)
    {
        display_comerror("More than enough arguments");
        display_help();
        return e_failure;
    }
    else if(strcmp(argv[1],"-h")==0)
    {
        display_help();
        return e_success;
    }
    Analyse_info analyse_info;
    analyse_info.line_no=1;
    analyse_info.top=-1;
    validate_file(argv[1]);
    file_open(&analyse_info,argv[1]);
    analyse(&analyse_info);
}