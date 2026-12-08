#include"analyse.h"
#include"error1.h"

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
    validate_file(argv[1]);
    file_open(&analyse_info,argv[1]);
    analyse(&analyse_info);
}