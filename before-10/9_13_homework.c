// #include <stdio.h> 
// /* copy input to output; 1st version */ 
// main() 
// { 
//      int c; 
//      c = getchar(); 
//      while (c != EOF) { 
//           putchar(c); 
//           c = getchar(); 
//      } 
// }

#include <stdio.h>

int main (){
    int c;
    c = getchar();
    for (;c != EOF;c=getchar()){
        putchar(c);
    }
    return 0;
}