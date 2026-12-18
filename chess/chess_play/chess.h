#ifndef CHESS_H
#define CHESS_H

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
#define VCF_MAX_DEPTH 12
#define VCF_NODE_BUDGET 200000L
#define VCF_TIME_LIMIT 0.6


extern int cache_next; //下一次写在哪一页缓存
extern int budget_hit;//是否真的超出了预算
extern int cached_hit;//缓存使用的次数（调试用）
extern int dx[4];
extern int dy[4];

extern int se_root_depth;//用来记录深度
extern long se_nodes; //搜索了多少个点
extern int time_stop; //时间到了吗？
extern clock_t se_deadline; //截止时间 
extern long forbid_calls; //统计调用次数

extern int cache_used[CACHE_SIZE];
extern int cache_x[CACHE_SIZE];
extern int cache_y[CACHE_SIZE];
extern int cache_val[CACHE_SIZE]; //这个是判断这个点(x,y)是否是禁点
extern int cache_board[CACHE_SIZE][CHESSLEN][CHESSLEN]; //这个缓存页中间的棋盘

extern char notes[CHESSLEN*CHESSLEN][64]; //用来写笔记
extern int chesshistory[225][3]; /*这个地方使用三维数组，0，1分别存xy；2存颜色*/
extern int i,j;
extern char color;
extern int s,t,r,l;
extern long vcf_nodes;
extern int vcf_stop;
extern clock_t vcf_deadline;

//笔记的三个函数（复盘使用）
void clear_notes(void);
void save_notes(const char *filename,int count);
void load_notes(const char *filename);


//找有没有满足条件的缓存页
int cache_find(char board[CHESSLEN][CHESSLEN],int x,int y,int *val);

//写入缓存页
void cache_put(char board[CHESSLEN][CHESSLEN],int x,int y,int val);

//数四
int count_fours(char chessboard[CHESSLEN][CHESSLEN],int x,int y);

//数活三
int count_real_threes(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int depth);

//判断禁手
int forbid_chess(char chessboard[CHESSLEN][CHESSLEN],int x, int y,int depth);

//判断是否在棋盘中间
int inside(int x, int y);

//返回连续的棋子数量，用于判断禁手长连
int countchess(char chessboard[CHESSLEN][CHESSLEN],int x,int y,int d);

//用来给单个点打分，基础判分，用来看有几个子在路径上
int point_score(char chessboard[CHESSLEN][CHESSLEN],int x,int y,char color);

//用来决定先搜索哪一个，因此很粗糙，周围有多少棋子
int se_order_score(char b[CHESSLEN][CHESSLEN],int x,int y,char me,char opp);

//数不同类型的四（五个窗口）四子一空，黑漆排除会变长连的假四
int shape_count_fours(char b[CHESSLEN][CHESSLEN],int x,int y,char color);

//数活四
int shape_count_open_fours(char b[CHESSLEN][CHESSLEN],int x,int y,char color);
//数三的不同种类
void shape_count_threes(char b[CHESSLEN][CHESSLEN],int x,int y,char color,int *open_three,int *jump_three,int *sleep_three);

//数二：3格窗口2子 1 空，补上后连续3子open_two=活二数量，sleep_two=眠二数量
void shape_count_twos(char b[CHESSLEN][CHESSLEN],int x,int y,char color,int *open_two,int *sleep_two);
//加棋型判断分
int shape_points(char b[CHESSLEN][CHESSLEN],int x,int y,char color);

//利用nagamax算策略，粗排
int se_leaf_eval(char b[CHESSLEN][CHESSLEN],char me);

//叶子评估前再往下搜索qdepth层，看看有没有必胜方案，没有的话直接转se_leaf_eval
int se_leaf_eval_q(char b[CHESSLEN][CHESSLEN],char me,int qdepth);


//判断坐标是否在棋盘中间
int inside(int x, int y);

//画棋盘
void drawChess( char chessboard[CHESSLEN][CHESSLEN]);

//清理棋盘
void clear_board(char chessboard[CHESSLEN][CHESSLEN]);

//落棋子
void play(char chessboard[CHESSLEN][CHESSLEN],int x ,int y,int color);

//判断胜利，这里是四个方向全盘扫描，早期版本，性能一般
int rowWin (char chessboard[CHESSLEN][CHESSLEN],char color);
int lineWin (char chessboard[CHESSLEN][CHESSLEN],char color);
int tiltWin (char chessboard[CHESSLEN][CHESSLEN],char color);
int stiltWin(char chessboard[CHESSLEN][CHESSLEN],char color);
int Win(char chessboard[CHESSLEN][CHESSLEN],char color);

//判断胜利，只扫描一个点的方法，后续版本
int win_at (char b[CHESSLEN][CHESSLEN],int x,int y,char color);

int possible_position(char chessboard[CHESSLEN][CHESSLEN],int moves[225][3],int range,char color);

int se_negamax(char b[CHESSLEN][CHESSLEN],int depth,int alpha,int beta,char color);
int ai_chess(char chessboard[CHESSLEN][CHESSLEN],char color,int* px,int* py,int depth);

int find_five_points(char b[CHESSLEN][CHESSLEN],int x,int y,char color,int fp[][2]);
int vcf_win_now(char b[CHESSLEN][CHESSLEN],char color);
int vcf(char b[CHESSLEN][CHESSLEN],char color,int depth,int *px,int *py);

void clear_history(void);
int save_game(const char* filename,int count);
int load_game(const char* filename,char chessboard[CHESSLEN][CHESSLEN],int* count);
void replay_game(int count);
#endif