#include "chess.h"

//搜索附近棋子是否有棋子可以落下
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

//搜索附近棋子的个数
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

//用来给单个点打分，基础判分，用来看有几个子在路径上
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

//用来决定先搜索哪一个，因此很粗糙，周围有多少棋子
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

//数活四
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

//加棋型判断分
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

//利用nagamax算策略，粗排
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

//叶子评估前再往下搜索qdepth层，看看有没有必胜方案，没有的话直接转se_leaf_eval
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
    return se_leaf_eval(b, me);
}

