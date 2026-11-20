# include <stdio.h>

float calculate(float a,float b,float c,float d,float r){
    return (4/(3*(r+34))-9*(a+b*c)+(3+d*(2+a))/(a+b*d));
}

int main(){
    float a=1;
    float b=1;
    float c = 1;
    float d = 1;
    float r = 1;
    float result = calculate(a,b,c,d,r);
    printf("%f",result);
    return 0;
}