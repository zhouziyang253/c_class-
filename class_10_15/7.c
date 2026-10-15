#include <stdio.h>

int main(){
    char chars[100];
    int k;
    printf("Please input the words:\n");
    scanf("%s",&chars);
    printf("Please input the times you want to repeat:\n");
    scanf("%d",&k);
    for (int i=0;i<=k;i++){
        printf("%s",chars);
    }
    return 0;
}