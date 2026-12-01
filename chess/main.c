# include <stdio.h>

#define CHESSLEN 15

int countchess(char chessboard[CHESSLEN][CHESSLEN],int x,int y, int d); //记录几连的
int fourchess(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int d);
int threelive(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int d,int depth);

int dx[4] ={0,-1,1,1};
int dy[4] ={1,0,1,-1};
//d=0，横向向右； d =1，竖直向上； d=2时，向右下角； d=3，右上角。

int chesshistory[225][3]; /*这个地方使用三维数组，0，1分别存xy；2存颜色*/

int i,j;
char color;
int s,t,r,l;

//判断两个字符串是否相同
int same(char p[6],char q[6]){
    int k;
    for (k=0;k<6;k++) if (p[k]!=q[k]) return 0;
    return 1;
}

//判断坐标是否在棋盘中间
int inside(int x, int y){
    return x >= 0 && x < CHESSLEN && y >= 0 && y < CHESSLEN;
}

//画棋盘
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

//写棋子
void play(char chessboard[CHESSLEN][CHESSLEN],int x ,int y,int color){
    chessboard[x][y] = color;
}

//判断胜利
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


//针对禁手的函数判定
int countchess(char chessboard[CHESSLEN][CHESSLEN],int x,int y, int d){
    int n =1;
    int nx,ny,step;
    for (step=1;;step++){
        nx = x + step*dx[d];
        ny = y + step*dy[d];
        if (inside(nx,ny)&&chessboard[nx][ny]=='B') n++;
        else break;
    }
    for (step=1;;step++){
        nx = x - step*dx[d];
        ny = y - step*dy[d];
        if (inside(nx,ny)&&chessboard[nx][ny]=='B') n++;
        else break;
    }
    return n;
}

//考虑这里的一个方向上的五个连子，如果是4个B和一个o就说明这里会出现禁手
int fourchess(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int d){
    int start,nx,ny,step;
    chessboard[x][y]='B';
    //start定义不同的起点
    for (start = -4;start<=0;start++){
        int black=0,empty=0,ok=1; //ok用于判断这个起点是否有效（是否在界内，以及是否有白子）
        for (step=0;step<5;step++){
            nx = x+(start+step)*dx[d];
            ny = y +(start+step)*dy[d];
            if (inside(nx,ny)==0){
                ok = 0;
                break;
            }
            if (chessboard[nx][ny]=='o') empty++;
            else if (chessboard[nx][ny]=='B') black++;
            else{ //出现白子
                ok = 0;
                break;
            }
        }
        if(ok==1&&black==4&&empty==1) return 1;
    }
    return 0;
}
//考虑六个格子，四种情况
int threelive(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int d,int depth){
    int start,step,nx,ny;

    for (start=-5;start<=0;start++){
        char line[6];
        int ok =1;
        for (step=0;step<6;step++){
            nx = x +(step+start)*dx[d];
            ny = y + (step+start)*dy[d];
            if (!inside(nx,ny)){ 
                ok = 0;
                break;
            }
            line[step]=chessboard[nx][ny];
        }
        if (ok==0) continue; //出现异常，不再比较，这个起始位置不具备可以比较的条件（越界了）；
        else{
            if (same(line,"ooBBBo")||same(line,"oBBBoo")||same(line,"oBoBBo")||same(line,"oBBoBo")) 
            return 1; //表示出现目标，在d这个方向上面有活三
        }
    }
    return 0;
}

//留出depth考虑更加完整的假三情况（12.1）
int forbid_chess(char chessboard[CHESSLEN][CHESSLEN],int x, int y,int depth){
    int three=0,four=0,five=0,over=0;
    int bad=0;
    int d,n; //d是方向，四个方向；n是连子数量
    for (d =0;d<4;d++){
        n = countchess(chessboard,x,y,d);
        if (n==5) five =1;
        if (n>=6) over++;
    }
    if (five) return 0;
    else if (over) return 1;
    else{
    for (d =0;d<4;d++){
        if (fourchess(chessboard,x,y,d)){
            four++;
        }
        else if (threelive(chessboard,x,y,d,depth)) three++;
    }
    if (four>=2||three>=2) bad = 1;
    }
    // if (threelive>=2) return 1;
    chessboard[x][y] = 'o';//还原，因为判断四连的时候家里一个临时的子,注意前面不能直接返回，需要使用bad，因为直接返回会跳过这个还原
    return bad;
}


//悔棋
//本质上可以使用play这个函数，把颜色改成o就可以了

int main(void){
    // int i ,j ,x,y;
    int x,y;
    int count=0;
    char chessboard[15][15];
    int depth=0; //这里我们考虑禁手的严格程度。感觉这里先使用depth为0表示较为简单的禁手规则，不考虑假三带来的活子
    for (i = 0;i<15;i++){
        for (j = 0;j<15;j++)
        chessboard[i][j] = 'o';
    }
    drawChess(chessboard);

    char state = 'y';
    color = 'B';
    while (state =='y'){
        printf("This is the round of %c \n",color);

        /*输入阶段*/
        int undo = 0;
        while(1){
            printf("Please input the location(if undo, please input -1 -1):\n");
            int result = scanf(" %d %d",&x,&y);
            //输入保护
            if (result!=2){
                printf("The input is invalid,please input right information of the location.\n");
                int ch;
                while((ch=getchar())!=EOF&&ch!='\n'); //遇到不合法的输入，使用getchar清空输入框（stdin）
                continue;
            }
            if (x==-1&&y==-1){ //表示悔棋
                if (count ==0){
                    printf("There is no chess to undo.\n");
                    continue;  //继续回到输入坐标的代码
                }
                undo = 1; //表示正常悔棋
                break; //退出输入程序
            }

            if (x>=CHESSLEN||x<0||y>=CHESSLEN||y<0){
                printf("The position is out of range, please input again.\n");
                continue;
            }
            if (chessboard[x][y]!='o'){
                printf("There has been an chess already, please input again.\n");
                continue;
            }

            if (color =='B'&&forbid_chess(chessboard,x,y,depth)){
                printf("This is not permitted due to the rule, please input the right position.\n");
                continue;
            }
            break; //这里表示排除了悔棋，排除了越界以及有子的正常情况
        }

        //悔棋
        if(undo == 1){
            count--;
            play(chessboard,chesshistory[count][0],chesshistory[count][1],'o');
            drawChess(chessboard);
            color = chesshistory[count][2];
            printf("Already undo.Then these is the round of %c.\n",color);
            continue; //回到输入位置的代码
        }
        
        /*可以正常下子*/
        play(chessboard,x,y,color);
        drawChess(chessboard);
        chesshistory[count][0]=x;
        chesshistory[count][1]=y;
        chesshistory[count][2]=color;
        count++;
        if (Win(chessboard,color)){
        printf("%c you win!",color);
        break;}
        // printf("Do you want to play for another time:y/n \n");
        // scanf(" %c",&state);
        if (color == 'W')
        color = 'B';
        else 
        color = 'W';
    }
    printf("Thank you.");
    return 0;
}

///三三
// 补之前（6 格窗口）      补之后（活四）
// o o B B B o      →     o B B B B o
// o B B B o o      →     o B B B B o
// o B o B B o      →     o B B B B o
// o B B o B o      →     o B B B B o