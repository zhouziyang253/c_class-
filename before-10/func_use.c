#include <stdio.h>
#include "9_17_func.h"
int main(){
    int a,b;
    scanf("%d,%d",&a,&b);
    int c = power(a,b);
    printf("%d",c);
    return 0;
}