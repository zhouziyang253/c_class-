#include "chess.h"


//判断坐标是否在棋盘中间
int inside(int x, int y){
    return x >= 0 && x < CHESSLEN && y >= 0 && y < CHESSLEN;
}

//画棋盘
void drawChess( char chessboard[CHESSLEN][CHESSLEN]){
    printf(" ");
    for (i =0 ; i<15;i++)
    printf("%3d",i);
    printf("\n");
    for (i = 0;i<CHESSLEN;i++){
        printf("%2d",i);
            for (j = 0;j<CHESSLEN;j++){
                printf(" %c ",chessboard[i][j]);
            }
                printf("\n");
        }
}

//清理棋盘
void clear_board(char chessboard[CHESSLEN][CHESSLEN]){
    for (i=0;i<CHESSLEN;i++){
        for (j = 0;j<CHESSLEN;j++){
            chessboard[i][j]='o';
        }
    }
}

//落棋子
void play(char chessboard[CHESSLEN][CHESSLEN],int x ,int y,int color){
    chessboard[x][y] = color;
}


//判断胜利，这里是四个方向全盘扫描，早期版本，性能一般
int rowWin (char chessboard[CHESSLEN][CHESSLEN],char color){
    r=0;
    for (i=0;i<CHESSLEN;i++){
        for (j = 0;j<CHESSLEN-4;j++){
            if ((chessboard[i][j]==color&&chessboard[i][j+1]==color&&chessboard[i][j+2]==color)
            &&(chessboard[i][j+3]==color&&chessboard[i][j+4]==color))
            r=1;
        }
    }
    return r;
}

int lineWin (char chessboard[CHESSLEN][CHESSLEN],char color){
    l=0;
    for (j=0;j<CHESSLEN;j++){
        for (i = 0;i<CHESSLEN-4;i++){
            if ((chessboard[i][j]==color&&chessboard[i+1][j]==color&&chessboard[i+2][j]==color)
            &&(chessboard[i+3][j]==color&&chessboard[i+4][j]==color))
            l=1;
        }
    }
    return l;
}

int tiltWin (char chessboard[CHESSLEN][CHESSLEN],char color){
    t=0;
    for (i=0;i<CHESSLEN-4;i++){
        for (j = 0;j<CHESSLEN-4;j++){
            if ((chessboard[i][j]==color&&chessboard[i+1][j+1]==color&&chessboard[i+2][j+2]==color)
            &&(chessboard[i+4][j+4]==color&&chessboard[i+3][j+3]==color))
            t=1;
        }
    }
    return t;
}

int stiltWin(char chessboard[CHESSLEN][CHESSLEN],char color){
    s = 0;
    for (i =0;i<CHESSLEN-4;i++){
        for(j =4;j<CHESSLEN;j++){
            if ((chessboard[i][j]==color&&chessboard[i+1][j-1]==color&&chessboard[i+2][j-2]==color)
            &&(chessboard[i+4][j-4]==color&&chessboard[i+3][j-3]==color))
            s=1;
        }
    }
    return s;
}

int Win(char chessboard[CHESSLEN][CHESSLEN],char color){
    int r = rowWin(chessboard,color);
    int l= lineWin(chessboard,color);
    int t= tiltWin(chessboard,color);
    int s = stiltWin(chessboard,color);
    return (r||s||t||l);
}


//判断胜利，只扫描一个点的方法，后续版本
int win_at (char b[CHESSLEN][CHESSLEN],int x,int y,char color){
    int d,s;
    for (d=0;d<4;d++){
        int cnt = 1;
        for (s = 1;;s++){
            int nx = x + s*dx[d];
            int ny = y + s*dy[d];
            if (!inside(nx,ny)||b[nx][ny]!=color) break;
            cnt++;
        }
        for (s = 1;;s++){
            int nx = x - s*dx[d];
            int ny = y - s*dy[d];
            if (!inside(nx,ny)||b[nx][ny]!=color) break;
            cnt++;
        }
        if (cnt>=5) return 1;
    }
    return 0;
}