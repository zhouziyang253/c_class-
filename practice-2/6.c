#include <stdio.h>


int main(){
    int c,c_next,cache;
    cache = 0;
    int state=0;
    while ((c=getchar())!=EOF){
        if (state ==0){
            if (cache=='/'&&c=='/'){
                cache =0;
                while ((c=getchar())!='\n'&&(c!=EOF)){

                }
                if (c=='\n') putchar(c);
                    continue;
            }
            if (cache != 0){
                putchar(cache);
            }

            if (c=='"') state =1;
            else if(c=='\'') state =2;

        }
        else if(state ==1){
            if (cache !=0) putchar(cache);
            if (c=='\\'){
                putchar(c);
                c=getchar();
            }
            else if (c=='"'){
                state =0;
            }
        }
        else if(state ==2){
            if (cache !=0) putchar(cache);
            if (c=='\\'){
                putchar(c);
                c=getchar();
            }
            else if (c=='\''){
                state =0;
            }
        }
        cache =c;
    }
    if (cache!=0) putchar(cache);

    return 0;
}