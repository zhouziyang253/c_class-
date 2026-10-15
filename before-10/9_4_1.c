#include <stdio.h>

// float average(float A[],int n){
//     float sum  = 0;
//     for (int i = 0 ;i < n;i++){
//         sum += A[i];
//     }
//     return sum/n;
// }


float average(float A[],int n);

int main(){
    int n;
    printf("请输入数组的大小：\n");
    scanf("%d",&n);
    float A[n];
    for (int i = 0; i < n ;i++){
        printf("请输入第%d个数字:\n",i+1);
        scanf("%f",&A[i]);
    };
    float ave = average(A,n);
    printf("%f",ave);
}

float average(float A[],int n){
    float sum  = 0;
    for (int i = 0 ;i < n;i++){
        sum += A[i];
    }
    return sum/n;
}
