#include <stdio.h>

int main(){
    int num;
    scanf("%d",&num);
    char str[6];
    str[0] = num / 1000 + '0';
    str[1] = (num-(1000*(num / 1000)) )/100 +'0';
    str[2] = '.';
    str[3] = (num-100*(num/100))/10 +'0';
    str[4] = num-10*(num/10) +'0';
    str[5] ='\0';
    printf("%s",str);
    return 0;
}