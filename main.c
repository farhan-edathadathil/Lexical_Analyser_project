#include"analyse.h"

int main(int argc,char **argv)
{
    if(argc < 2)
    {
        display_comerror("Not enough arguments");
        return e_failure;
    }
    else if(argc > 2)
    {
        display_comerror("More than enough arguments");
        return e_failure;
    }
    Analyse_info analyse_info;
    analyse_info.line_no=1;
    analyse_info.top=-1;
    validate_file(argv[1]);
    file_open(&analyse_info,argv[1]);
    analyse(&analyse_info);
}