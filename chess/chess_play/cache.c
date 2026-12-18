#include "chess.h"

//找有没有满足条件的缓存页
int cache_find(char board[CHESSLEN][CHESSLEN],int x,int y,int *val){
    int k;
    for (k=0;k<CACHE_SIZE;k++){
        if (!cache_used[k]) continue; //空页的直接跳
        if (cache_x[k]!=x) continue; //x不符合直接跳
        if (cache_y[k]!=y) continue; //y不符合直接跳
        if (memcmp(cache_board[k],board,CHESSLEN*CHESSLEN)!=0) continue; //棋盘不一致的时候直接跳

        *val = cache_val[k];//找到了，直接抄答案
        return 1;
    }
    return 0;
}

//写入缓存页
void cache_put(char board[CHESSLEN][CHESSLEN],int x,int y,int val){
    int k = cache_next;
    cache_next = (cache_next+1)%CACHE_SIZE;

    cache_x[k] = x;
    cache_y[k] = y;
    cache_used[k] = 1;
    cache_val[k] = val;
    memcpy(cache_board[k],board,CHESSLEN*CHESSLEN); //复制这个数组到缓存页

}