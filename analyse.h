#ifndef ANALYSE_H
#define ANALYSE_H
#include<stdio.h>
#include<string.h>
#include<stdlib.h>

typedef enum 
{
    e_keyword,
    e_operator,
    e_symbol,
    e_identifier,
    e_const,
    e_invalid

}Tok_type;

typedef enum
{
    e_success,
    e_failure

}Status;

typedef struct 
{
    // code info
    int line_no;

    // diffrent brackets count
    int curl_no;
    int prants_no;
    int sqr_no;
    int str_delim_no;
    int char_delim_no;

    // input file info
    FILE *src_fptr;
    long srcf_size;


}Analyse_info;

Status validate_file(char *file);
Status file_open(Analyse_info *analyse_info,char *file_name);
Status analyse(Analyse_info *analyse_info);
Tok_type match_keywrd(char *str);
Status check_str(char *str,int limit);
void display_str(char *key,char *str);
void display_ch(char *key,char ch);
void display_error(char *error,char *str);

#endif