# include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h> //计时使用

#define CHESSLEN 15
#define MAX_FORBID_DEPTH 4
#define NO_MOVE -1
#define FORBID_BUDGET 2000000L //设置单次最大的禁手扫描次数
#define CACHE_SIZE 256 //缓存的大小
#define SE_WIN 100000000 //已经赢了的分数
#define SE_INF (10*SE_WIN) //无穷大
#define SE_LEAF_CONTAINERS 24
#define SE_MAX_MOVE 7 //内节点展开七个
#define SE_ROOT_MOVES 10


static int se_root_depth = 0;//用来记录深度
static long se_nodes = 0; //搜索了多少个点
static int time_stop = 0; //时间到了吗？
static clock_t se_deadline; //截止时间 
static long forbid_calls = 0; //统计调用次数
int cache_used[CACHE_SIZE];
int cache_x[CACHE_SIZE];
int cache_y[CACHE_SIZE];
int cache_val[CACHE_SIZE]; //这个是判断这个点(x,y)是否是禁点
int cache_board[CACHE_SIZE][CHESSLEN][CHESSLEN]; //这个缓存页中间的棋盘

int cache_next = 0; //下一次写在哪一页缓存
int budget_hit = 0;//是否真的超出了预算
int cached_hit = 0;//缓存使用的次数（调试用）


int countchess(char chessboard[CHESSLEN][CHESSLEN],int x,int y, int d); //记录几连的
int fourchess(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int d);
int threelive(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int d,int depth);
int forbid_chess(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int depth);
int dx[4] ={0,-1,1,1};
int dy[4] ={1,0,1,-1};
//d=0，横向向右； d =1，竖直向上； d=2时，向右下角； d=3，右上角。

char notes[CHESSLEN*CHESSLEN][64]; //用来写笔记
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

//清理棋子历史
void clear_history(void){
    int k;
    for (k = 0;k<CHESSLEN*CHESSLEN;k++){
        chesshistory[k][0]=NO_MOVE;
        chesshistory[k][1]=NO_MOVE;
        chesshistory[k][2]='o';
    }
}

//清除笔记
void clear_notes(void){
    int k;
    for (k=0;k<CHESSLEN*CHESSLEN;k++){
        notes[k][0] = '\0'; //清零
    }
}

//保存笔记
void save_notes(const char *filename,int count){
    char name[128];
    snprintf(name,sizeof name,"%s.note",filename);//将文件名称存为filename.note
    FILE *f =fopen(name,"w");
    if(f==NULL){perror("Save note:"); return;}//直接提前结束
    for (int k =0; k<count;k++){
        if(notes[k][0]!='\0'){
            fprintf(f,"%d %s",k+1,notes[k]);
        }
    }
    fclose(f);
}

//加载笔记
void load_notes(const char *filename){
    char name[128],line[128],text[64];
    int step;
    snprintf(name,sizeof name,"%s.note",filename);
    FILE *f = fopen(name,"r");
    if (f==NULL) return;
    while(fgets(line,sizeof line,f)!=NULL){
        if (sscanf(line,"%d %63[^\n]",&step,text)!=2) continue; //这里不能用%63s，默认会把前面有空格的地方全部去掉，使用%63就好了
        if (step<1||step>CHESSLEN*CHESSLEN) continue;
        strcpy(notes[step-1],text); //将text复制到notes里面
    }
    fclose(f);

}
//写棋子
void play(char chessboard[CHESSLEN][CHESSLEN],int x ,int y,int color){
    chessboard[x][y] = color;
}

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

//只扫描一个点的方法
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

//新的四连判断，这次的四连不需要加上方向，内部已经考虑了
int count_fours(char chessboard[CHESSLEN][CHESSLEN],int x,int y){
    int start,step,total = 0;

    //四个方向
    for (int d =0;d<4;d++){
        int fours[8][4]; //这里表示储存已经出现的黑子的偏移
        int nf=0; //已经找到的四连的数量

        for (start =-4;start <= 0;start++){
            int nb = 0,no = 0,eo = 0,bad =0; //nb用来存黑子的数量；no用来存空格的数量，eo用来标记空格的位置，bad表示这个循环是否有效
            for (step =0;step<5;step++){
                int off = step+start; //起始位置
                int nx = x + off*dx[d];
                int ny = y + off*dy[d];

                if (!inside(nx,ny)) {
                    bad = 1;
                    break;
                } 
                if (chessboard[nx][ny]=='B') nb++;
                else if(chessboard[nx][ny]=='o') {
                    eo = off;
                    no ++;
                }
                else{
                    bad =1;
                    break;
                }
            }

            if (bad ==1||no!=1||nb!=4) continue; //不是目标的位置
            //假四检验，防止是六连
            {
                int o1 = start-1;
                int o2 = start+5;
                int n1x = x + o1*dx[d];
                int n2x = x + o2*dx[d];
                int n1y = y + o1*dy[d];
                int n2y = y + o2*dy[d];
                if (inside(n1x,n1y)&&chessboard[n1x][n1y]=='B') continue;
                if (inside(n2x,n2y)&&chessboard[n2x][n2y]=='B') continue;
            }

            //把这四个黑子放到chessfourhis里面存起来
            {
                int chessfourhis[4],cnt =0,k,i,repeat=0,same;

                for (step=0;step<5;step++){
                    int off = start + step;
                    if( off == eo) continue;
                    chessfourhis[cnt] = off;
                    cnt++;
                }

                //去掉重复的
                for (k=0;k<nf;k++){
                    same = 1;
                    for (i =0;i<4;i++){
                        if(fours[k][i]!=chessfourhis[i]){
                            same = 0;
                            break;
                        }
                    }
                    if(same){
                        repeat = 1;
                        break; 
                    }
                }
                //不重复的就写入数组
                if (!repeat){
                    for (i = 0;i<4;i++){
                        fours[nf][i]=chessfourhis[i];
                    }
                    nf ++;
                    total ++;
                }
            }
        }
    }
    return total;
}


//真正的活三
//四个格子里面三黑一空补上空格之后活四；补点不是禁手点（递归）
//depth表示递归的次数上限
int count_real_threes(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int depth){
    int d,start,step,total=0;
    (void) depth;

    for (d=0;d<4;d++){
        int threes[8][3];//用来放知道的三连偏移
        int real[8];//这个三有没有合法的补点
        int nt =0;//找到了几个三连（活三）

        for(start = -3;start<=0;start++){
            int nb =0,no =0,bad =0,eo=0;

            for(step=0;step<4;step++){
                int off = start + step;
                int nx = x + off*dx[d];
                int ny = y + off*dy[d];

                if (!inside(nx,ny)) {
                    bad = 1;
                    break;
                } 
                if (chessboard[nx][ny]=='B') nb++;
                else if(chessboard[nx][ny]=='o') {
                    eo = off;
                    no ++;
                }
                else{
                    bad =1;
                    break;
                }
            }
            if (bad == 1||nb!=3||no!=1) continue;
            //补上eo这个地方构成四连，看这个四连是不是活四
            //要求是这个四的两侧一定要是o，然后外面不能是B，否则就是多连了
            {
                int l = start -1;
                int r = start +4;
                int lx = x + l*dx[d];
                int ly = y + l*dy[d];
                int rx = x + r*dx[d];
                int ry = y + r*dy[d];

                if (!inside(lx,ly)||chessboard[lx][ly] != 'o') continue;
                if (!inside(rx,ry)||chessboard[rx][ry] != 'o') continue;

                int l2 = start -2;
                int r2 = start + 5;
                int l2x = x +l2*dx[d];
                int l2y = y + l2*dy[d];
                int r2x = x + r2*dx[d];
                int r2y = y + r2*dy[d];

                if (inside(l2x,l2y)&&chessboard[l2x][l2y]=='B') continue;
                if (inside(r2x,r2y)&&chessboard[r2x][r2y]=='B') continue;
            }

            //收集三个黑子的位置
            {
                int chessthreehis[3],cnt =0,k,i,repeat=0,same,found=-1;//found用来标记这个位置的补点的下标

                for (step=0;step<4;step++){
                    int off = start + step;
                    if( off == eo) continue;
                    chessthreehis[cnt] = off;
                    cnt++;
                }

                //去掉重复的
                for (k=0;k<nt;k++){
                    same = 1;
                    for (i =0;i<3;i++){
                        if(threes[k][i]!=chessthreehis[i]){
                            same = 0;
                            break;
                        }
                    }
                    if(same){
                        found = k;
                        break; 
                    }
                }
                //不重复的就写入数组
                if(found == -1){
                    found = nt;
                    for (i=0;i<3;i++) threes[nt][i] = chessthreehis[i];
                    real[nt] = 0;//先默认这里的都是禁手点（此时选出来的点都是不重复的可能的活三点，不考虑禁手）
                    nt++; 
                }

                if(real[found]) continue;

                {
                    int x0 = x + eo*dx[d];
                    int y0 = y + eo*dy[d];
                    if (!forbid_chess(chessboard,x0,y0,0)){
                        real[found] = 1;
                    }
                }
                //判断是不是禁手点，但是这里需要限制深度 depth表示已经使用了多少层
                // if(depth>=MAX_FORBID_DEPTH){
                //     int five = 0,over =0, dd; //直接判断，不再递归
                //     chessboard[x0][y0] = 'B';
                //     for (dd=0;dd<4;dd++){
                //         int nn = countchess(chessboard,x0,y0,dd);
                //         if (nn==5) five = 1;
                //         if (nn>=6) over = 1;
                //     }
                //     int ff =count_fours(chessboard,x0,y0);
                //     chessboard[x0][y0]='o';

                //     if (five) real[found] = 1;
                //     else if (over) real[found] = 0;
                //     else if (ff>=2) real[found]=0;
                //     else real[found] = 1;//三连判断不了，直接默认不是禁手
                // }
                // else{
                //     if (!forbid_chess(chessboard,x0,y0,depth+1)) {
                //         real[found]= 1;
                //     }
                // }
            }
        }
        //统计
        {
            int k;
            for (k=0;k<nt;k++) {
                if (real[k]) total++;
            }
        }
        if (total>=2) return total; //已经足够判断了就不需要再次判断了
    }
    return total;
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
    int cached;
    (void) depth;
    
    //对比缓存页是否有判断
    if (cache_find(chessboard,x,y,&cached)){
        cached_hit++;
        return cached;
    }

    //超出单次禁手判断就不判断了，认为这个点不是禁手点
    if (++forbid_calls > FORBID_BUDGET) {
        budget_hit =  1;
        return 0;
    } 

    chessboard[x][y]='B'; //统一使用复制之后清除，防止出现遗漏
    int three=0,four=0,five=0,over=0;
    int bad=0; //用来监控双四和三三
    int d,n; //d是方向，四个方向；n是连子数量
    for (d =0;d<4;d++){
        n = countchess(chessboard,x,y,d);
        if (n==5) five =1;
        if (n>=6) over++;
    }
    if (five) bad=0;
    else if (over) bad=1;
    else{
        three = count_real_threes(chessboard,x,y,depth);
        four=count_fours(chessboard,x,y);
        if (four>=2||three>=2) bad = 1;
    }
    // if (threelive>=2) return 1;
    chessboard[x][y] = 'o';//还原，因为判断四连的时候家里一个临时的子,注意前面不能直接返回，需要使用bad，因为直接返回会跳过这个还原
    
    if (!budget_hit) cache_put(chessboard,x,y,bad); //没超过边界的存到缓存里面去

    return bad;
}


//悔棋
//本质上可以使用play这个函数，把颜色改成o就可以了

/*机器下棋的算法*/
//搜索附近棋子的个数
//判断周围是否有棋子
int near_chess(char chessboard[CHESSLEN][CHESSLEN],int i, int j, int range){
    int di,dj;
    for (di = -range;di<=range;di++){
        for(dj = -range;dj<=range;dj++){
            int ni = i +di;
            int nj = j+dj;

            if (!inside(ni,nj)) continue; //不在界内直接跳过
            if(chessboard[ni][nj]!='o') return 1; //附近有棋子

        }
    }
    return 0; //周围没有棋子
}

int possible_position(char chessboard[CHESSLEN][CHESSLEN],int moves[225][3],int range,char color){
    int i ,j ,count=0;
    int chessnum=0;
    for (i=0;i<CHESSLEN;i++){
        for (j=0;j<CHESSLEN;j++){
            if (chessboard[i][j]!='o') chessnum =1 ;//表示有棋子
        }
    }
    //没有棋子的时候下正中间
    if(!chessnum){
        moves[0][0]=7;
        moves[0][1]=7;
        moves[0][2]=color;
        return 1;// 返回有一个棋子可以选择
    }

    for (i =0;i<CHESSLEN;i++){
        for(j=0;j<CHESSLEN;j++){
            //考虑空点，同时要求周围有棋子；这里两个if是用来判断这两个条件的，只要有一个不满足，就说明这是候选点
            if(chessboard[i][j]!='o') continue;
            if(!near_chess(chessboard,i,j,range)) continue; 
            //标记候选点
            moves[count][0]=i;
            moves[count][1]=j;
            moves[count][2]=color;
            count++;
        }
    }
    return count;
}

/*用来给单个点打分*/
int point_score(char chessboard[CHESSLEN][CHESSLEN],int x,int y,char color){
    int d,start,step;
    int score =0;

    if (chessboard[x][y]!='o') return 0; //对于不是空白的点打0分

    chessboard[x][y]=color;
    for (d=0;d<4;d++){ //四个方向
        for (start=-4;start<=0;start++){
            //统计这里的棋子的数量，分为自己的和对方的（包括出界的情况）
            int favor = 0;
            int opposite =0;
            for(step=0;step<5;step++){
                int nx = x+(start+step)*dx[d];
                int ny = y+(start+step)*dy[d];
                //超出范围不再考虑
                if(!inside(nx,ny)){
                    opposite=1;
                    break;
                }
                if(chessboard[nx][ny]==color) favor++;
                //else表示这里不是自己的棋子，同时不能是空格
                else if (chessboard[nx][ny]!='o') {
                    opposite =1;
                    break;
                }
            }
            //如果这次的选取不恰当（越界或者出现对方的子）
            if(opposite) continue;
            if (favor==5) score+=100000;
            else if (favor==4) score+=10000;
            else if (favor==3) score+=1000;
            else if (favor==2) score+=100;
            else score+=10;

        }
    }
    chessboard[x][y]='o'; //还原
    return score;
}

//用来决定先搜索哪一个，因此很粗糙
int se_order_score(char b[CHESSLEN][CHESSLEN],int x,int y,char me,char opp){
    int s=0,d,k;
    for (d = 0;d <4;d++){
        for (k = -2;k <= 2;k++){
            if (k==0) continue;
            int nx = x + k*dx[d];
            int ny = y + k*dy[d];
            if (!inside(nx,ny)) continue;
            if (b[nx][ny]==me) s+=(3-abs(k))*2; //用来记录自己的棋子在周围的2格之内的妻子数量，*2是因为比对手的重要
            if (b[nx][ny]==opp) s+=(3-abs(k));//用来记录棋子的数量，用减法表示远近的搜索的权重不一样
        }
    }
    return s;
}

//数不同类型的四（五个窗口）四子一空，黑漆排除会变长连的假四
int shape_count_fours(char b[CHESSLEN][CHESSLEN],int x,int y,char color){
    int d,start,step,total = 0;
    for (d=0;d<4;d++){
        int seen[8][4],ns =0;
        for (start = -4;start<=0;start++){
            int nb =0,no = 0,bad = 0,eo =0;
            for(step = 0;step<5;step++){
                int off= step+start;
                int nx = x+off*dx[d];
                int ny = y+off*dy[d];
                if (!inside(nx,ny)) {
                    bad = 1;
                    break;
                }
                if (b[nx][ny]==color) nb++;
                    else if (b[nx][ny]=='o'){
                    no++;
                    eo = off;
                    }  
                else{
                    bad = 1;
                    break;
                }
            }
            if (bad==1||nb!=4||no!=1) continue;

            if (color=='B'){
                int o1 = start-1;
                int o2 = start+5;
                int n1x = x+o1*dx[d];
                int n1y = y+o1*dy[d];
                int n2x = x+o2*dx[d];
                int n2y = y+o2*dy[d];
                if (inside(n1x,n1y)&&b[n1x][n1y]==color) continue;
                if (inside(n2x,n2y)&&b[n2x][n2y]==color) continue;
            }

            int cur[4],cnt=0;
            for (step = 0;step<5;step++){
                int off = start+step;
                if (off==eo) continue;
                cur[cnt++] = off;
            }
            int repeat = 0;
            int k,i;
            for (k = 0;k<ns;k++){
                int same = 1;
                for (i = 0;i<4;i++){
                    if (seen[k][i]!=cur[i]) {
                        same = 0;
                        break;
                    }
                }
                if (same){
                    repeat = 1;
                    break;
                }
            }
            if (!repeat){
                for (i = 0;i<4;i++){
                    seen[ns][i] = cur[i];
                }
                ns++;
                total++;
            }
        }
    }
    return total;
}

int shape_count_open_fours(char b[CHESSLEN][CHESSLEN],int x,int y,char color){
    int d,step,start,total = 0;
    for (d=0;d<4;d++){
        for (start= -3;start<=0;start++){
            int all = 1;
            for (step=0;step<4;step++){
                int nx = x+(start+step)*dx[d];
                int ny = y+(start+step)*dy[d];
                if(!inside(nx,ny)||b[nx][ny]!=color) {
                    all = 0;
                    break;
                }
            }
            if (!all) continue;
            {
                int l = start-1;
                int r = start+4;
                int lx = x+l*dx[d];
                int ly = y+l*dy[d];
                int rx = x+r*dx[d];
                int ry = y+r*dy[d];
                if (!inside(lx,ly)||b[lx][ly]!='o') continue;
                if (!inside(rx,ry)||b[rx][ry]!='o') continue;
                if (color =='B'){
                    int l2=start-2,r2=start+5;
                    int l2x=x+l2*dx[d],l2y=y+l2*dy[d];
                    int r2x=x+r2*dx[d],r2y=y+r2*dy[d];
                    if(inside(l2x,l2y)&&b[l2x][l2y]==color) continue;
                    if(inside(r2x,r2y)&&b[r2x][r2y]==color) continue; 
                }
                total++;
            }
        }
    }
    return total;
}

//数三的不同种类
void shape_count_threes(char b[CHESSLEN][CHESSLEN],int x,int y,char color,int *open_three,int *jump_three,int *sleep_three){
    int d,start,step;
    int ot = 0,jt =0 ,st = 0;//分别代表活三，跳三，眠三
    for(d = 0;d<4;d++){
        int seen[8][3],kind[8],ns = 0;
        for (start = -3;start <= 0;start++){
            int nb = 0,no = 0,bad = 0,eo = 0;
            for (step=0;step<4;step++){
                int off = step+start;
                int nx = x+off*dx[d];
                int ny = y+off*dy[d];
                if (!inside(nx,ny)) {
                    bad = 1;
                    break;
                }
                if (b[nx][ny]==color)nb++;
                else if (b[nx][ny]=='o') {
                    no++;
                    eo = off;
                } 
                else {
                    bad =1;
                    break;
                }
            }
            if (bad||nb!=3||no!=1) continue;

            int l = start -1;
            int r = start+4;
            int lx = x + l*dx[d];
            int ly = y + l*dy[d];
            int rx = x + r*dx[d];
            int ry = y + r*dy[d];
            if (inside(lx,ly)&&b[lx][ly]==color) continue;
            if (inside(rx,ry)&&b[rx][ry]==color) continue;//两边有相同颜色的子，说明不能放在三里面，应该放到四
            int l_open = (inside(lx,ly)&&b[lx][ly]=='o');
            int r_open = (inside(rx,ry)&&b[rx][ry]=='o');
            if (!l_open&&!r_open) continue; //两侧都有子，说明不能发展，不考虑

            int l_legal = l_open,r_legal = r_open;
            if (color=='B'){
                int l2x=x+(start-2)*dx[d],l2y=y+(start-2)*dy[d];
                int r2x=x+(start+5)*dx[d],r2y=y+(start+5)*dy[d];
                if(l_open&&inside(l2x,l2y)&&b[l2x][l2y]==color) l_legal=0; //黑棋构成长连，不用计入
                if(r_open&&inside(r2x,r2y)&&b[r2x][r2y]==color) r_legal=0;
            }
            int ways = l_legal+r_legal; //可以延伸的位置
            if (ways == 0) continue;
            int k;
            if (ways==2){
                if (eo==start+1||eo == start+2){
                    k = 3;//空子在中间位置，跳活三
                }
                else {
                    k= 2;//直连活三
                }
            }
            else k =1;//这个是眠三

            //去重
            int cur[3],cnt = 0;
            for (step=0;step<4;step++){
                int off = start + step;
                if (off==eo) continue;
                cur[cnt++] = off;
            }

            int idx=-1,k2,i;
            for (k2=0;k2<ns;k2++){
                int same = 1;
                for (i=0;i<3;i++){
                    if (seen[k2][i]!=cur[i]){
                        same=0;
                        break;
                    }
                }
                if (same){
                    idx = k2;
                    break;
                }
            }
            if (idx==-1){
                idx = ns;
                for (i=0;i<3;i++) seen[ns][i] = cur[i];
                kind[ns] = 0;
                ns++;
            }
            if (kind[idx]<k) kind[idx]=k; //保留更强的类别
        }
        {
            int i;
            for (i=0;i<ns;i++){
                if (kind[i]==3) jt++; //跳三
                else if (kind[i]==2) ot++; //直活三
                else if (kind[i]==1) st++;//眠三
            }
        }
    }
    *open_three = ot;
    *jump_three = jt;
    *sleep_three = st;
}


//数二：3格窗口2子 1 空，补上后连续3子open_two=活二数量，sleep_two=眠二数量
void shape_count_twos(char b[CHESSLEN][CHESSLEN],int x,int y,char color,int *open_two,int *sleep_two){
    int d,start,step;
    int otc=0,stc=0;
    for(d=0;d<4;d++){
        int seen[8][2],kind[8],ns=0;
        for(start=-2;start<=0;start++){
            int nb=0,no=0,bad=0,eo=0;
            for(step=0;step<3;step++){
                int off=start+step;
                int nx=x+off*dx[d],ny=y+off*dy[d];
                if(!inside(nx,ny)){bad=1;break;}
                if(b[nx][ny]==color) nb++;
                else if(b[nx][ny]=='o'){no++;eo=off;}
                else {bad=1;break;}
            }
            if(bad||nb!=2||no!=1) continue;

            int l=start-1,r=start+3;
            int lx=x+l*dx[d],ly=y+l*dy[d];
            int rx=x+r*dx[d],ry=y+r*dy[d];
            if(inside(lx,ly)&&b[lx][ly]==color) continue;
            if(inside(rx,ry)&&b[rx][ry]==color) continue;
            int l_open=(inside(lx,ly)&&b[lx][ly]=='o');
            int r_open=(inside(rx,ry)&&b[rx][ry]=='o');
            if(!l_open&&!r_open) continue;

            //防止把跳三的一部分重复算成活二
            if(l_open){
                int l2x=x+(start-2)*dx[d],l2y=y+(start-2)*dy[d];
                if(inside(l2x,l2y)&&b[l2x][l2y]==color) continue;
            }
            if(r_open){
                int r2x=x+(start+4)*dx[d],r2y=y+(start+4)*dy[d];
                if(inside(r2x,r2y)&&b[r2x][r2y]==color) continue;
            }

            int ways=l_open+r_open;
            int k=(ways==2)?2:1;   //2=活二，1=眠二

            int cur[2],cnt=0;
            for(step=0;step<3;step++){
                int off=start+step;
                if(off==eo) continue;
                cur[cnt++]=off;
            }
            int idx=-1,k2,i;
            for(k2=0;k2<ns;k2++){
                int same=1;
                for(i=0;i<2;i++) if(seen[k2][i]!=cur[i]){same=0;break;}
                if(same){idx=k2;break;}
            }
            if(idx==-1){
                idx=ns;
                for(i=0;i<2;i++) seen[ns][i]=cur[i];
                kind[ns]=0;
                ns++;
            }
            if(kind[idx]<k) kind[idx]=k;
        }
        { int i;
          for(i=0;i<ns;i++){
              if(kind[i]==2) otc++;
              else if(kind[i]==1) stc++;
          }
        }
    }
    *open_two=otc; *sleep_two=stc;
}

//加分
int shape_points(char b[CHESSLEN][CHESSLEN],int x,int y,char color){
    int fours,openf,ot,jt,st,open2,sleep2;
    int points =0;
    b[x][y] = color;
    //统计这里的活四，四的个数，各种三的个数
    fours = shape_count_fours(b,x,y,color);
    openf = shape_count_open_fours(b,x,y,color);
    shape_count_threes(b,x,y,color,&ot,&jt,&st);
    shape_count_twos(b,x,y,color,&open2,&sleep2);
    b[x][y] = 'o';

    if(openf>0) points=1000000;
    else if(fours>=2) points=500000;
    else if (fours>=1&&(ot+jt)>=1) points = 300000;
    else if ((ot+jt)>=2) points = 200000;
    else if(fours>=1) points=50000;
    else if((ot+jt)>=1) points=10000+2000*jt;
    else if(st>=1) points=1000+200*st;
    //累加二的情况
    points += 500*open2 + 50*sleep2;
    return points;
}


//利用nagamax算策略，粗排，未启用
int se_leaf_eval(char b[CHESSLEN][CHESSLEN],char me){
    char opp = (me=='B')?'W':'B';
    int moves[225][3];
    int n = possible_position(b,moves,2,me);
    int quick[225],t,a,pick;
    int best_me = 0,best_opp = 0;

    //粗排
    for (t=0;t<n;t++){
        quick[t] = 10*se_order_score(b,moves[t][0],moves[t][1],me,opp)+9*se_order_score(b,moves[t][0],moves[t][1],opp,me);
    }

    //保证前limit个是最大的
    int limit = (n<SE_LEAF_CONTAINERS)?n:SE_LEAF_CONTAINERS;
    for (a=0;a<limit;a++){
        pick = a;
        for (t=a+1;t<n;t++) if (quick[t]>quick[pick]) pick = t;
        if (pick!=a){
            //交换
            int temp= quick[a]; quick[a] = quick[pick] ;quick[pick] = temp;
            int tempx = moves[a][0]; moves[a][0] = moves[pick][0]; moves[pick][0] = tempx; 
            int tempy = moves[a][1]; moves[a][1] = moves[pick][1]; moves[pick][1] = tempy; 
        }
    }

    //只是对前面limit个进行计算
        for (t = 0;t<limit;t++){
        int xx = moves[t][0];
        int yy = moves[t][1];
        int p1 = point_score(b,xx,yy,me);
        int p2 = point_score(b,xx,yy,opp);
        int s1 = shape_points(b,xx,yy,me);
        int s2 = shape_points(b,xx,yy,opp);
        int v1 = p1 + 2*s1;   //局内测试得到
        int v2 = p2 + 2*s2;

        //黑棋的高分如果是长连（禁手），不能算成有效威胁
        if (best_me<v1){
            if (!(me=='B' && s1>=100000 && forbid_chess(b,xx,yy,0))) best_me = v1;
        }
        if (best_opp<v2){
            if (!(opp=='B' && s2>=100000 && forbid_chess(b,xx,yy,0))) best_opp = v2;
        }
    }
    return best_me-best_opp;
}
    // for (t = 0;t<limit;t++){
    //     int v1 = point_score(b,moves[t][0],moves[t][1],me);
    //     int v2 = point_score(b,moves[t][0],moves[t][1],opp);
    //     if (best_me<v1) best_me = v1;
    //     if (best_opp<v2) best_opp = v2;
    // }
    // return best_me-best_opp;   

//叶子评估前再往下搜索qdepth层，看看有没有必胜方案
int se_leaf_eval_q(char b[CHESSLEN][CHESSLEN],char me,int qdepth){
    char opp = (me=='B')?'W':'B';
    int moves[225][3];
    int n = possible_position(b,moves,2,me);
    int t,my_five = 0,opp_five = 0;
    int fx = -1,fy = -1;

    if (n<=0) return 0;

    for (t=0;t<n;t++){
        int x = moves[t][0];
        int y = moves[t][1];

        b[x][y] = me;
        int my_win = win_at(b,x,y,me);
        b[x][y]= 'o';
        if (my_win){
            if (!(me=='B'&&forbid_chess(b,x,y,0))){
                my_five++;
            }
        }
        b[x][y] = opp;
        int oppwin = win_at(b,x,y,opp);
        b[x][y] = 'o';
        if (oppwin){
            if (!(opp=='B' && forbid_chess(b,x,y,0))){
                opp_five++;
                fx = x; fy = y;
                if (opp_five >= 2) break;
            }
        }
    }
    if (my_five>0) return SE_WIN;
    if (opp_five>=2) return -SE_WIN;

    if (opp_five == 1){
        if (me=='B' && forbid_chess(b,fx,fy,0)) return -SE_WIN; //堵点是禁手，没法堵

        //无论还剩几层，先把这步必须堵的下出来
        b[fx][fy] = me;
        if (win_at(b,fx,fy,me)){
            b[fx][fy] = 'o';
            return SE_WIN;  //堵的同时自己成五
        }

        //层数用完时不再递归强制五链，直接静态评估堵完后的局面；否则继续递归检查后续强制五
        int val;
        if (qdepth <= 0) val = -se_leaf_eval(b,opp);
        else val = -se_leaf_eval_q(b,opp,qdepth-1);

        b[fx][fy] = 'o';
        return val;
    }
}

//depth 还要搜几层 
//alpha:我已经能保证的分数（下界）
//beta:对手能保证把我压到的分数（上界）
int se_negamax(char b[CHESSLEN][CHESSLEN],int depth,int alpha,int beta,char color){
    se_nodes++;

    //每256个点查一下时间
    if ((se_nodes%256)==0 &&clock()>se_deadline) {
        time_stop = 1;
        return 0;
    }

    //到叶子的底部就返回评估值
    if(depth == 0) return se_leaf_eval_q(b,color,2);

    char opp = (color=='B')?'W':'B';
    int moves[225][3];
    int n = possible_position(b,moves,2,color);

    if (n<=0) return 0;

    //排序保存前SE_MAX_MOVE个候选点
    int quick[225],t;
    for (t=0;t<n;t++){
        quick[t] = 10*point_score(b,moves[t][0],moves[t][1],color)+9*point_score(b,moves[t][0],moves[t][1],opp);
    }
    int limit = (n<SE_MAX_MOVE)?n:SE_MAX_MOVE;
    for (int a = 0;a<limit;a++){
        int pick = a;
        for (t=a+1;t<n;t++) if (quick[t]>quick[pick]) pick = t;
        if (pick!=a){
            //交换
            int temp= quick[a]; quick[a] = quick[pick] ;quick[pick] = temp;
            int tempx = moves[a][0]; moves[a][0] = moves[pick][0]; moves[pick][0] = tempx; 
            int tempy = moves[a][1]; moves[a][1] = moves[pick][1]; moves[pick][1] = tempy; 
        }
    }

    //禁手判断对前三层进行
    // int from_root = se_root_depth - depth; //离根节点的距离
    // int checks = (from_root<=2)?limit:2;
    // int checked = 0;
    
    //黑棋的每个候选都检查禁手
    int checks = limit;
    int checked = 0;

    int best = -SE_INF;
    for (int a=0;a<limit;a++){
        int x = moves[a][0];
        int y = moves[a][1];
        //禁手
        if (color =='B'&& checked<checks){
            checked++;
            if (forbid_chess(b,x,y,0)) continue;
        }

        b[x][y] = color;
        int value;
        if (win_at(b,x,y,color)) value = SE_WIN - depth; //越早获胜越好
        else value = - se_negamax(b,depth-1,-beta,-alpha,opp);//转换视角
        b[x][y] = 'o';

        //剪枝与截停
        if (value > best) best = value;
        if (best > alpha) alpha = best;
        if (alpha >= beta) break; 
        if (time_stop) return 0; //这一层直接放掉
    }
    return best;
}
//数一下字符串s中间p棋型的出现的次数（暂时不用）
int count_s(const char* s,const char* p){
    int c =0;
    int i,j;

    for (i=0;s[i]!='\0';i++){
        for (j = 0;p[j]!='\0';j++){
            if (s[i+j]!=p[j]) break; //对比这里的p是否在s之中
        }
        if (p[j] == '\0') c++;
    }
    return c; //返回出现的次数
}

//暂时不用
int line_pattenrs(const char* line){
    //棋盘的棋型，使用static就只要初始化一次
    static const char pats[][7] = {
        //使用1表示自己的子，使用0表示没有子，使用2表示对方的子或者是遇到边界
        "11111",                                      // 五连 
        "011110",                                     // 活四：两头都空 
        "011112", "211110", "11011", "10111", "11101", // 冲四 / 跳四 
        "01110", "010110", "011010",                   //* 活三 / 跳活三 
        "001112", "211100", "010112", "211010", "011012", "210110",
        "10011", "11001", "10101",                     //眠三
        "001100", "001010", "010100",                  // 活二 
        "000112", "211000", "001012", "210100", "010012", "210010", "10001" // 眠二 
        };
    static const int points[]={
        1000000,
        100000,
        10000,10000,10000,10000,10000,
        1000,1000,1000,
        100,100,100,100,100,100,
        100,100,100,
        10,10,10,
        1,1,1,1,1,1,1
    };
    int k ,score =0;
    int n = sizeof(pats)/sizeof(pats[0]); //有多少情况

    for (k = 0;k<n;k++){
        score += count_s(line,pats[k])*points[k];
    }
    return score;
}   

//一整个棋盘的分数估计（暂时不用）
int points_color(char board[CHESSLEN][CHESSLEN],char color){
    int score = 0;
    int d,i,j;

    for (d=0;d<4;d++){
        for (i=0;i<CHESSLEN;i++){
            for (j=0;j<CHESSLEN;j++){
                if (inside(i-dx[d],j-dy[d])) continue; //这个方向的前方一个子仍然在棋盘中间说明这个子不是扫描的起点
                
                char line[20];
                int len = 0;
                int cx = i,cy =j;
                
                line[len]='2';//表示一个端点
                len++;
                while (inside(cx,cy))
                {
                    char v = board[cx][cy];

                    if (v==color) line[len] = '1';//表示自己的棋子
                    else if (v == 'o') line[len] = '0' ;//表示空格
                    else line[len] = '2';//表示对手棋子
                    len++;
                    cx+=dx[d];
                    cy+=dy[d];
                }
                line[len]='2';//另一个端点
                len++;
                line[len]='\0';

                score+=line_pattenrs(line);
            }
        }
    }
    return score;
}

#define VCF_MAX_DEPTH 12
#define VCF_NODE_BUDGET 200000L
#define VCF_TIME_LIMIT 0.6
static long vcf_nodes =0;
static int vcf_stop = 0;
static clock_t vcf_deadline;

//可以加上VCF使用，针对薄弱点 类似于这个判断双四的代码
int find_five_points(char b[CHESSLEN][CHESSLEN],int x,int y,char color,int fp[][2]){
    int nf =0,d,start,step;
    for (d=0;d<4;d++){
        for (start=-4;start<=0;start++){
            int nb = 0,no = 0,eo = 0,bad =0;
            for (step=0;step<5;step++){
                int nx = x+(step+start)*dx[d];
                int ny = y+(step+start)*dy[d];
                if (!inside(nx,ny)){
                    bad = 1;
                    break;
                }
                if (b[nx][ny]==color) nb++;
                else if(b[nx][ny]=='o') {
                    no++;
                    eo=start+step;
                }
                else {
                    bad =1;
                    break;
                }
            }
            if (bad==1||nb!=4||no!=1) continue;
            int fx = x+eo*dx[d];
            int fy = y+eo*dy[d];
            int k,repeat=0;
            for (k = 0;k<nf;k++){
                if (fp[k][0]==fx&&fp[k][1]==fy) repeat =1;
            }
            if (repeat==1||nf>=8) continue; //这里连子可能是不会超过8个的
            if (color =='B'&&forbid_chess(b,fx,fy,0)) continue;

            fp[nf][0] = fx;
            fp[nf][1] = fy;
            nf++;
        }
    }
    return nf;
}

//看对手有没有一步获胜的方法
int vcf_win_now(char b[CHESSLEN][CHESSLEN],char color){
    int moves[225][3];
    int n = possible_position(b,moves,2,color);
    if (n<=0) return 0;
    for (int k =0;k<n;k++){
        int x = moves[k][0];
        int y = moves[k][1];
        b[x][y] = color;
        int win = win_at(b,x,y,color);
        b[x][y] = 'o';
        if (!win) continue;
        if (color == 'B'&&forbid_chess(b,x,y,0)) continue;
        return 1; //可以直接成五
    }
    return 0;//无法直接成五
}

//vcf函数
int vcf(char b[CHESSLEN][CHESSLEN],char color,int depth,int *px,int *py){
    if (depth<=0||vcf_stop) return 0;
    if (++vcf_nodes>VCF_NODE_BUDGET) {vcf_stop = 1;return 0;}
    if ((vcf_nodes%256==0)&&(clock()>vcf_deadline)) {vcf_stop = 1;return 0;}

    char opp = (color=='B')?'W':'B';
    int moves[225][3];
    int n = possible_position(b,moves,2,color);
    if (n<=0) return 0;

    int k;
    //一步获胜
    for (k = 0;k<n;k++){
        int x = moves[k][0];
        int y = moves[k][1];
        if (color == 'B'&&forbid_chess(b,x,y,0)) continue;
        b[x][y] = color;
        int win= win_at(b,x,y,color);
        b[x][y] = 'o';
        if (win){
            *px = x;
            *py = y;
            return 1;
        }
    }

    //枚举所有的成四
    for (k = 0;k<n;k++){
        int x = moves[k][0];
        int y = moves[k][1];
        if (color == 'B'&&forbid_chess(b,x,y,0)) continue;

        b[x][y] = color;
        int fp[8][2];
        int nf = find_five_points(b,x,y,color,fp);

        if (nf==0) {
            b[x][y] = 'o';
            continue;
        }

        if (vcf_win_now(b,opp)){
            b[x][y] = 'o';
            continue;//这个没有棋子能够拦住对方即将成五的情况
        }
        //双冲四，必胜
        if (nf>=2){
            b[x][y] =  'o';
            *px = x;
            *py = y;
            return 1;
        }

        //只有一个成五点，对手必堵
        {//剩下的这个点是对手是黑方同时我的刚好需要下在对手的禁手点
            int bx = fp[0][0];
            int by = fp[0][1];
            if (opp=='B'&&forbid_chess(b,bx,by,0)){
                b[x][y] = 'o';
                *px = x;
                *py = y;
                return 1;
            }
            b[bx][by] =opp;
            int ok =0;
            //对手没有获胜，我们进入后续递归，但这里只返回第一层
            if (!win_at(b,bx,by,opp)){
                ok = vcf(b,color,depth-1,px,py);
            }
            b[bx][by] = 'o';
            b[x][y] = 'o';
            if (ok==1){
                *px = x;
                *py = y;
                return 1;
            }
        }
    }
    return 0;
}

//ai下棋——输出一个结果表示是否有棋子可下，然后int* px,int*py都是使用指针进行传值（下棋的位置）
//depth 表示禁手程度
int ai_chess(char chessboard[CHESSLEN][CHESSLEN],char color,int* px,int* py,int depth){
    int moves[225][3];
    int n,k;
    int best=-1,bx=-1,by=-1,bestdist=0;
    char opposite; //对手的棋子颜色
    if (color=='B') opposite='W';
    else opposite = 'B';

    clock_t move_start = clock();

    forbid_calls = 0;//统计一次下棋决定的禁手判断
    budget_hit = 0;
    cached_hit = 0;
    n = possible_position(chessboard,moves,2,color);
    if (n<=0) return 0;
    // 自己可以一步取胜
    for (k=0;k<n;k++){
        int x = moves[k][0];
        int y = moves[k][1];
        chessboard[x][y]=color;
        int win=Win(chessboard,color);
        chessboard[x][y]='o';
        if (!win) continue;
        //黑棋要排除长连
        if (color=='B'&&forbid_chess(chessboard,x,y,depth)) continue;
        *px = x;
        *py = y;
        return 1;
    }

    // 堵住对手的五连
    for(k=0;k<n;k++){
        int x = moves[k][0];
        int y = moves[k][1];
        chessboard[x][y] = opposite;
        int win = Win(chessboard,opposite);
        chessboard[x][y] = 'o';
        if (!win) continue;
        //我是守方，在这里落子也要检查我的禁手
        if (color=='B'&&forbid_chess(chessboard,x,y,depth)) continue;
        //对手是黑棋时，长连对他是输棋，不用堵
        if (opposite=='B'&&forbid_chess(chessboard,x,y,depth)) continue;
        *px = x;
        *py = y;
        return 1;
    }

    //没有胜负，使用negamax，这里加上VCF判断

    {
        int vx = -1,vy = -1;
        vcf_nodes =0;//归零重置
        vcf_stop = 0;
        forbid_calls = 0;
        budget_hit = 0;
        vcf_deadline = move_start +(clock_t)(VCF_TIME_LIMIT*CLOCKS_PER_SEC);

        int got = vcf(chessboard,color,VCF_MAX_DEPTH,&vx,&vy);
        
        //如果VCF禁手打满可能是误判，因此只是使用没有打满的情况
        if( got && !budget_hit){
            *px = vx;
            *py = vy;
            return 1;//找到了VCF
        }

        //给后面的代码一个禁手判读的更新
        budget_hit = 0;
        forbid_calls = 0;

    }
    int quick[225],t;
    for(t=0;t<n;t++){
        quick[t] = 10*point_score(chessboard,moves[t][0],moves[t][1],color)+9*point_score(chessboard,moves[t][0],moves[t][1],opposite);
    
    }
    
    for (int a=0;a<n-1;a++){
        int pick = a;
        for (t=a+1;t<n;t++) if (quick[t]>quick[pick]) pick = t;
        if (pick!=a){
            int temp = quick[a]; quick[a] = quick[pick]; quick[pick] = temp;
            int tempx = moves[a][0]; moves[a][0] = moves[pick][0]; moves[pick][0] = tempx;
            int tempy = moves[a][1]; moves[a][1] = moves[pick][1]; moves[pick][1] = tempy;
        }
    }

    se_deadline = move_start + (clock_t)(3.0*CLOCKS_PER_SEC);  //三秒
    int bx2 = -1,by2 = -1;
    for (int depth=2; depth<=8; depth+=2){
        se_root_depth = depth;
        se_nodes = 0;
        time_stop = 0;

        int alpha = -SE_INF;
        int cx = -1, cy = -1, cv = -SE_INF;

        for (t=0;t<n && t<SE_ROOT_MOVES;t++){
            int x = moves[t][0];
            int y = moves[t][1];

            if (color =='B'&&forbid_chess(chessboard,x,y,depth)) continue;

            chessboard[x][y] = color;
            int value;
            if (win_at(chessboard,x,y,color)) value = SE_WIN;
            else value = -se_negamax(chessboard,depth-1,-SE_INF,-alpha,opposite);
            chessboard[x][y] = 'o';

            if (value>cv) {cv = value;cx =x;cy =y;}
            if (value>alpha) alpha = value;
            if (time_stop) break;
        }
        if (time_stop) break;
            bx2 = cx;
            by2 = cy;
        }
    if (bx2<0){
        //针对黑棋做禁手判断，保证一定合法
        if (color == 'B'){
            int found =0;
            for (t=0;t<n;t++){
                int x = moves[t][0];
                int y = moves[t][1];
                forbid_calls = 0;
                budget_hit = 0;
                if (forbid_chess(chessboard,x,y,0)||budget_hit) continue;
                bx2 = x;
                by2 = y;
                found = 1;
                break;
            }
            if (!found) return 0; //没有可以下的点了
        }
        //白棋无限制
        else {
            bx2 = moves[0][0];
            by2 = moves[0][1];
        }
    }
    //搜索了至少一层，有值，但是还是要检验是否为禁手
    else if(color =='B'){
        forbid_calls =0;
        budget_hit =0;
        if (forbid_chess(chessboard,bx2,by2,0)||budget_hit) {
            int found = 0;
            for (t= 0;t<n;t++){
                int x = moves[t][0];
                int y = moves[t][1];
                forbid_calls = 0;
                budget_hit = 0;
                if (forbid_chess(chessboard,x,y,0)||budget_hit) continue;
                bx2 = x;
                by2 = y;
                found = 1;
                break;
            }
            if (!found) return 0;
        }
    }
    *px = bx2;
    *py = by2;
    return 1;
    // if (bx2<0){
    //     bx2 = moves[0][0];
    //     by2 = moves[0][1]; 
    // }
    // *px = bx2;
    // *py = by2;
    // return 1;
}

int ai_chess_old(char chessboard[CHESSLEN][CHESSLEN],char color,int* px,int* py,int depth){
    int moves[225][3];
    int n,k;
    int best=-1,bx=-1,by=-1,bestdist=0;
    char opposite; //对手的棋子颜色
    if (color=='B') opposite='W';
    else opposite = 'B';

    forbid_calls = 0;//统计一次下棋决定的禁手判断
    budget_hit = 0;
    cached_hit = 0;
    n = possible_position(chessboard,moves,2,color);
    if (n<=0) return 0;
    // 自己可以一步取胜
    for (k=0;k<n;k++){
        int x = moves[k][0];
        int y = moves[k][1];
        chessboard[x][y]=color;
        int win=Win(chessboard,color);
        chessboard[x][y]='o';
        if (!win) continue;
        //黑棋要排除长连
        if (color=='B'&&forbid_chess(chessboard,x,y,depth)) continue;
        *px = x;
        *py = y;
        return 1;
    }

    // 堵住对手的五连
    for(k=0;k<n;k++){
        int x = moves[k][0];
        int y = moves[k][1];
        chessboard[x][y] = opposite;
        int win = Win(chessboard,opposite);
        chessboard[x][y] = 'o';
        if (!win) continue;
        //我是守方，在这里落子也要检查我的禁手
        if (color=='B'&&forbid_chess(chessboard,x,y,depth)) continue;
        //对手是黑棋时，长连对他是输棋，不用堵
        if (opposite=='B'&&forbid_chess(chessboard,x,y,depth)) continue;
        *px = x;
        *py = y;
        return 1;
    }

    //没有胜负，minmax
    for(k=0;k<n;k++){
        int x = moves[k][0];
        int y = moves[k][1];
        int attack,defend,score,dist;

        if (color=='B'&&forbid_chess(chessboard,x,y,depth)) continue;

        attack = point_score(chessboard,x,y,color);
        defend = point_score(chessboard,x,y,opposite);
        score = 10*attack+9*defend;
        dist = abs(x-7)+abs(y-7);
        
        //分散式点统计，采用了棋型判断
        // chessboard[x][y] = color;
        // attack =  points_color(chessboard,color);
        // defend = points_color(chessboard,opposite);
        // score = 10*attack+9*defend;
        // chessboard[x][y] = 'o';
        if(bx == -1||score>best||(score==best&&dist<bestdist)){
            bx = x;
            by = y;
            best =score;
            bestdist = dist;
        }
    }
    printf("[debug] forbid_calls=%ld, cached_hit=%d\n", forbid_calls, cached_hit); //调试用
    if (bx == -1) return 0; //前面都没有进入，表示没有可以下子的地方

    *px = bx;
    *py = by;
    return 1;
}


int save_game(const char* filename,int count){
    FILE *fptr;
    fptr = fopen(filename,"w");
    if(fptr==NULL){
        perror("Error no openning file:");
        return 0;
    }
    for (int k=0;k<count;k++){
        fprintf(fptr,"%d %d %c\n",chesshistory[k][0],chesshistory[k][1],chesshistory[k][2]);
    }
    fclose(fptr);
    return 1;
}

//直接加载到chesshistory里面去
int load_game(const char* filename,char chessboard[CHESSLEN][CHESSLEN],int* count){
    FILE *fptr;
    fptr = fopen(filename,"r");
    if (fptr==NULL){
        perror("Load game:");
        return -1;
    }

    char tmp[CHESSLEN][CHESSLEN];//用来临时对比的
    int a,b;
    clear_board(tmp);


    int n=0;//已经读取的步数
    int ok =1;
    char line[128];//临时用来写的区域

    while(fgets(line,sizeof line,fptr)!=NULL){
        int x,y;
        char c;

        //解析文件判断
        if (sscanf(line,"%d %d %c",&x,&y,&c)!=3) ok =0;
        else if (!inside(x,y)) ok=0;
        else if (n>=CHESSLEN*CHESSLEN) ok =0;
        else if (c != ((n%2==0)?'B':'W')) ok =0; //对于不是交替落子的情况
        else if (tmp[x][y]!='o') ok =0;
        else {
            tmp[x][y] = c;
            chesshistory[n][0] = x;
            chesshistory[n][1] = y;
            chesshistory[n][2] = c;
            n++;
        }    
    }

    fclose(fptr);
    //清除历史记录chesshistory
    if (!ok||n==0) {
        printf("The file \"%s\" is damaged.\n",filename);
        clear_history();
        return -1;
    }
    
    //全部都符合，写入棋盘
    for (a=0;a<CHESSLEN;a++){
        for (b=0;b<CHESSLEN;b++){
            chessboard[a][b] = tmp[a][b];
        }
    }

    *count = n;
    color = (n%2==0)?'B':'W';
    return n;
}

//
void replay_game(int count){
    if (count<=0){
        printf("There is no move in this game.\n");
        return;
    }
    char board[CHESSLEN][CHESSLEN];
    int step=0; //已经走了的步数
    while(1){
        int a,b,k;

        //重建棋盘到step
        clear_board(board);
        for (k=0;k<step;k++){
            if(chesshistory[k][0]== NO_MOVE)break;
            board[chesshistory[k][0]][chesshistory[k][1]] = chesshistory[k][2];
        }
        drawChess(board);

        if (step>0){
            printf("Move %d:%c at (%d %d)\n",step,chesshistory[step-1][2],chesshistory[step-1][0],chesshistory[step-1][1]);
            printf("Note:%s\n",notes[step-1][0]!='\0'?notes[step-1]:"(None)");
        }
        else{
            printf("Start position.\n");
        }

        if(step==count){
            if(Win(board,'B')) printf("Result: B has won!\n");
            else if (Win(board,'W')) printf("Result: W has won!\n");
            else if (count==CHESSLEN*CHESSLEN) printf("Result: W has won (board full)!\n");
            else printf("Result: end of the game.\n");
        }

        printf("\n[n]ext [b]ack [m]ark [q]uit:");
        char cmd;
        if (scanf(" %c",&cmd)!=1) return;
        if (cmd == 'q') break;
        else if (cmd=='b') {
            if (step>0) step--;
        }
        else if (cmd=='n') {
            if (step<count) step++;
        }
        else if (cmd == 'm') {
            if (step==0) {
                printf("There is no move to make notes.\n");
                continue;
            }
            printf("Note for move %d:(no more than 63 chars):\n",step);

            int ch;
            while((ch=getchar())!=EOF&&ch!='\n'); //清除多余的换行符号
            if(fgets(notes[step-1],64,stdin)!=NULL){
                int len = strlen(notes[step-1]); //获取这一行的长度，去掉最后的\n，改成\0
                if (len>0 &&notes[step-1][len-1]=='\n') notes[step-1][len-1] = '\0';
            }
        } 
    }
}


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
    int mode,side ;//选择人机对战还是人人对战
    char ai,human;
    //输入保护
    while(1){
        printf("Please choose the mode(input the number):\n1:human vs human\n2:human vs ai\n3:review\n");
        int result = scanf(" %d",&mode);
        if (result !=1){
                printf("The input is invalid,please input right information of the mode.\n");
                int ch;
                //防止在linux中间按下ctrl+D使得后面出现EOF的情况导致的死循环，后面也是一样的
                if((ch=getchar())==EOF){
                    printf("Input closed.");
                    return 0;
                }
                while((ch=getchar())!=EOF&&ch!='\n'); //遇到不合法的输入，使用getchar清空输入框（stdin）
                continue;
            }
        else if (mode!=1&&mode!=2&&mode!=3){
            printf("please input the right number.\n");
            continue;
        }
        else break;
    }

    if (mode ==3){
        while(1){
            char filename[100];
            printf("Please input the file to review(*.txt):\n");
            if (scanf(" %99s",filename)!=1) break;

            count = 0;
            clear_history();
            clear_notes();
            if (load_game(filename,chessboard,&count)<0){
                printf("Review failed,please check the file.");
            }
            else {
                load_notes(filename);
                printf("%d moves loaded.\n",count);
                replay_game(count);
                save_notes(filename,count);
            }

            printf("Review anthor game?(y/n)\n");
            char again;
            if (scanf(" %c",&again)!=1) break;
            if (again != 'y') break; 
        }
        return 0;
    }

    if (mode==2){
        while(1){
            printf("Please choose your side(input the number):\n1:You are B(black)\n2:You are W(white)\n");
            int result = scanf(" %d",&side);
        if (result !=1){
                printf("The input is invalid,please input right information of the your choice.\n");
                int ch;
                //防止在linux中间按下ctrl+D使得后面出现EOF的情况导致的死循环，后面也是一样的
                if((ch=getchar())==EOF){
                    printf("Input closed.");
                    return 0;
                }
                while((ch=getchar())!=EOF&&ch!='\n'); //遇到不合法的输入，使用getchar清空输入框（stdin）
                continue;
            }
        else if (side!=1&&side!=2){
            printf("please input the right number.\n");
            continue;
        }
        else break;
        }
    }
    
    if(mode==2){
        if(side == 1){
            ai ='W';
            human = 'B';
        }
        else {
            ai ='B';
            human = 'W';
        }
    }

    char state = 'y';
    color = 'B';
    while (state =='y'){
        if(mode == 2&&color == ai){
            int ax,ay;
            printf("AI is thinking...\n");
            if(!ai_chess(chessboard,color,&ax,&ay,0)){
                printf("there is no legal position for ai.");
                break;
            }

            printf("AI set the chess at(%d,%d)\n",ax,ay);
            chessboard[ax][ay]=color;
            drawChess(chessboard);

            chesshistory[count][0]=ax;
            chesshistory[count][1]=ay;
            chesshistory[count][2]=color;
            count++;
            
            if (Win(chessboard,color)){
                printf("AI(%c) wins the game.\n",color);
                break;
            }
            if (count==CHESSLEN*CHESSLEN){
                printf("The chess table is full, White chess win.\n");
                break;
            }
            if (color =='B') color ='W';
            else color = 'B';
            continue;
        }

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
                //防止在linux中间按下ctrl+D使得后面出现EOF的情况导致的死循环（12.2）
                if((ch=getchar())==EOF){
                    printf("Input closed.");
                    return 0;
                }
                while((ch=getchar())!=EOF&&ch!='\n'); //遇到不合法的输入，使用getchar清空输入框（stdin）
                continue;
            }
            if (x==-1&&y==-1){ //表示悔棋
                if (mode==2){
                    if (count<2){
                        printf("There is no chess to undo.\n");
                        continue;
                    }
                    undo = 2;
                }
                else{
                    if (count ==0){
                    printf("There is no chess to undo.\n");
                    continue;  //继续回到输入坐标的代码
                    }
                undo = 1; //表示正常悔棋
                }
                break;
                
            }

            if (x>=CHESSLEN||x<0||y>=CHESSLEN||y<0){
                printf("The position is out of range, please input again.\n");
                continue;
            }
            if (chessboard[x][y]!='o'){
                printf("There has been an chess already, please input again.\n");
                continue;
            }

            forbid_calls = 0;
            if (color =='B'&&forbid_chess(chessboard,x,y,depth)){
                printf("This is not permitted due to the rule, please input the right position.\n");
                continue;
            }
            break; //这里表示排除了悔棋，排除了越界以及有子的正常情况
        }

        //悔棋
        if(undo>0){
            int k;
            for (k=0;k<undo;k++){
                count--;
                play(chessboard,chesshistory[count][0],chesshistory[count][1],'o');
            }
            drawChess(chessboard);
            if (mode ==2){
                color = human;
            }
            else{
                color = chesshistory[count][2];
            }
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
            break;
        }
        if (count==CHESSLEN*CHESSLEN){
            printf("The chess table is full, White chess win.\n");
            break;
        }
        // printf("Do you want to play for another time:y/n \n");
        // scanf(" %c",&state);
        if (color == 'W')
        color = 'B';
        else 
        color = 'W';
    }
    printf("Thank you.");
    printf("do you want to save this game?(y/n):\n");
    char answer;
    char filename[100];
    scanf(" %c",&answer);
    if (answer=='y') {
        printf("Please input the name of the file(*.txt)(no more than 99 words):\n");
        scanf(" %99s",filename);
        char cover='y'; //默认保存
        FILE *check = fopen(filename,"r"); 
        if(check!=NULL){
            fclose(check);
            printf("File \"%s\" already exists.Do you want to cover it?(y/n)",filename);
            scanf(" %c",&cover);
        }
        if(cover=='y'){
            if(save_game(filename,count)) printf("Saved to \"%s\".\n",filename);
        }
        else printf("Cancelled. File not saved.\n");
    }
    
    return 0;
}

///三三
// 补之前（6 格窗口）      补之后（活四）
// o o B B B o      →     o B B B B o
// o B B B o o      →     o B B B B o
// o B o B B o      →     o B B B B o
// o B B o B o      →     o B B B B o