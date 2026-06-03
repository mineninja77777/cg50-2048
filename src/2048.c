#include <fxcg/display.h>
#include <fxcg/keyboard.h>
#include <string.h>
#include <fxcg/misc.h>
#include <stdio.h>
#include <fxcg/rtc.h>
#include <stdbool.h>
#include <time.h>
#include <fxcg/heap.h>
#include <stdlib.h>
#include <math.h>

#define wh 0xffff // blank

#define btan 0xbd74
#define ftan 0xcdf6 // front and background colours
#define btxt 0x736c
#define wtxt 0xf7bd // white and black text

#define c1 0xef1a // 2
#define c2 0xeef8 // 4
#define c3 0xed8f // 8
#define c4 0xf4ac // 16
#define c5 0xf3ec // 32
#define c6 0xf2e7 // 64
#define c7 0xee8d // 128
#define c8 0xee4c // 256
#define c9 0xee2a // 512
#define c10 0xee28 // 1024
#define c11 0xfe64 // 2048

// 384×216 display
// so 200x200 for playing square works
// each thing can be 40x40; with 8px gaps

/*{2,2,2,2},
    {2,1,2,4},
    {2,2,1,1},
    {2,2,2,1}*/

int key;

int board[4][4] = {
    {1,1,1,1},
    {1,1,1,1},
    {1,1,1,1},
    {1,1,1,1}
};

int colors[12] = {ftan,c1,c2,c3,c4,c5,c6,c7,c8,c9,c10,c11};

// shamelessly stolen from https://prizm.cemetech.net/Useful_Routines/Plot/ and https://prizm.cemetech.net/Useful_Routines/FillArea/ ; thank you ProgrammerNerd
void plot(unsigned x,unsigned y,unsigned short color, unsigned short*s){
    s+=(y*384)+x;
    *s=color;
}

void fillArea(unsigned x,unsigned y,unsigned w,unsigned h,unsigned short color, unsigned short*s){
    s+=(y*384)+x;
    while(h--){
        unsigned w2=w;
        while(w2--)
            *s++=color;
        s+=384-w;
    }
}

void render() {
    Bdisp_AllClr_VRAM();
    unsigned short*s=(unsigned short*)GetVRAMAddress();
    plot(0,0,btxt,s);
    plot(383,215,btxt,s);


    // draw outer thing
    fillArea(92, 8, 200, 200, btan, s);
    // try round corners -- hardcoded
    // top left
    plot(92, 8, wh, s);
    plot(93, 8, wh, s);
    plot(94, 8, wh, s);
    plot(95, 8, wh, s);
    plot(92, 9, wh, s);
    plot(93, 9, wh, s);
    plot(92, 10, wh, s);
    plot(92, 11, wh, s);
    
    // top right
    plot(288, 8, wh, s);
    plot(289, 8, wh, s);
    plot(290, 8, wh, s);
    plot(291, 8, wh, s);
    plot(290, 9, wh, s);
    plot(291, 9, wh, s);
    plot(291, 10, wh, s);
    plot(291, 11, wh, s);

    // bottom left
    plot(92, 204, wh, s);
    plot(92, 205, wh, s);
    plot(92, 206, wh, s);
    plot(93, 206, wh, s);
    plot(92, 207, wh, s);
    plot(93, 207, wh, s);
    plot(94, 207, wh, s);
    plot(95, 207, wh, s);

    // bottom right
    plot(291, 204, wh, s);
    plot(291, 205, wh, s);
    plot(290, 206, wh, s);
    plot(291, 206, wh, s);
    plot(288, 207, wh, s);
    plot(289, 207, wh, s);
    plot(290, 207, wh, s);
    plot(291, 207, wh, s);

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            fillArea(100 + 48*i, 16 + 48*j, 40, 40, colors[(32 - __builtin_clz(board[j][i]) - 1) < 12 ? (32 - __builtin_clz(board[j][i]) - 1) : 11], s);
            if (board[j][i] == 1) { continue; }

            char buffer[4];
            itoa(board[j][i], (unsigned char*)buffer);

            int x = 0;
            int y = 0;
            PrintMini(&x, &y, buffer, 0x02, 0xFFFFFFFF, 0, 0, board[j][i] == 2 || board[j][i] == 4 ? btxt : wtxt, 0, 0, 0);
            x = 100 + 48*i + (40 - x)/2;
            y = 16 + 48*j - 11;
            PrintMini(&x, &y, buffer, 0x02, 0xFFFFFFFF, 0, 0, board[j][i] == 2 || board[j][i] == 4 ? btxt : wtxt, 0, 1, 0);
        }
    }
}

bool shiftLeft() {
    bool didAnything = false;
    for (int j = 0; j < 4; j++) {
        int lastMerge = -1;
        int metaI = 0;
        while (metaI < 4) {
            int i = metaI++;
            while (i > 0 && i > lastMerge) {
                if (board[j][i] == 1) { i--; continue; }
                if (board[j][i] == board[j][i-1] && i -1 != lastMerge) {
                    // merge
                    didAnything = true;
                    board[j][i-1] = 2*board[j][i];
                    board[j][i] = 1;
                    lastMerge = i-1;
                } else if (board[j][i-1] == 1) {
                    // just move
                    didAnything = true;
                    board[j][i-1] = board[j][i];
                    board[j][i] = 1;
                }
                i--;
            }
        }
    }
    return didAnything;
}

bool shiftRight() {
    bool didAnything = false;
    for (int j = 0; j < 4; j++) {
        int lastMerge = 4;
        int metaI = 3;
        while (metaI >= 0) {
            int i = metaI--;
            while (i < 3 && i < lastMerge) {
                if (board[j][i] == 1) { i++; continue; }
                if (board[j][i] == board[j][i+1] && i + 1 != lastMerge) {
                    // merge
                    board[j][i+1] = 2*board[j][i];
                    board[j][i] = 1;
                    lastMerge = i+1;
                    didAnything = true;
                } else if (board[j][i+1] == 1) {
                    // just move
                    board[j][i+1] = board[j][i];
                    board[j][i] = 1;
                    didAnything = true;
                }
                i++;
            }
        }
    }
    return didAnything;
}

bool shiftUp() {
    bool didAnything = false;
    for (int i = 0; i < 4; i++) {
        int lastMerge = -1;
        int metaJ = 0;
        while (metaJ < 4) {
            int j = metaJ++;
            while (j > 0 && j > lastMerge) {
                if (board[j][i] == 1) { j--; continue; }
                if (board[j][i] == board[j-1][i] && j -1 != lastMerge) {
                    // merge
                    board[j-1][i] = 2*board[j][i];
                    board[j][i] = 1;
                    lastMerge = j-1;
                    didAnything = true;
                } else if (board[j-1][i] == 1) {
                    // just move
                    board[j-1][i] = board[j][i];
                    board[j][i] = 1;
                    didAnything = true;
                }
                j--;
            }
        }
    }
    return didAnything;
}

bool shiftDown() {
    bool didAnything = false;
    for (int i = 0; i < 4; i++) {
        int lastMerge = 4;
        int metaJ = 3;
        while (metaJ >= 0) {
            int j = metaJ--;
            while (j < 3 && j < lastMerge) {
                if (board[j][i] == 1) { j++; continue; }
                if (board[j][i] == board[j+1][i] && j + 1 != lastMerge) {
                    // merge
                    board[j+1][i] = 2*board[j][i];
                    board[j][i] = 1;
                    lastMerge = j+1;
                    didAnything = true;
                } else if (board[j+1][i] == 1) {
                    // just move
                    board[j+1][i] = board[j][i];
                    board[j][i] = 1;
                    didAnything = true;
                }
                j++;
            }
        }
    }
    return didAnything;
}

bool hasLost() {
    // check for blank sqaures
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (board[j][i] == 1) { return false; }
        }
    }

    // check no horizontal merges possible
    for (int j = 0; j < 4; j++) {
        for (int i = 0; i < 3; i++) {
            if (board[j][i] == board[j][i+1]) { return false; }
        }
    }

    // check no vertical merges
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[j][i] == board[j+1][i]) { return false; }
        }
    }

    return true;
}

// main code
int main() {
    Bdisp_EnableColor(1);
    PrintXY(2,4,"--Press Any Key", TEXT_MODE_NORMAL, TEXT_COLOR_RED); // It ignores the first 2 characters of the string for whatever reason

    // setup board
    // pick two random points

    srand(clock());
    int x1 = rand() % 4;
    int y1 = rand() % 4;
    
    int x2 = rand() % 4;
    int y2 = rand() % 4;
    while (x1 == x2 && y1 == y2) {
        x2 = rand() % 4;
        y2 = rand() % 4;
    }

    board[y1][x1] = rand() % 10 == 1 ? 4 : 2;
    board[y2][x2] = rand() % 10 == 1 ? 4 : 2;


    while(1) {
        GetKey(&key);

        bool spawnNew = false;
        if (key == KEY_CTRL_EXIT || key == KEY_CTRL_MENU) {
            break;
        } else if (key == KEY_CTRL_LEFT) {
            spawnNew = shiftLeft();
        } else if (key == KEY_CTRL_RIGHT) {
            spawnNew = shiftRight();
        } else if (key == KEY_CTRL_UP) {
            spawnNew = shiftUp();
        } else if (key == KEY_CTRL_DOWN) {
            spawnNew = shiftDown();
        }

        if (spawnNew) {
            srand(clock());
    
            int x = rand() % 4;
            int y = rand() % 4;
            while(board[y][x] != 1) {
                x = rand() % 4;
                y = rand() % 4; 
            }
            board[y][x] = rand() % 10 == 1 ? 4 : 2;
        }
        
        render();
        if (hasLost()) {
            PrintXY(13,1,"--You Lost!", TEXT_MODE_NORMAL, TEXT_COLOR_RED);
            PrintXY(13,2,"--Press Key", TEXT_MODE_NORMAL, TEXT_COLOR_RED);

            for (int i = 0; i < 4; i++) {
                for (int j = 0; j < 4; j++) {
                    board[j][i] = 1;
                }
            }

            srand(clock());
            int x1 = rand() % 4;
            int y1 = rand() % 4;
            
            int x2 = rand() % 4;
            int y2 = rand() % 4;
            while (x1 == x2 && y1 == y2) {
                x2 = rand() % 4;
                y2 = rand() % 4;
            }

            board[y1][x1] = rand() % 10 == 1 ? 4 : 2;
            board[y2][x2] = rand() % 10 == 1 ? 4 : 2;
        }
    }

    return 0;
}