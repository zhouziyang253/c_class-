#include "chess.h"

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

//ai下棋——输出一个结果表示是否有棋子可下，然后int* px,int*py都是使用指针进行传值（下棋的位置）
//depth 表示禁手程度
int ai_chess(char chessboard[CHESSLEN][CHESSLEN],char color,int* px,int* py,int depth){
    int moves[225][3];
    int n,k;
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
}
