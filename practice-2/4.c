#include <stdio.h>

int main(){
    int c;
    int counts=0;
    int chars[500]; /*maxlenth is 500*/
    for (int i =0 ;i<500;i++){
        chars[i]=0;
    }
    while((c=getchar())!=EOF){
        counts++;
    }
    printf("\nThe length of this word is %d",counts);
    return 0;
}