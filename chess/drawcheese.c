# include <stdio.h>

#define CHESSLEN 15
int i,j;
char color;
int s,t,r,l;
void drawChess( char chessboard[CHESSLEN][CHESSLEN]){
    // int i ,j ;
    printf(" ");
    for (i =0 ; i<15;i++)
    printf("%3d",i);
    printf("\n");
    for (i = 0;i<CHESSLEN;i++){
        printf("%2d",i);
            for (j = 0;j<CHESSLEN;j++)
                printf(" %c ",chessboard[i][j]);
                printf("\n");
        }
}

void play(char chessboard[CHESSLEN][CHESSLEN],int x ,int y,int color){

    chessboard[x][y] = color;
}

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


int main(void){
    // int i ,j ,x,y;
    int x,y;
    char chessboard[15][15];
    for (i = 0;i<15;i++){
        for (j = 0;j<15;j++)
        chessboard[i][j] = 'o';
    }
    drawChess(chessboard);

    char state = 'y';
    color = 'W';
    while (state =='y'){
        printf("This is the round of %c \n",color);
        printf("Please input the location:\n");
        scanf("%d %d",&x,&y);
        x = x;
        y = y;
        while (x>15||x<0||y>15||y<0||chessboard[x][y]!= 'o'){
        printf("Please input the right position(out of range or here has been already an cheese):\n");
        scanf("%d %d",&x,&y);
        }
        play(chessboard,x,y,color);
        drawChess(chessboard);
        // int r=rowWin(chessboard,color);
        // int l=lineWin(chessboard,color);
        // int t= tiltWin(chessboard,color);
        // int s = stiltWin(chessboard,color);
        if (Win(chessboard,color)){
        printf("%c you win!",color);
        break;}

        
        printf("Do you want to play for another time:y/n \n");
        scanf(" %c",&state);
        if (color == 'W')
        color = 'B';
        else 
        color = 'W';
    }

    return 0;
}