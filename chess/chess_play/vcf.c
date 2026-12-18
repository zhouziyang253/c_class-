#include "chess.h"

//可以加上VCF使用，针对薄弱点 类似于判断双四的代码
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
