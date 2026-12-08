#include"analyse.h"
#include"c_tocken.h"
#include"error1.h"

void display_comerror(char *error)
{
    printf("\n%-9s : %s !!\n","[ERROR]",error);
    //display_help();
    printf("\n************** Programm Terminated **************\n\n");
}

