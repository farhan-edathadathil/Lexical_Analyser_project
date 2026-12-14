#include "analyse.h"

char *kwords[] = {
    "const", "volatile", "extern", "auto", "register",
    "static", "signed", "unsigned", "short", "long",
    "double", "char", "int", "float", "struct",
    "union", "enum", "void", "typedef","goto", 
    "return", "continue", "break",
    "if", "else", "for", "while", "do",
    "switch", "case", "default", NULL
};

char operators[] = { '/', '+', '*', '-', '%', '=', '<', '>', '~', '&', '|', '^','!','?','\0'};

char *multi_ops[] = {"<<=", ">>=","++", "--","==", "!=", "<=", ">=","&&", 
    "||","<<", ">>","+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=","->" ,NULL};

char *esc_sqnc="abfnrtv\\'\"?";

char *suffix[]={"L","ULL","UL","U","LU","LLU","LL",NULL};

Status validate_file(char *file)
{
    /*
    ============================================================================
    Function    : validate_file
    Description : Verifies that the supplied input filename has a valid ".c"
                  file extension.

    Logic       :
    1. Searches for the last occurrence of '.' in the filename using strrchr().
    2. If no extension exists or strcasecmp(extn, ".c") is non-zero, prints
       an "Invalid file name" error via display_comerror() and exits with
       e_failure.
    3. Otherwise returns e_success.

    Benefit     : Prevents the lexer from attempting to tokenize non-C files or
                  malformed filenames.

    Parameters  :
        file - Input filename string passed from command-line arguments.

    Return      : Status
        e_success - Filename ends with a valid ".c" extension.
    ============================================================================
    */
    char *extn=strrchr(file,'.');
    if(extn == NULL || (strcasecmp(extn,".c") != 0))
    {
        display_comerror("Invalid file name");
        exit(e_failure);
    }
    return e_success;
}

Status file_open(Analyse_info *analyse_info,char *file_name)
{
    /*
    ============================================================================
    Function    : file_open
    Description : Opens the C source file in read mode and verifies that the
                  file is accessible and non-empty.

    Logic       :
    1. Opens file_name in read mode ("r") and stores the pointer in
       analyse_info->src_fptr.
    2. If fopen() returns NULL, reports "file could'nt open" and exits with
       e_failure.
    3. Seeks to SEEK_END and checks ftell() to verify the file size is non-zero.
    4. If the file size is 0, reports "file is empty" and exits with e_failure.
    5. Rewinds the file pointer back to the start and returns e_success.

    Benefit     : Guarantees a valid, readable, non-empty stream before the main
                  tokenization loop begins.

    Parameters  :
        analyse_info - Pointer to the analyzer state structure storing src_fptr.
        file_name    - Path to the C source file to open.

    Return      : Status
        e_success - File opened successfully and contains data.
    ============================================================================
    */
    analyse_info->src_fptr=fopen(file_name,"r");
    if(analyse_info->src_fptr==NULL)
    {
        display_comerror("file could'nt open");
        exit(e_failure);
    }
    fseek(analyse_info->src_fptr,0,SEEK_END);
    if(ftell(analyse_info->src_fptr)==0)
    {
        display_comerror("file is empty");
        exit(e_failure);
    }
    rewind(analyse_info->src_fptr);
    return e_success;
}

Status analyse(Analyse_info *analyse_info)
{
    /*
    ============================================================================
    Function    : analyse
    Description : Core lexical scanner that reads the input C file character by
                  character, strips comments and whitespace, tracks brackets and
                  line numbers, and dispatches tokens for classification.

    Logic       :
    1. Reads characters from src_fptr until EOF using fgetc().
    2. Preprocessor directives: When '#' appears at global scope (top == -1),
       reads through the line (supporting '\' multi-line continuations) and
       prints the directive while updating line_no.
    3. Operators & comments: When match_op() succeeds, flushes any buffered
       lexeme via check_str(), tracks '?' via ternary_flag, and reads up to 2
       additional operator characters.
       - Handles multi-line block comments (error on EOF) and single-line comments
         comments while keeping line_no accurate.
       - Matches 3-char/2-char operators via match_multi_op(), falling back to
         a greedy 2-char to 1-char scan for chained operators (e.g., a+++b).
    4. Brackets: Pushes '{', '(', '[' onto stk[] with their line numbers; pops
       and validates '}', ')', ']' using is_match(), reporting unexpected or
       mismatched brackets on failure.
    5. Delimiters & colons: Flushes buffered tokens on ';', ':', ',', and
       whitespace (' ', '\t', '\r'); classifies ':' as Operator when
       ternary_flag is active, otherwise as Symbol.
    6. String literals: Reads between double quotes, validating standard,
       octal, and hex escape sequences, and rejects unclosed strings at '\n'
       or EOF.
    7. Character constants: Reads single-quoted literals, validating escapes,
       octal range (<= 377), hex range (<= 1FF), and closing quotes.
    8. Accumulates all other characters in str[] for classification at the next
       delimiter, and calls check_brackets() at EOF to catch unclosed brackets.

    Benefit     : Performs single-pass lexical scanning with accurate line
                  tracking, greedy operator resolution, and immediate error
                  reporting.

    Parameters  :
        analyse_info - Pointer to Analyse_info holding the open file pointer,
                       line counter, and bracket stack.

    Return      : Status
        e_success - Entire source file was tokenized with no lexical errors.
    ============================================================================
    */
    char str[256];
    int limit=0,ternary_flag=0;
    char ch;
    while((ch = fgetc(analyse_info->src_fptr)) != EOF)
    {
        top:
        if(ch=='#' && analyse_info->top==-1)
        {
            str[limit++]=ch;
            printf("%-17s : ","Preprocess Dir");
            while ((ch = fgetc(analyse_info->src_fptr)) != EOF)
            {
                if(ch == '\n' && str[limit-1] != '\\')
                {
                    (analyse_info->line_no)++;
                    break;
                }
                else if(ch == '\n' && str[limit-1] == '\\')
                {
                    (analyse_info->line_no)++;
                    str[limit++]=' ';
                    if(limit>=255)
                    {
                        str[limit]='\0';
                        printf("%s",str);
                        limit=0;
                    }
                    continue;
                }
                if(limit>=255)
                {
                    str[limit]='\0';
                    printf("%s",str);
                    limit=0;
                }
                str[limit++]=ch;
            }
            str[limit]='\0';
            printf("%s\n",str);
            limit=0;
        }
        else
        {
            int i;
            if(match_op(ch)==e_operator)
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                {
                    limit=0;
                    goto top;
                }
                if(ch=='?')
                    ternary_flag=1;
                str[limit++]=ch;
                for(i=0;i<2;i++)
                {
                    ch=fgetc(analyse_info->src_fptr);
                    if(match_op(ch)==e_invalid)
                        break;
                    str[limit++]=ch;

                }
                str[limit]='\0';
                if(str[0]=='/' && str[1] =='*')
                {
                    if(ch=='\n')
                            (analyse_info->line_no)++;
                    while ((ch = fgetc(analyse_info->src_fptr)) != EOF)
                    {
                        if(ch=='\n')
                            (analyse_info->line_no)++;
                        if(ch == '/' && str[limit-1] == '*')
                        {
                            break;
                        }
                        str[limit++]=ch;
                    }
                    if(ch==EOF)
                    {
                        str[0]='\0';

                        display_error("unclosed multi-line comment at EOF",str,analyse_info->line_no);
                        exit(e_failure);
                    }
                    limit=0;
                    continue;
                }
                if(str[0]=='/' && str[1] =='/')
                {
                    while ((ch = fgetc(analyse_info->src_fptr)) != EOF)
                    {
                        if(ch=='\n')
                        {
                            (analyse_info->line_no)++;
                            break;
                        }
                        str[limit++]=ch;
                    }
                    limit=0;
                    continue;
                }
                if(i==0)
                {
                    display_str("Operator",str);
                    limit=0;
                }
                else
                {
                    if(match_multi_op(str)==e_operator)
                    {
                        display_str("Operator",str);
                        limit=0;
                    }
                    else
                    {
                        int j = 0;
                        while (str[j] != '\0')
                        {
                            if (str[j + 1] != '\0')
                            {
                                char two[3] = { str[j], str[j + 1], '\0' };
                                if (match_multi_op(two) == e_operator)
                                {
                                    display_str("Operator", two);
                                    j += 2;
                                    continue;
                                }
                            }
                            display_ch("Operator", str[j]);
                            j++;
                        }
                        limit = 0;
                    }
                }
                if(i==2)
                    continue;
            }
            if(ch == '{' || ch == '(' || ch == '[')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                {
                    limit=0;
                    goto top;
                }
                display_ch("Symbol",ch);
                if(analyse_info->top<256)
                {
                    (analyse_info->top)++;
                    analyse_info->stk[(analyse_info->top)].ch=ch;
                    analyse_info->stk[(analyse_info->top)].line_no=analyse_info->line_no;
                }
            }
            else if(ch == '}' || ch == ')' || ch == ']')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                {
                    limit=0;
                    goto top;
                }
                str[limit++]=ch;
                str[limit]='\0';
                if(analyse_info->top == -1)
                {
                    display_error("Unexpected closing bracket",str,analyse_info->line_no);
                    exit(e_failure);
                }
                if(is_match(analyse_info->stk[analyse_info->top].ch,ch)==0)
                {
                    if(analyse_info->stk[analyse_info->top].line_no==analyse_info->line_no)
                        display_error("Mismatched bracket",str,analyse_info->line_no);
                    else
                    {
                        if(analyse_info->stk[analyse_info->top].ch=='{')
                            display_error("Expected","}",analyse_info->stk[analyse_info->top].line_no);
                        else if(analyse_info->stk[analyse_info->top].ch=='(')
                            display_error("Expected",")",analyse_info->stk[analyse_info->top].line_no);
                        else if(analyse_info->stk[analyse_info->top].ch=='[')
                            display_error("Expected","]",analyse_info->stk[analyse_info->top].line_no);
                    }
                    exit(e_failure);
                }
                display_ch("Symbol",ch);
                limit=0;
                (analyse_info->top)--;
            }
            else if(ch == ';')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                {
                    limit=0;
                    goto top;
                }
                display_ch("Symbol",ch);
                limit=0;
            }
            else if(ch == ':')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                {
                    limit=0;
                    goto top;
                }
                if(ternary_flag==1)
                {
                    display_ch("Operator",ch);
                    ternary_flag=0;
                }
                else
                    display_ch("Symbol",ch);
            }
            else if(ch == '"')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                {
                    limit=0;
                    goto top;
                }
                str[limit++]=ch;
                while((ch=fgetc(analyse_info->src_fptr)) != '"')
                {
                    if(ch==92 && str[limit-1]!='*')
                    {
                        str[limit++]=ch;
                        ch=fgetc(analyse_info->src_fptr);
                        str[limit++]=ch;
                        int ret=match_esp(ch);
                        if(ret==e_escape)
                            continue;
                        else if(ret==e_oct)
                            continue;
                        else if(ret==e_hex)
                        {
                            ch=fgetc(analyse_info->src_fptr);
                            str[limit++]=ch;
                            if(!((ch>='0' && ch<='9') || (ch>='a' && ch<='f') || (ch>='A' && ch<='F')))
                            {
                                str[limit]='\0';
                                display_error("Invalid escape sequence",str,analyse_info->line_no);
                                exit(e_failure);
                            }
                            continue;
                        }
                        else
                        {
                            str[limit]='\0';
                            display_error("Unknown escape sequence",str,analyse_info->line_no);
                            exit(e_failure);
                        }
                    }
                    if(ch == '\n' || ch == EOF )
                    {
                        str[limit]='\0';
                        display_error("missing terminating \'\"\' character",str,analyse_info->line_no);
                        exit(e_failure);
                    }
                    str[limit++]=ch; 
                }
                str[limit++]=ch;
                str[limit]='\0';
                display_str("String literal",str);
                limit=0;
            }
            else if(ch == '\'')
            {
                str[limit++]=ch;
                ch = fgetc(analyse_info->src_fptr);
                str[limit++]=ch;
                if(ch==92)
                {
                    ch=fgetc(analyse_info->src_fptr);
                    str[limit++]=ch;
                    int ret=match_esp(ch);
                    if(ret == e_invalid)
                    {
                        str[limit]='\0';
                        display_error("Unknown escape sequence",str,analyse_info->line_no);
                        exit(e_failure);
                    }
                    if(ret == e_escape);
                    else if(ret == e_oct)
                    {
                        int k=1;
                        while((ch=fgetc(analyse_info->src_fptr)) !='\'')
                        {
                            str[limit++]=ch;
                            if(!(ch>='0' && ch<='7'))
                            {
                                str[limit]='\0';
                                display_error("Invalid escape sequence",str,analyse_info->line_no);
                                exit(e_failure);
                            }
                            k++;
                            if(k>3)
                            {
                                str[limit]='\0';
                                display_error("oct escape sequence out of range",str,analyse_info->line_no);
                                exit(e_failure);
                            }
                        }
                        if(k==3 && str[2]>'3')
                        {
                            str[limit]='\0';
                            display_error("oct escape sequence out of range",str,analyse_info->line_no);
                            exit(e_failure);
                        }
                        if(ch=='\'')
                            goto true;
                    }
                    else if(ret == e_hex)
                    {
                        int k=0;
                        while((ch=fgetc(analyse_info->src_fptr)) !='\'')
                        {
                            str[limit++]=ch;
                            if(!((ch>='0' && ch<='9') || (ch>='a' && ch<='f') || (ch>='A' && ch<='F')))
                            {
                                str[limit]='\0';
                                display_error("Invalid escape sequence",str,analyse_info->line_no);
                                exit(e_failure);
                            }
                            k++;
                            if(k>3)
                            {
                                str[limit]='\0';
                                display_error("hex escape sequence out of range",str,analyse_info->line_no);
                                exit(e_failure);
                            }
                        }
                        if(k==0)
                        {
                            str[limit++]=ch;
                            str[limit]='\0';
                            display_error("hex escape with no digits",str,analyse_info->line_no);
                            exit(e_failure);
                        }
                        if(k==3 && str[2]>'1')
                        {
                            str[limit]='\0';
                            display_error("hex escape sequence out of range",str,analyse_info->line_no);
                            exit(e_failure);
                        }
                        if(ch=='\'')
                            goto true;
                    }
                    
                }
                ch = fgetc(analyse_info->src_fptr);
                if(ch != '\'')
                {
                    str[limit++]=ch;
                    str[limit]='\0';
                    i=0;
                    while(str[i])
                    {
                        if(str[i]=='\n')
                            str[i]='\0';
                        i++;
                    }
                    display_error("missing terminating \' character ",str,analyse_info->line_no);
                    exit(e_failure);
                }
                true:
                str[limit++]=ch;
                str[limit]='\0';
                display_str("Char Constant",str);
                limit=0;
            }
            else if(ch == '\n')
            {
                (analyse_info->line_no)++;
            }
            else if(ch == ' ' || ch == '\t' || ch == '\r')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                {
                    limit=0;
                    goto top;
                }
            }
            else if(ch == ',')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                {
                    limit=0;
                    goto top;
                }
                display_ch("Operator",ch);
            }
            else
            {
                str[limit++]=ch;
            }
        }
        
    }
    check_brackets(analyse_info->stk,analyse_info->top);
    return e_success;
}

Tok_type match_keywrd(char *str)
{
    /*
    ============================================================================
    Function    : match_keywrd
    Description : Checks whether a given lexeme matches one of the 31 standard
                  C keywords stored in the global kwords[] table.

    Logic       :
    1. Iterates through the NULL-terminated kwords[] array.
    2. Performs a case-sensitive comparison using strcmp(str, kwords[i]).
    3. Returns e_keyword immediately on a match.
    4. Returns e_invalid if the end of the table is reached without a match.

    Benefit     : Enforces C's case-sensitive keyword rules so uppercase names
                  are treated as identifiers rather than keywords.

    Parameters  :
        str - Null-terminated lexeme string to check.

    Return      : Tok_type
        e_keyword - Lexeme is a valid C keyword.
        e_invalid - Lexeme is not in the keyword table.
    ============================================================================
    */
    int i=0;
    while(kwords[i])
    {
        if(strcmp(str,kwords[i])==0)
            return e_keyword;
        i++;
    }
    return e_invalid;
}

Tok_type match_multi_op(char *str)
{
    /*
    ============================================================================
    Function    : match_multi_op
    Description : Checks whether a 2-character or 3-character operator string
                  exists in the multi_ops[] lookup table.

    Logic       :
    1. Iterates through the NULL-terminated multi_ops[] array.
    2. Compares str with multi_ops[i] using strcmp().
    3. Returns e_operator on match; otherwise returns e_invalid.

    Benefit     : Enables greedy maximal-munch recognition for compound
                  operators (<<=, >>=, ++, --, &&, ||, ->, +=, etc.).

    Parameters  :
        str - Null-terminated candidate multi-character operator string.

    Return      : Tok_type
        e_operator - String is a valid C multi-character operator.
        e_invalid  - String is not a recognized multi-character operator.
    ============================================================================
    */
    for(int i=0;multi_ops[i];i++)
    {
        if(strcmp(str,multi_ops[i])==0)
            return e_operator;
    }
    return e_invalid;
}

Tok_type match_op(char ch)
{
    /*
    ============================================================================
    Function    : match_op
    Description : Determines whether a single character is a recognized C
                  operator character in the operators[] table.

    Logic       :
    1. Loops through operators[] until the null terminator.
    2. If ch matches operators[i], returns e_operator.
    3. Returns e_invalid if no match is found.

    Benefit     : Allows analyse() to detect operator boundaries and comment
                  prefixes ('/') cleanly during character-by-character scanning.

    Parameters  :
        ch - Single character read from the source file.

    Return      : Tok_type
        e_operator - Character belongs to the operator set.
        e_invalid  - Character is not an operator character.
    ============================================================================
    */
    for(int i=0;operators[i]!='\0';i++)
    {
        if(ch == operators[i])
            return e_operator;
    }
    return e_invalid;
}

Tok_type match_esp(char ch)
{
    /*
    ============================================================================
    Function    : match_esp
    Description : Classifies the character immediately following a backslash
                  ('\') inside a string literal or character constant.

    Logic       :
    1. Scans esc_sqnc ("abfnrtv\\'\"?") to check for standard C escapes; if
       matched, returns e_escape.
    2. Checks if ch is an octal digit ('0' to '7') and returns e_oct.
    3. Checks if ch is 'x' (hex escape prefix) and returns e_hex.
    4. Returns e_invalid for any unrecognized escape character.

    Benefit     : Centralizes escape sequence classification so both string
                  and character constant scanners enforce consistent rules.

    Parameters  :
        ch - Character following '\' in a literal.

    Return      : Tok_type
        e_escape  - Standard single-character C escape sequence.
        e_oct     - Start of an octal escape sequence.
        e_hex     - Start of a hexadecimal escape sequence.
        e_invalid - Unknown/illegal escape sequence.
    ============================================================================
    */
    int i=0;
    while(esc_sqnc[i])
    {
        if(ch==esc_sqnc[i])
            return e_escape;
        i++;
    }
    if(ch>='0' && ch<='7')
        return e_oct;
    if(ch=='x')
        return e_hex;
    return e_invalid;
}

Status check_str(char *str,int limit,Analyse_info *analyse_info,char *ch)
{
    /*
    ============================================================================
    Function    : check_str
    Description : Classifies and validates a buffered lexeme once a delimiter
                  is encountered—handling keywords, sizeof, numeric constants
                  (decimal, octal, hex, binary, float), ellipsis, identifiers,
                  and member access expressions.

    Logic       :
    1. Returns e_failure immediately if limit == 0 (no buffered characters).
    2. Null-terminates str[limit] and checks match_keywrd() (Keyword) and
       "sizeof" (Operator).
    3. Numeric path (starts with '0'-'9' or '.' followed by a digit):
       - Hexadecimal (0x/0X): Validates hex digits, integer suffixes, and
         optional hex-float exponents (p/P with signed/unsigned digits).
       - Binary (0b/0B): Validates '0'/'1' digits and integer suffixes.
       - Octal (leading '0'): Validates '0'-'7' digits and integer suffixes;
         reroutes to decimal float scanning if '.' or 'e'/'E' appears ahead.
       - Decimal & Float (normal): Validates decimal digits, single decimal
         point, 'e'/'E' exponents (consuming signed '+'/'-' exponents directly
         from src_fptr via *ch), and float/integer suffixes.
       - Rejects malformed numbers (multiple dots/exponents/f-suffixes, bare
         '5f', invalid suffixes) and prints Float Constant or Int Constant.
    4. Non-numeric path:
       - Recognizes "..." as Symbol.
       - Validates leading letter or '_' and checks for illegal characters
         ('@', '$', '-', '#').
       - Splits struct member expressions on '.' into Identifier, Operator '.',
         and Identifier; otherwise prints Identifier.
    5. Returns e_success after emitting the token.

    Benefit     : Unifies all multi-character token classification and numeric
                  edge-case validation in one modular dispatcher.

    Parameters  :
        str          - Buffer holding the accumulated lexeme characters.
        limit        - Current length of valid characters in str.
        analyse_info - Pointer to analyzer state (line_no and src_fptr).
        ch           - Pointer to the delimiter character that triggered the
                       check (updated when reading signed float exponents).

    Return      : Status
        e_success - A non-empty buffered token was classified and displayed.
        e_failure - Buffer was empty (limit == 0); nothing to process.
    ============================================================================
    */
    if(limit != 0)
    {
        str[limit]='\0';
        if(match_keywrd(str)==e_keyword)
        {
            display_str("Keyword",str);
        }
        else if(strcmp(str,"sizeof")==0)
        {
            display_str("Operator",str);
        }
        else
        {
            if((str[0]>='0' && str[0]<='9') || (str[0] == '.' && (str[1]>='0' && str[1]<='9')))
            {
                int i=0,flag=0,e_flg=0,f_flg=0;
                if(str[0]=='0' && (str[1]=='x' || str[1]=='X'))
                {
                    if(str[2]=='\0')
                    {
                        display_error("hex prefix with no digits",str,analyse_info->line_no);
                        exit(e_failure);
                    }
                    i=2;
                    while(str[i])
                    {
                        if(!((str[i]>='0' && str[i]<='9') || (str[i]>='a' && str[i]<='f') || (str[i]>='A' && str[i]<='F')))
                        {
                            if(is_suffix(str+i)==e_success)
                                break;
                            else if(str[i]=='p' || str[i]=='P')
                            {
                                if((flag)>1)
                                {
                                    display_error("Invalid float number",str,analyse_info->line_no);
                                    exit(e_failure);
                                }
                                flag=0;
                                e_flg++;
                                if(*ch=='+' || *ch=='-')
                                {
                                    str[limit++]=*ch;
                                    while((*ch=fgetc(analyse_info->src_fptr))!=EOF)
                                    {
                                        if((str[limit-1]=='p' || str[limit-1]=='P' || str[limit-1]=='+' || str[limit-1]=='-') && (!(*ch>='0' && *ch<='9')))
                                        {
                                            str[limit]='\0';
                                            display_error("exponent with no digits",str,analyse_info->line_no);
                                            exit(e_failure);
                                        }
                                        if(*ch=='.')
                                        {
                                            str[limit++]=*ch;
                                            str[limit]='\0';
                                            display_error("Invalid float number",str,analyse_info->line_no);
                                            exit(e_failure);
                                        }
                                        if(!(*ch>='0' && *ch<='9') && (*ch != 'f' && *ch != 'F' && *ch != 'u' && *ch != 'U' && *ch != 'l' && *ch != 'L'))
                                            break;
                                        str[limit++]=*ch;    
                                    }
                                    str[limit]='\0';
                                    break;
                                }
                                else
                                {
                                    if(str[i+1]=='.')
                                    {
                                        str[limit++]=*ch;
                                        str[limit]='\0';
                                        display_error("Invalid float number",str,analyse_info->line_no);
                                        exit(e_failure);
                                    }
                                    if(str[i+1]=='\0')
                                    {
                                        display_error("exponent with no digits",str,analyse_info->line_no);
                                        exit(e_failure);
                                    }
                                }
                            }
                            else
                            {    
                                display_error("invalid hex value",str,analyse_info->line_no);
                                exit(e_failure);
                            }
                        }
                        if(str[i]=='.')
                            flag++;
                        i++;
                    }
                }
                else if(str[0]=='0' && (str[1]=='b' || str[1]=='B'))
                {
                    if(str[2]=='\0')
                    {
                        display_error("binary prefix with no digits",str,analyse_info->line_no);
                        exit(e_failure);
                    }
                    i=2;
                    while(str[i])
                    {
                        if(str[i]!='0' && str[i]!='1')
                        {
                            if(is_suffix(str+i)==e_success)
                                break;
                            display_error("invalid binary value",str,analyse_info->line_no);
                            exit(e_failure);
                        } 
                        i++;
                    }
                }
                else if(str[0]=='0')
                {
                    i=1;
                    while(str[i])
                    {
                        if(!(str[i]>='0' && str[i]<='7'))
                        {
                            if(is_suffix(str+i)==e_success)
                                break;
                            int j=i;
                            while(str[j])
                            {
                                if(str[j]=='.' || str[j]=='e' || str[j]=='E')
                                    goto normal;
                                j++;
                            }
                            // if(i==limit-1)
                            // {
                            //     if(str[i]=='f' || str[i]=='F')
                            //         break;
                            // }
                            display_error("invalid octal value",str,analyse_info->line_no);
                            exit(e_failure);
                        } 
                        i++;
                    }

                }
                else
                {
                    normal:
                    i=0;
                    while(str[i])
                    {
                        if((str[i]< '0' || str[i]>'9') && (str[i] != '.' && str[i]!='f' && str[i]!='F'))
                        {
                            if(is_suffix(str+i)==e_success)
                                break;
                            else if(str[i]=='e' || str[i]=='E')
                            {
                                if((flag)>1)
                                {
                                    display_error("Invalid float number",str,analyse_info->line_no);
                                    exit(e_failure);
                                }
                                flag=0;
                                e_flg++;
                                if(*ch=='+' || *ch=='-')
                                {
                                    str[limit++]=*ch;
                                    while((*ch=fgetc(analyse_info->src_fptr))!=EOF)
                                    {
                                        if((str[limit-1]=='e' || str[limit-1]=='E' || str[limit-1]=='+' || str[limit-1]=='-') && (!(*ch>='0' && *ch<='9')))
                                        {
                                            str[limit]='\0';
                                            display_error("exponent with no digits",str,analyse_info->line_no);
                                            exit(e_failure);
                                        }
                                        if(*ch=='.')
                                        {
                                            str[limit++]=*ch;
                                            str[limit]='\0';
                                            display_error("Invalid float number",str,analyse_info->line_no);
                                            exit(e_failure);
                                        }
                                        if((*ch == 'f' || *ch == 'F'))
                                            f_flg++;
                                        if((!(*ch>='0' && *ch<='9')) && (*ch != 'f' && *ch != 'F' && *ch != 'u' && *ch != 'U' && *ch != 'l' && *ch != 'L'))
                                            break;
                                        str[limit++]=*ch;    
                                    }
                                    str[limit]='\0';
                                    break;
                                }
                                else
                                {
                                    if(str[i+1]=='.' || str[i+1]=='f' || str[i+1]=='F')
                                    {
                                        display_error("Invalid float number",str,analyse_info->line_no);
                                        exit(e_failure);
                                    }
                                    if(str[i+1]=='\0')
                                    {
                                        display_error("exponent with no digits",str,analyse_info->line_no);
                                        exit(e_failure);
                                    }
                                }
                            }
                            else
                            {  
                                display_error("Identifier can't start with a digit",str,analyse_info->line_no);
                                exit(e_failure);
                            }
                        }
                        if((str[i] == 'f' || str[i]== 'F'))
                            f_flg++;
                        if(str[i]=='.')
                            flag++;
                        i++;
                    }
                    i=0;
                    while(str[i])
                    {
                        if((str[i]< '0' || str[i]>'9') && (str[i] != '.' && str[i]!='f' && str[i]!='F' && str[i]!='E' && str[i]!='e' && str[i]!='+' && str[i]!='-'))
                            break;
                        i++;
                    }
                    if(str[i]!='\0')
                    {
                        if((f_flg>=1 && is_suffix(str+i)==e_success) || is_suffix(str+i)==e_failure)
                        {
                            display_error("Invalid number",str,analyse_info->line_no);
                            exit(e_failure);
                        }
                        
                    }
                }

                if ((e_flg + flag) > 1 || f_flg > 1)
                {
                    display_error("Invalid float number", str, analyse_info->line_no);
                    exit(e_failure);
                }
                if (flag == 1 || e_flg == 1)
                    display_str("Float Constant", str);
                else if (f_flg > 0)
                {
                    display_error("Invalid float number", str, analyse_info->line_no);
                    exit(e_failure);
                }
                else
                    display_str("Int Constant", str);
            }
            else
            {
                if(strcmp("...",str)==0)
                {
                    display_str("Symbol",str);
                    return e_success;
                }
                if(isalpha(str[0])!=1 && str[0]!='_')
                {
                    display_error("Invalid character found",str,analyse_info->line_no);
                    exit(e_failure);
                }
                int i=0,flag=0;
                while(str[i])
                {
                    if(str[i]=='.')
                    {
                        flag=1;
                        str[i]='\0';
                        break;
                    }
                    else if(str[i]=='@' || str[i]=='$' || str[i]=='-' || str[i]== '#')
                    {
                        display_error("Invalid character found",str,analyse_info->line_no);
                        exit(e_failure);
                    }
                    i++;
                }
                if(flag==1)
                {
                    display_str("Identifier",str);
                    display_ch("Operator",'.');
                    display_str("Identifier",str+1+i);
                }
                else
                    display_str("Identifier",str);
            }
        }
        return e_success;
    }
    return e_failure;
}

Status is_suffix(char *str)
{
    /*
    ============================================================================
    Function    : is_suffix
    Description : Validates whether the trailing portion of a numeric literal
                  matches a supported integer suffix (L, ULL, UL, U, LU, LLU,
                  LL) using case-insensitive comparison.

    Logic       :
    1. Iterates through the NULL-terminated suffix[] array.
    2. Compares str against suffix[i] using strcasecmp().
    3. Returns e_success if matched; otherwise returns e_failure.

    Benefit     : Keeps integer suffix validation compact and reusable across
                  decimal, octal, hexadecimal, and binary number checks.

    Parameters  :
        str - Pointer to the suffix substring inside a numeric lexeme.

    Return      : Status
        e_success - Substring is a valid numeric suffix.
        e_failure - Substring is not a valid suffix.
    ============================================================================
    */
    int i=0;
    while(suffix[i])
    {
        if(strcasecmp(str,suffix[i])==0)
            return e_success;

        i++;
    }
    return e_failure;
}

int is_match(char open, char close)
{
    /*
    ============================================================================
    Function    : is_match
    Description : Checks whether an opening bracket and a closing bracket form
                  a valid matching pair.

    Logic       :
    1. Evaluates whether (open, close) is one of ('{', '}'), ('(', ')'), or
       ('[', ']').
    2. Returns 1 (true) if paired correctly, or 0 (false) otherwise.

    Benefit     : Simplifies bracket validation inside analyse() when popping
                  from the bracket stack.

    Parameters  :
        open  - Opening bracket character popped from the top of the stack.
        close - Closing bracket character read from the source file.

    Return      : int
        1 - Brackets form a valid matching pair.
        0 - Brackets do not match.
    ============================================================================
    */
    return (open == '{' && close == '}') || (open == '(' && close == ')') || (open == '[' && close == ']');
}

Status check_brackets(bracket *stk,int top)
{
    /*
    ============================================================================
    Function    : check_brackets
    Description : Verifies at EOF that all opening brackets pushed onto the
                  stack were properly closed.

    Logic       :
    1. If top == -1 (stack is empty), returns e_success.
    2. Otherwise loops from top down to 0, reporting each unclosed bracket and
       its opening line number via display_error("Not closed", ...).
    3. Exits the program with e_failure after reporting all unclosed brackets.

    Benefit     : Catches missing closing braces, parentheses, or square
                  brackets at the end of a file with exact opening line numbers.

    Parameters  :
        stk - Array representing the stack of unmatched opening brackets.
        top - Index of the topmost element in stk (-1 when empty).

    Return      : Status
        e_success - All brackets were balanced and closed.
    ============================================================================
    */
    if(top==-1)
        return e_success;
    while (top >= 0)
    {
        char sym[2] = {stk[top].ch, '\0'};
        display_error("Not closed", sym, stk[top].line_no);
        top--;
    }
    exit(e_failure);
}

void display_str(char *key,char *str)
{
    printf("%-17s : %s \n",key,str);
}

void display_ch(char *key,char ch)
{
    printf("%-17s : %c \n",key,ch);
}

void display_error(char *error,char *str,int line)
{
    printf(RED "[ERROR] " RESET "Line-%-4d :"RED" %s "RESET YELLOW"- %s\n" RESET, line, str, error);
}

void display_comerror(char *error)
{
    printf("\n%-9s : %s !!\n","[ERROR]",error);
    display_help();
    printf("\n************** Programm Terminated **************\n\n");
}

void display_help(void)
{
    /*
    ============================================================================
    Function    : display_help
    Description : Displays the user manual for the C Lexical Analyzer,
                  including its purpose, command-line usage, supported token
                  categories, examples, input requirements, and implementation
                  details.

    Benefit     : Helps users understand how to pass a C source file and what
                  tokens and lexical errors the analyzer detects.

    Parameters  :
                  No parameters.

    Return      : void
                  Does not return any value.
    ============================================================================
    */
    printf("\n");
    printf("************************************************************\n");
    printf("                    C LEXICAL ANALYZER\n");
    printf("                       USER MANUAL\n");
    printf("************************************************************\n");

    printf("\nDESCRIPTION:\n");
    printf("  This project performs lexical analysis on a C source file\n");
    printf("  (.c) by scanning it character by character, stripping\n");
    printf("  comments and whitespace, classifying valid C tokens, and\n");
    printf("  reporting lexical or bracket errors with exact line numbers.\n");

    printf("\nUSAGE:\n");
    printf("  ./lexical.exe <source_file.c>\n");

    printf("\nSUPPORTED TOKENS:\n");
    printf("  Preprocess Dir : Single-line and multi-line ('\\') macros.\n");
    printf("  Keywords       : 31 standard C keywords (case-sensitive).\n");
    printf("  Identifiers    : Valid variable/function names & '.' split.\n");
    printf("  Int Constants  : Decimal, Octal, Hex, Binary + U/L/LL suffixes.\n");
    printf("  Float Constants: Standard, scientific (e/E), hex (p/P) + f/l.\n");
    printf("  Char Constants : Plain chars, standard, octal & hex escapes.\n");
    printf("  String Literals: Quoted strings with escape sequence checks.\n");
    printf("  Operators      : 1-, 2-, 3-char (++, <<=, ->), sizeof, ? :.\n");
    printf("  Symbols        : Brackets { } ( ) [ ], ';', ':', and '...'.\n");
    printf("  Comments       : Strips '//' and '/* ... */' with line count.\n");

    printf("\nEXAMPLES:\n");
    printf("  ./lexical.exe main.c\n");
    printf("  ./lexical.exe test.c\n");
    printf("  ./lexical.exe py.c\n");

    printf("\nINPUT REQUIREMENTS:\n");
    printf("  * Provide exactly one command-line argument.\n");
    printf("  * Input file must have a valid '.c' extension.\n");
    printf("  * Input file must exist, be readable, and be non-empty.\n");

    printf("\nIMPLEMENTATION:\n");
    printf("  * Reads source input character by character using fgetc().\n");
    printf("  * Tracks source line numbers across newlines and comments.\n");
    printf("  * Uses greedy maximal-munch matching for chained operators.\n");
    printf("  * Validates nested brackets using a fixed-size stack.\n");
    printf("  * Reports color-coded errors with lexeme and line number.\n");

    printf("\n************************************************************\n\n");
}