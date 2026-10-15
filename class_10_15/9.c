#include <stdio.h>
#include <math.h>

int main(){
    int n;
    int temp;
    int fnum;
    int k=1;
    printf("Please input the number:\n");
    scanf("%d",&n);

    if (n==0)
        printf("0");
    if (n<0){
        printf("-");
        n = -n;
    }
    temp= n;
    while(temp>=10){
        temp /=10;
        k *= 10;
    }

    while (k>0){
        fnum = n/k;
        n= n-fnum*k;
        printf("%d\n",fnum);
        k /= 10; 
    }
    return 0;
}