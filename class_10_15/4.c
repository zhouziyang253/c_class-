#include <stdio.h>

int main(){
    int i=1;
    int sum =0;
    int n=6;
    while(i<=n){
        sum+=i;
        i++;
    }
    printf("%d",sum);
    return 0;
}