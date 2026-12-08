#include<stdio.h>
int main()
{
    int limt,i;
    char ch='A';
    printf("enter a limit:");
    scanf("%d",&limt);
    if(limt%2)
        limt--;
    for(i=limt;i>=2;i=i-2)
    {
        printf("%d\n",i);
    }
    return 0;

}