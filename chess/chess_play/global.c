#include "chess.h"

/* 搜索状态 */
int se_root_depth = 0;//用来记录深度
long se_nodes = 0; //搜索了多少个点
int time_stop = 0; //时间到了吗？
clock_t se_deadline; //截止时间
long forbid_calls = 0; //统计调用次数

//缓存
int cache_used[CACHE_SIZE]; //缓存页有没有被使用
int cache_x[CACHE_SIZE]; //缓存页存的x坐标
int cache_y[CACHE_SIZE]; //缓存页存的y坐标
int cache_val[CACHE_SIZE]; //这个是判断这个点(x,y)是否是禁点
int cache_board[CACHE_SIZE][CHESSLEN][CHESSLEN]; //这个缓存页中间的棋盘
int cache_next = 0; //下一次写在哪一页缓存
int budget_hit = 0;//是否真的超出了预算
int cached_hit = 0;//缓存使用的次数（调试用）

//方向
int dx[4] ={0,-1,1,1}; //四个方向的x变化
int dy[4] ={1,0,1,-1}; //四个方向的y变化
//d=0，横向向右； d =1，竖直向上； d=2时，向右下角； d=3，右上角。

//棋谱和笔记
char notes[CHESSLEN*CHESSLEN][64]; //用来写笔记
int chesshistory[225][3]; //记录每一步的x、y和颜色

//全局临时变量
int i,j; //循环用的变量
char color; //当前轮到哪一方下
int s,t,r,l; //判断胜负时各方向用的标记

//VCF状态
long vcf_nodes = 0; //VCF搜索了多少个点
int vcf_stop = 0; //VCF是否提前停止
clock_t vcf_deadline; //VCF的截止时间
