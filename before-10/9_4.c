#include <stdio.h>
#include <math.h>

int main(){
    int area;
    double radius;
    const double pi = 3.14;
    int lower ,upper,step;
    lower = 0;
    upper = 30;
    step = 2;
    radius = lower;
    printf("圆的半径和面积的对照表：\n");
    while(radius <= upper){
        area = pi*pow(radius,2);
        printf("%.2f\t%d\n",radius,area);
        radius = radius + step;
    }
    return 0;
}