#include <stdio.h>

#define CHESSLEN 15
void play(char chessboard[CHESSLEN][CHESSLEN],int x ,int y,char color){
    chessboard[x][y] = color;
}
