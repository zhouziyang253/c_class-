#include <stdio.h>

int main(){
    int num;
    int lnum;
    int knum=10;
    printf("Please input the number:\n");
    scanf("%d",&num);
    if (num==0)
        printf("0");
    if (num<0){
        num = -num;
        while (num!=0){
            lnum=num%knum;
            num = (int)((num - lnum)/10);
            printf("%d\n",lnum);
        }
        printf("-");
    }
    if (num>0){
        while (num!=0){
            lnum=num%knum;
            num = (int)((num - lnum)/10);
            printf("%d\n",lnum);
        }
    }
    return 0;  
}