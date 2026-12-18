#include "chess.h"

int main(void){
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
    char ai='W',human='B';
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
        if (color == 'W')
        color = 'B';
        else 
        color = 'W';
    }
    printf("Thank you.");
    printf("do you want to save this game?(y/n):\n");
    char answer = 'n';
    char filename[100] = "";
    if (scanf(" %c", &answer) != 1) answer = 'n';
    if (answer == 'y') {
        printf("Please input the name of the file(*.txt)(no more than 99 words):\n");
        if (scanf(" %99s", filename) != 1) {
            printf("Cancelled. File not saved.\n");
            return 0;
        }
        char cover = 'y'; //默认保存
        FILE *check = fopen(filename, "r");
        if (check != NULL) {
            fclose(check);
            printf("File \"%s\" already exists.Do you want to cover it?(y/n)", filename);
            if (scanf(" %c", &cover) != 1) cover = 'n';
        }
        if (cover == 'y') {
            if (save_game(filename, count)) printf("Saved to \"%s\".\n", filename);
        }
        else printf("Cancelled. File not saved.\n");
    }
    
    return 0;
}
