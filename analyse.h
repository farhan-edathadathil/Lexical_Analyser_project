#ifndef ANALYSE_H
#define ANALYSE_H
#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<ctype.h>

#define RED    "\033[1;31m"
#define YELLOW "\033[1;33m"
#define GREEN  "\033[1;32m"
#define RESET  "\033[0m"

typedef enum 
{
    e_keyword,
    e_operator,
    e_escape,
    e_oct,
    e_hex,
    e_invalid

}Tok_type;

typedef enum
{
    e_success,
    e_failure

}Status;
typedef struct 
{
    char ch;
    int line_no;
}bracket;

typedef struct 
{
    // code line number
    int line_no;

    // diffrent brackets stack and line number
    int top;
    bracket stk[256];
    
    // input file info
    FILE *src_fptr;

}Analyse_info;

Status validate_file(char *file);
Status file_open(Analyse_info *analyse_info,char *file_name);
Status analyse(Analyse_info *analyse_info);
Tok_type match_keywrd(char *str);
Tok_type match_multi_op(char *str);
Tok_type match_op(char ch);
Tok_type match_esp(char ch);
Status check_str(char *str,int limit,Analyse_info *analyse_info,char *ch);
void display_str(char *key,char *str);
void display_ch(char *key,char ch);
void display_error(char *error,char *str,int line);
void display_comerror(char *error);
Status check_brackets(bracket *stk,int top);
int is_match(char open, char close);
Status is_suffix(char *str);
void display_help(void);

#endif