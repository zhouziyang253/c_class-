#include "chess.h"

//清理笔记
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

//清理棋子历史
void clear_history(void){
    int k;
    for (k = 0;k<CHESSLEN*CHESSLEN;k++){
        chesshistory[k][0]=NO_MOVE;
        chesshistory[k][1]=NO_MOVE;
        chesshistory[k][2]='o';
    }
}

//保存游戏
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

//复盘游戏
void replay_game(int count){
    if (count<=0){
        printf("There is no move in this game.\n");
        return;
    }
    char board[CHESSLEN][CHESSLEN];
    int step=0; //已经走了的步数
    while(1){
        int k;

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

