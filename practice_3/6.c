#include <stdio.h>

int main(){
    int num;
    scanf("%d",&num);
    if (((num%5==0)||(num%6==0))&&(num%30 !=0)){
        printf("%d is divisible by 5 or 6,but not both.",num);
    }
    else if (num%30 ==0){
        printf("%d is divisible by both 5 and 6.",num);
    }
    else{
        printf("%d is not divisible by either 5 or 6.",num);
    }
    return 0;
}