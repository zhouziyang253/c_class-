#include <stdio.h>

int main(){
    int c;
    int x;
    int num[500];
    for (int i=0;i<500;i++){
        num[i]=0;
    }

    while ((c=getchar())!=EOF){
        num[c]++;
        }
    for (int i=0;i<500;i++){
        if (num[i]==0)
            continue;
        else {
        if (i=='\n'){
            printf("The number of \\n is %d\n",num[i]);
        }
        else if (i=='\t'){
            printf("The number of \\t is %d\n",num[i]);
        }
        else if (i==' '){
            printf("The number of space is %d\n",num[i]);
        }
        else{
            printf("The number of %c is %d\n",i,num[i]);
        }
    }
    }
    return 0;
}