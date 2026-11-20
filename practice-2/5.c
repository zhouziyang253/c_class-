#include <stdio.h>

int get_line(char chars[]);
void output(char chars[],int N,int len);
int c;
int main(){
    int len;
    char chars[1000];
    int N=20;
    while((len=get_line(chars))>0){
        output(chars,N,len);
    }
    return 0;
}

int get_line(char chars[]){
    int i;
    for (i=0;(c=getchar())!=EOF&&(c!='\n');i++){
        chars[i]=c;
    }
    if (c=='\n'){
        chars[i]=c;
        ++i;
    }
    chars[i]='\0';
    return i;
}

void output(char chars[],int N,int len){
    if (len>N){
        printf("%s",chars);
    }
}
