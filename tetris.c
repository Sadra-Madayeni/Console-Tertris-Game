#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <windows.h>

#define CONSOLE_WIDTH 70
#define CONSOLE_HEIGHT 30

#define BOARD_WIDTH 10
#define BOARD_HEIGHT 20
#define PIECE_SIZE 4

#define OFFSET_X 18
#define OFFSET_Y 6

#define BOX_TL 201 // ╔
#define BOX_TR 187 // ╗
#define BOX_BL 200 // ╚
#define BOX_BR 188 // ╝
#define BOX_H  205 // ═
#define BOX_V  186 // ║
#define BLOCK_CHAR 219 // █
#define GHOST_CHAR 176 // ░

enum Colors {
    C_BLACK = 0, C_BLUE = 1, C_GREEN = 2, C_CYAN = 3,
    C_RED = 4, C_MAGENTA = 5, C_YELLOW = 6, C_WHITE = 7,
    C_GRAY = 8, C_LIGHTBLUE = 9, C_LIGHTGREEN = 10,
    C_LIGHTCYAN = 11, C_LIGHTRED = 12, C_LIGHTMAGENTA = 13,
    C_LIGHTYELLOW = 14, C_BRIGHTWHITE = 15
};

typedef struct {
    int shape[PIECE_SIZE][PIECE_SIZE];
    int x, y;
    int color;
} Tetromino;

int board[BOARD_HEIGHT][BOARD_WIDTH] = {0};
int score = 0;
int lines = 0;
int level = 1;
int gameOver = 0;

HANDLE hConsole;
CHAR_INFO consoleBuffer[CONSOLE_HEIGHT * CONSOLE_WIDTH];
COORD bufferSize = {CONSOLE_WIDTH, CONSOLE_HEIGHT};
COORD bufferCoord = {0, 0};
SMALL_RECT writeRegion = {0, 0, CONSOLE_WIDTH - 1, CONSOLE_HEIGHT - 1};

const int PIECES[7][PIECE_SIZE][PIECE_SIZE] = {
    {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}}, // I
    {{0,0,0,0}, {0,1,1,0}, {0,1,1,0}, {0,0,0,0}}, // O
    {{0,0,0,0}, {0,1,0,0}, {1,1,1,0}, {0,0,0,0}}, // T
    {{0,0,0,0}, {0,1,1,0}, {1,1,0,0}, {0,0,0,0}}, // S
    {{0,0,0,0}, {1,1,0,0}, {0,1,1,0}, {0,0,0,0}}, // Z
    {{0,0,0,0}, {1,0,0,0}, {1,1,1,0}, {0,0,0,0}}, // J
    {{0,0,0,0}, {0,0,1,0}, {1,1,1,0}, {0,0,0,0}}  // L
};

const int PIECE_COLORS[7] = {
    C_LIGHTCYAN, C_YELLOW, C_LIGHTMAGENTA, C_LIGHTGREEN,
    C_LIGHTRED, C_LIGHTBLUE, C_BRIGHTWHITE
};

Tetromino createNewPiece() {
    Tetromino newPiece;
    int pieceIndex = rand() % 7;
    for (int i = 0; i < PIECE_SIZE; i++) {
        for (int j = 0; j < PIECE_SIZE; j++) {
            newPiece.shape[i][j] = PIECES[pieceIndex][i][j];
        }
    }
    newPiece.x = BOARD_WIDTH / 2 - PIECE_SIZE / 2;
    newPiece.y = 0;
    newPiece.color = PIECE_COLORS[pieceIndex];
    return newPiece;
}

int checkCollision(Tetromino piece) {
    for (int i = 0; i < PIECE_SIZE; i++) {
        for (int j = 0; j < PIECE_SIZE; j++) {
            if (piece.shape[i][j] != 0) {
                int boardX = piece.x + j;
                int boardY = piece.y + i;
                if (boardX < 0 || boardX >= BOARD_WIDTH || boardY >= BOARD_HEIGHT) return 1;
                if (boardY >= 0 && board[boardY][boardX] != 0) return 1;
            }
        }
    }
    return 0;
}

void rotatePiece(Tetromino *piece) {
    Tetromino tempPiece = *piece;
    for (int i = 0; i < PIECE_SIZE; i++) {
        for (int j = 0; j < PIECE_SIZE; j++) {
            tempPiece.shape[i][j] = piece->shape[PIECE_SIZE - 1 - j][i];
        }
    }
    if (!checkCollision(tempPiece)) {
        *piece = tempPiece;
    }
}

void lockPiece(Tetromino piece) {
    for (int i = 0; i < PIECE_SIZE; i++) {
        for (int j = 0; j < PIECE_SIZE; j++) {
            if (piece.shape[i][j] != 0 && (piece.y + i >= 0)) {
                board[piece.y + i][piece.x + j] = piece.color;
            }
        }
    }
}

void clearLines() {
    int linesCleared = 0;
    for (int i = BOARD_HEIGHT - 1; i >= 0; i--) {
        int isLineFull = 1;
        for (int j = 0; j < BOARD_WIDTH; j++) {
            if (board[i][j] == 0) {
                isLineFull = 0;
                break;
            }
        }
        if (isLineFull) {
            linesCleared++;
            for (int k = i; k > 0; k--) {
                for (int j = 0; j < BOARD_WIDTH; j++) {
                    board[k][j] = board[k-1][j];
                }
            }
            for (int j = 0; j < BOARD_WIDTH; j++) {
                board[0][j] = 0;
            }
            i++; 
        }
    }
    
    if (linesCleared > 0) {
        
        int points = 0;
        switch(linesCleared) {
            case 1: points = 100 * level; break;
            case 2: points = 300 * level; break;
            case 3: points = 500 * level; break;
            case 4: points = 800 * level; break;
        }
        score += points;
        lines += linesCleared;
        level = (lines / 10) + 1;  
    }
}

void initConsole() {
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    
  
    SetConsoleScreenBufferSize(hConsole, bufferSize);
    SetConsoleWindowInfo(hConsole, TRUE, &writeRegion);

    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole, &cursorInfo);

    SetConsoleTitle("Arcade Tetris");
}

void drawText(int x, int y, const char* text, WORD color) {
    int i = 0;
    while (text[i] != '\0' && (x + i) < CONSOLE_WIDTH) {
        consoleBuffer[y * CONSOLE_WIDTH + x + i].Char.AsciiChar = text[i];
        consoleBuffer[y * CONSOLE_WIDTH + x + i].Attributes = color;
        i++;
    }
}

void drawBox(int x, int y, int width, int height, WORD color) {
   
    consoleBuffer[y * CONSOLE_WIDTH + x].Char.AsciiChar = BOX_TL;
    consoleBuffer[y * CONSOLE_WIDTH + x + width - 1].Char.AsciiChar = BOX_TR;
    consoleBuffer[(y + height - 1) * CONSOLE_WIDTH + x].Char.AsciiChar = BOX_BL;
    consoleBuffer[(y + height - 1) * CONSOLE_WIDTH + x + width - 1].Char.AsciiChar = BOX_BR;
    
    
    for (int i = 1; i < width - 1; i++) {
        consoleBuffer[y * CONSOLE_WIDTH + x + i].Char.AsciiChar = BOX_H;
        consoleBuffer[(y + height - 1) * CONSOLE_WIDTH + x + i].Char.AsciiChar = BOX_H;
    }
    
   
    for (int i = 1; i < height - 1; i++) {
        consoleBuffer[(y + i) * CONSOLE_WIDTH + x].Char.AsciiChar = BOX_V;
        consoleBuffer[(y + i) * CONSOLE_WIDTH + x + width - 1].Char.AsciiChar = BOX_V;
    }
    
  
    for (int i = 0; i < width; i++) {
        consoleBuffer[y * CONSOLE_WIDTH + x + i].Attributes = color;
        consoleBuffer[(y + height - 1) * CONSOLE_WIDTH + x + i].Attributes = color;
    }
    for (int i = 0; i < height; i++) {
        consoleBuffer[(y + i) * CONSOLE_WIDTH + x].Attributes = color;
        consoleBuffer[(y + i) * CONSOLE_WIDTH + x + width - 1].Attributes = color;
    }
}

void drawScreen(Tetromino currentPiece, Tetromino nextPiece) {
   
    for(int i = 0; i < CONSOLE_WIDTH * CONSOLE_HEIGHT; i++) {
        consoleBuffer[i].Char.AsciiChar = ' ';
        consoleBuffer[i].Attributes = C_BLACK;
    }

  
    WORD logoColor = C_LIGHTCYAN;

    drawText(OFFSET_X - 2, OFFSET_Y - 5, " _____  _____  _____  ___   _   ___ ", logoColor);
    drawText(OFFSET_X - 2, OFFSET_Y - 4, "|_   _|| __  ||_   _|| _ \\ | | / __|", logoColor);
    drawText(OFFSET_X - 2, OFFSET_Y - 3, "  | |  | __|    | |  |   / | | \\__ \\", logoColor);
    drawText(OFFSET_X - 2, OFFSET_Y - 2, "  |_|  |_____|  |_|  |_|_\\ |_| |___/", logoColor);

 
    int displayBoard[BOARD_HEIGHT][BOARD_WIDTH] = {0};
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            displayBoard[i][j] = board[i][j];
        }
    }

 
    Tetromino ghost = currentPiece;
    while (!checkCollision(ghost)) ghost.y++;
    ghost.y--;
    for (int i = 0; i < PIECE_SIZE; i++) {
        for (int j = 0; j < PIECE_SIZE; j++) {
            if (ghost.shape[i][j] != 0 && (ghost.y + i >= 0)) {
                if(displayBoard[ghost.y + i][ghost.x + j] == 0) displayBoard[ghost.y + i][ghost.x + j] = -1;
            }
        }
    }

 
    for (int i = 0; i < PIECE_SIZE; i++) {
        for (int j = 0; j < PIECE_SIZE; j++) {
            if (currentPiece.shape[i][j] != 0 && (currentPiece.y + i >= 0)) {
                displayBoard[currentPiece.y + i][currentPiece.x + j] = currentPiece.color;
            }
        }
    }

    int boardPixelWidth = BOARD_WIDTH * 2 + 2;
    int boardPixelHeight = BOARD_HEIGHT + 2;
    drawBox(OFFSET_X, OFFSET_Y, boardPixelWidth, boardPixelHeight, C_WHITE);

    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            int cellVal = displayBoard[i][j];
            int idx = (OFFSET_Y + 1 + i) * CONSOLE_WIDTH + (OFFSET_X + 1 + (j * 2));
            
            if (cellVal > 0) { 
                consoleBuffer[idx].Char.AsciiChar = BLOCK_CHAR;
                consoleBuffer[idx].Attributes = cellVal;
                consoleBuffer[idx + 1].Char.AsciiChar = BLOCK_CHAR;
                consoleBuffer[idx + 1].Attributes = cellVal;
            } else if (cellVal == -1) { 
                consoleBuffer[idx].Char.AsciiChar = GHOST_CHAR;
                consoleBuffer[idx].Attributes = C_GRAY;
                consoleBuffer[idx + 1].Char.AsciiChar = GHOST_CHAR;
                consoleBuffer[idx + 1].Attributes = C_GRAY;
            }
        }
    }

    int uiX = OFFSET_X + boardPixelWidth + 2;
    
    drawBox(uiX, OFFSET_Y, 14, 6, C_WHITE);
    drawText(uiX + 4, OFFSET_Y, " NEXT ", C_YELLOW);
    
    for (int i = 0; i < PIECE_SIZE; i++) {
        for (int j = 0; j < PIECE_SIZE; j++) {
            if (nextPiece.shape[i][j] != 0) {
                int idx = (OFFSET_Y + 1 + i) * CONSOLE_WIDTH + (uiX + 3 + (j * 2));
                consoleBuffer[idx].Char.AsciiChar = BLOCK_CHAR;
                consoleBuffer[idx].Attributes = nextPiece.color;
                consoleBuffer[idx + 1].Char.AsciiChar = BLOCK_CHAR;
                consoleBuffer[idx + 1].Attributes = nextPiece.color;
            }
        }
    }

    drawBox(uiX, OFFSET_Y + 7, 14, 10, C_WHITE);
    drawText(uiX + 4, OFFSET_Y + 7, " STATS ", C_LIGHTGREEN);
    
    char buffer[32];
    sprintf(buffer, "SCORE"); drawText(uiX + 2, OFFSET_Y + 9, buffer, C_GRAY);
    sprintf(buffer, "%d", score); drawText(uiX + 2, OFFSET_Y + 10, buffer, C_BRIGHTWHITE);
    
    sprintf(buffer, "LEVEL"); drawText(uiX + 2, OFFSET_Y + 12, buffer, C_GRAY);
    sprintf(buffer, "%d", level); drawText(uiX + 2, OFFSET_Y + 13, buffer, C_BRIGHTWHITE);
    
    sprintf(buffer, "LINES"); drawText(uiX + 2, OFFSET_Y + 14, buffer, C_GRAY);
    sprintf(buffer, "%d", lines); drawText(uiX + 2, OFFSET_Y + 15, buffer, C_BRIGHTWHITE);

    drawText(OFFSET_X - 2, OFFSET_Y + boardPixelHeight + 1, "Controls: Arrows to Move/Rotate | Space to Drop", C_GRAY);

    if (gameOver) {
        drawBox(OFFSET_X + 2, OFFSET_Y + 8, 18, 5, C_RED);
        drawText(OFFSET_X + 6, OFFSET_Y + 10, "GAME OVER!", C_BRIGHTWHITE | BACKGROUND_RED);
    }

    WriteConsoleOutputA(hConsole, consoleBuffer, bufferSize, bufferCoord, &writeRegion);
}

bool isKeyPressed(int vKey) {
    return (GetAsyncKeyState(vKey) & 0x8000) != 0;
}

int main() {
    srand(time(0));
    initConsole();

    int dropTimer = 0;
    int moveTimer = 0;
    bool upPressed = false;
    bool spacePressed = false;

    Tetromino currentPiece = createNewPiece();
    Tetromino nextPiece = createNewPiece();

    while (!gameOver) {
        Tetromino tempPiece = currentPiece;
        bool moved = false;

        int currentSpeed = 30 - (level * 2);
        if (currentSpeed < 5) currentSpeed = 5; 

        if (moveTimer >= 3) {
            if (isKeyPressed(VK_LEFT) || isKeyPressed('A')) {
                tempPiece.x--;
                if (!checkCollision(tempPiece)) { currentPiece.x--; moved = true; }
            }
            if (isKeyPressed(VK_RIGHT) || isKeyPressed('D')) {
                tempPiece.x++;
                if (!checkCollision(tempPiece)) { currentPiece.x++; moved = true; }
            }
            if (isKeyPressed(VK_DOWN) || isKeyPressed('S')) {
                tempPiece.y++;
                if (!checkCollision(tempPiece)) { 
                    currentPiece.y++; 
                    score += 1;
                    moved = true; 
                }
            }
            if (moved) moveTimer = 0;
        }

        if (isKeyPressed(VK_UP) || isKeyPressed('W')) {
            if (!upPressed) {
                rotatePiece(&currentPiece);
                upPressed = true;
            }
        } else {
            upPressed = false;
        }

        if (isKeyPressed(VK_SPACE)) {
            if (!spacePressed) {
                while (!checkCollision(currentPiece)) {
                    currentPiece.y++;
                    score += 2; 
                }
                currentPiece.y--;  
                dropTimer = currentSpeed;  
                spacePressed = true;
            }
        } else {
            spacePressed = false;
        }
        
      
        if (dropTimer >= currentSpeed) {
            tempPiece = currentPiece;
            tempPiece.y++;
            if (checkCollision(tempPiece)) {
                lockPiece(currentPiece);
                clearLines();
                
              
                currentPiece = nextPiece;
                nextPiece = createNewPiece();  
                
                if (checkCollision(currentPiece)) {
                    gameOver = 1;
                }
            } else {
                currentPiece.y++;
            }
            dropTimer = 0;
        }
        
        drawScreen(currentPiece, nextPiece);
        
        moveTimer++;
        dropTimer++;
        Sleep(20);
    }
    
    drawScreen(currentPiece, nextPiece); 
    
    while(isKeyPressed(VK_RETURN) || isKeyPressed(VK_ESCAPE)) {} 
    system("pause>nul");

    return 0;
 }
 