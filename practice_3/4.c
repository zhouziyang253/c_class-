#include <stdio.h>

int isDigit(char c){
    switch (c){
        case '1': case '2':case '3':case '4':case '5':
        case '6':case '7':case '8':case '9':case '0':
            return 1;
        default:
            return 0;
    }
}

int main(){
    char c;
    scanf("%c",&c);
    int result = isDigit(c);
    printf("%d",result);
    return 0;
}