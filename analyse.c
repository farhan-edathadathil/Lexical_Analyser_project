#include "analyse.h"
#include"c_tocken.h"
#include"error1.h"

char *kwords[] = {
    "const", "volatile", "extern", "auto", "register",
    "static", "signed", "unsigned", "short", "long",
    "double", "char", "int", "float", "struct",
    "union", "enum", "void", "typedef","goto", 
    "return", "continue", "break",
    "if", "else", "for", "while", "do",
    "switch", "case", "default", "sizeof", NULL
};
char operators[] = { '/', '+', '*', '-', '%', '=', '<', '>', '~', '&', '|', '^','!', ',','\0'};

char symbols[] = { '(', ')', '{', '[', ']', ';','\0'};

Status validate_file(char *file)
{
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
    analyse_info->src_fptr=fopen(file_name,"r");
    if(analyse_info->src_fptr==NULL)
    {
        display_comerror("file could'nt open");
        exit(e_failure);
    }
    return e_success;
}

Status analyse(Analyse_info *analyse_info)
{
    char str[256];
    int limit=0;
    char ch;
    while((ch = fgetc(analyse_info->src_fptr)) != EOF)
    {
        if(ch=='#')
        {
            str[limit++]=ch;
            printf("%-16s : ","Preprocess Dir");
            while ((ch = fgetc(analyse_info->src_fptr)) != EOF)
            {
                //printf("hi 2\n");
                if(ch == '\n' && str[limit-1] != '\\')
                {
                    (analyse_info->line_no)++;
                    break;
                }
                else if(ch == '\n' && str[limit-1] == '\\')
                {
                    (analyse_info->line_no)++;
                    str[limit++]=' ';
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
            for(i=0;operators[i]!='\0';i++)
            {
                //printf("hi 1\n");
                if(ch == operators[i])
                {
                    if(check_str(str,limit)==e_success)
                        limit=0;
                    str[limit++]=ch;
                    str[limit]='\0';
                    display_ch("Operator",ch);
                    limit=0;
                    goto end;
                }
            }
            if(ch == '{')
            {
                if(check_str(str,limit)==e_success)
                        limit=0;
                str[limit++]=ch;
                str[limit]='\0';
                display_ch("Symbol",ch);
                (analyse_info->curl_no)++;
                limit=0;
            }
            else if(ch == '(')
            {
                if(check_str(str,limit)==e_success)
                        limit=0;
                str[limit++]=ch;
                str[limit]='\0';
                display_ch("Symbol",ch);
                (analyse_info->prants_no)++;
                limit=0;
            }
            else if(ch == '[')
            {
                if(check_str(str,limit)==e_success)
                        limit=0;
                str[limit++]=ch;
                str[limit]='\0';
                display_ch("Symbol",ch);
                (analyse_info->sqr_no)++;
                limit=0;
            }
            else if(ch == '}')
            {
                if(check_str(str,limit)==e_success)
                        limit=0;
                str[limit++]=ch;
                str[limit]='\0';
                display_ch("Symbol",ch);
                (analyse_info->curl_no)--;
                limit=0;
            }
            else if(ch == ')')
            {
                if(check_str(str,limit)==e_success)
                        limit=0;
                str[limit++]=ch;
                str[limit]='\0';
                display_ch("Symbol",ch);
                (analyse_info->prants_no)--;
                limit=0;
            }
            else if(ch == ']')
            {
                if(check_str(str,limit)==e_success)
                        limit=0;
                str[limit++]=ch;
                str[limit]='\0';
                display_ch("Symbol",ch);
                (analyse_info->prants_no)--;
                limit=0;
            }
            else if(ch == ';')
            {
                if(check_str(str,limit)==e_success)
                        limit=0;
                str[limit++]=ch;
                str[limit]='\0';
                display_ch("Symbol",ch);
                limit=0;
            }
            else if(ch == '"')
            {
                if(check_str(str,limit)==e_success)
                        limit=0;
                str[limit++]=ch;
                while((ch=fgetc(analyse_info->src_fptr)) != '"')
                {
                    if(ch == EOF)
                    {
                        str[limit]='\0';
                        display_error("closing not found for \" ",str);
                        exit(e_failure);
                    }
                    str[limit++]=ch; 
                }
                str[limit++]=ch;
                str[limit]='\0';
                display_str("String litral",str);
                limit=0;
            }
            else if(ch == '\'')
            {
                str[limit++]=ch;
                ch = fgetc(analyse_info->src_fptr);
                str[limit++]=ch;
                ch = fgetc(analyse_info->src_fptr);
                if(ch != '\'')
                {
                    str[limit++]=ch;
                    str[limit++]='\'';
                    str[limit]='\0';
                    display_error("Charecter constant can't have more than 1 byte ",str);
                    exit(e_failure);
                }
                str[limit++]=ch;
                str[limit]='\0';
                display_str("Char Constant",str);
                limit=0;
            }
            else if(ch == '\n')
            {
                (analyse_info->line_no)++;
            }
            else if(ch == ' ')
            {
                if(check_str(str,limit)==e_success)
                    limit=0;
            }
            else
            {
                str[limit++]=ch;
            }
            end :
        }
    }
    return e_success;
}

Tok_type match_keywrd(char *str)
{
    int i=0;
    while(kwords[i])
    {
        if(strcasecmp(str,kwords[i])==0)
            return e_keyword;
        i++;
    }
    return e_invalid;
}

Status check_str(char *str,int limit)
{
    if(limit != 0)
    {
        str[limit]='\0';
        if(match_keywrd(str)==e_keyword)
        {
            display_str("Keyword",str);
        }
        else
        {
            if(str[0]>='0' && str[0]<='9')
            {
                int i=0;
                while(str[i])
                {
                    if((str[i]< '0' || str[i]>'9') && (str[i] != '-' || str[i] != '+') )
                    {
                        display_error("Identifier can't be start with integer",str);
                        exit(e_failure);
                    }
                    i++;
                }
                display_str("Int Constant",str);
            }
            else
                display_str("identifier",str);
        }
        return e_success;
    }
    return e_failure;
}

void display_str(char *key,char *str)
{
    printf("%-16s : %s \n",key,str);
}

void display_ch(char *key,char ch)
{
    printf("%-16s : %c \n",key,ch);
}

void display_error(char *error,char *str)
{
    printf("%-16s : %s - %s\n","[ERROR]",str,error);
}