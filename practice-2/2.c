#include <stdio.h>

int main(){
    int c;
    while(((c=getchar())!=EOF)){
        if (c=='\n'|c==' '|c=='\t'){
            printf("\n");
        }
        else 
            putchar(c);
    }
    return 0;
}