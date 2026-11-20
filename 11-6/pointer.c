#include <stdio.h>
int main(){
    void swap(int*,int*);
    int a =2,b =3;
    swap(&a,&b);
    printf("a=%d,b=%d",a,b);
}

void swap(int*px,int*py){
    int temp;
    temp = *px;
    *px=*py;
    *py =temp;
}