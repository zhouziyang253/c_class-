#include "chess.h"

//用来判断五连和长连的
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

//四连判断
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
//depth表示递归的次数上限,这里已经弃用(void)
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
                int chessthreehis[3],cnt =0,k,i,same,found=-1;//found用来标记这个位置的补点的下标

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

//留出depth考虑更加完整的假三情况（12.1）,已弃用(void)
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
    chessboard[x][y] = 'o';//还原，因为判断四连的时候家里一个临时的子,注意前面不能直接返回，需要使用bad，因为直接返回会跳过这个还原
    
    if (!budget_hit) cache_put(chessboard,x,y,bad); //没超过边界的存到缓存里面去

    return bad;
}