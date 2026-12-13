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

char *suffix[]={"L","ULL","UL","U",NULL};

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
    int limit=0,ternary_flag=0;
    char ch;
    while((ch = fgetc(analyse_info->src_fptr)) != EOF)
    {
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
                         limit=0;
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
                        if(str[0]=='=')
                        {
                            if(strcmp(str+1,"++")==0 || strcmp(str+1,"--")==0)
                            {
                                display_ch("Operator",str[0]);
                                display_str("Operator",str+1);
                                limit=0;
                            }
                            else
                            {
                                for(int j=0;str[j];j++)
                                    display_ch("Operator",str[j]);
                                limit=0;
                            }  
                        }
                        else
                        {
                            for(int j=0;str[j];j++)
                                display_ch("Operator",str[j]);
                            limit=0;
                        }   
                    }
                }
                if(i==2)
                    continue;
            }
            if(ch == '{' || ch == '(' || ch == '[')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                         limit=0;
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
                         limit=0;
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
                        limit=0;
                display_ch("Symbol",ch);
                limit=0;
            }
            else if(ch == ':')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                        limit=0;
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
                        limit=0;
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
                            if(!((ch>='0' && ch<='9') || (ch>='a' && ch<='f') || (ch>='A' && ch<='f')))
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
                            if(!((ch>='0' && ch<='9') || (ch>='a' && ch<='f') || (ch>='A' && ch<='f')))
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
            else if(ch == ' ')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                    limit=0;
            }
            else if(ch == ',')
            {
                if(check_str(str,limit,analyse_info,&ch)==e_success)
                    limit=0;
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
    int i=0;
    while(kwords[i])
    {
        if(strcasecmp(str,kwords[i])==0)
            return e_keyword;
        i++;
    }
    return e_invalid;
}

Tok_type match_multi_op(char *str)
{
    for(int i=0;multi_ops[i];i++)
    {
        if(strcmp(str,multi_ops[i])==0)
            return e_operator;
    }
    return e_invalid;
}

Tok_type match_op(char ch)
{
    for(int i=0;operators[i]!='\0';i++)
    {
        if(ch == operators[i])
            return e_operator;
    }
    return e_invalid;
}

Tok_type match_esp(char ch)
{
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
                int i=0,flag=0,e_flg=0;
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
                                        if(!(*ch>='0' && *ch<='9'))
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
                            if(str[i]=='.')
                                goto normal;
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
                        if((str[i]< '0' || str[i]>'9') && (str[i] != '.' && str[i]!='f') )
                        {
                            if(is_suffix(str+i)==e_success)
                                break;
                            else if(str[i]=='e' || str[i]=='E')
                            {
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
                                        if(!(*ch>='0' && *ch<='9'))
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
                                display_error("Identifier can't start with a digit",str,analyse_info->line_no);
                                exit(e_failure);
                            }
                        }
                        if(str[i]=='.')
                            flag++;
                        i++;
                    }
                }
                if((e_flg+flag)>1)
                {
                    display_error("Invalid float number",str,analyse_info->line_no);
                    exit(e_failure);
                }
                if(flag==1 || e_flg)
                    display_str("Float Constant",str);
                else
                    display_str("Int Constant",str);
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
    return (open == '{' && close == '}') || (open == '(' && close == ')') || (open == '[' && close == ']');
}

Status check_brackets(bracket *stk,int top)
{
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
    //display_help();
    printf("\n************** Programm Terminated **************\n\n");
}