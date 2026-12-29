#include <windows.h>
#include <conio.h>
#include <iostream>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <random>
#include <string>
#include <vector>

using namespace std;

const int BOARD_WIDTH = 10;
const int BOARD_HEIGHT = 20;
const int CONSOLE_WIDTH = 100;
const int CONSOLE_HEIGHT = 32;

const WORD COLOR_EMPTY = 0x08;
const WORD COLOR_WALL = 0x09;
const WORD COLOR_TEXT = 0x0F;
const WORD COLOR_TITLE = 0x0B;
const WORD COLOR_SCORE = 0x0E;

struct Piece {
    int type;
    int rotation;
    int x;
    int y;
};

HANDLE consoleHandle;
mt19937 randomEngine(static_cast<unsigned int>(time(nullptr)));

const int SHAPES[7][4][4] = {
    {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}}, // I
    {{1,1,0,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}}, // O
    {{0,1,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}}, // T
    {{0,0,1,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}}, // J
    {{1,0,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}}, // L
    {{0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}}, // S
    {{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}}  // Z
};

const WORD PIECE_COLORS[7] = {0x0B, 0x0E, 0x0D, 0x09, 0x06, 0x0A, 0x0C};

void setCursorPosition(int x, int y) {
    COORD position = { static_cast<SHORT>(x), static_cast<SHORT>(y) };
    SetConsoleCursorPosition(consoleHandle, position);
}

void setTextColor(WORD color) {
    SetConsoleTextAttribute(consoleHandle, color);
}

void clearScreen() {
    DWORD written = 0;
    COORD start = {0, 0};
    DWORD cellCount = static_cast<DWORD>(CONSOLE_WIDTH) * static_cast<DWORD>(CONSOLE_HEIGHT);
    FillConsoleOutputCharacterA(consoleHandle, ' ', cellCount, start, &written);
    FillConsoleOutputAttribute(consoleHandle, 0x07, cellCount, start, &written);
    setCursorPosition(0, 0);
}

void setupConsole() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleTitleA("Tetris");

    COORD bufferSize = {CONSOLE_WIDTH, CONSOLE_HEIGHT};
    consoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleScreenBufferSize(consoleHandle, bufferSize);

    SMALL_RECT windowSize = {0, 0, CONSOLE_WIDTH - 1, CONSOLE_HEIGHT - 1};
    SetConsoleWindowInfo(consoleHandle, TRUE, &windowSize);

    HWND consoleWindow = GetConsoleWindow();
    RECT desktop;
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &desktop, 0);
    const int consolePixelWidth = CONSOLE_WIDTH * 8;
    const int consolePixelHeight = CONSOLE_HEIGHT * 16;
    const int left = desktop.left + (desktop.right - desktop.left - consolePixelWidth) / 2;
    const int top = desktop.top + (desktop.bottom - desktop.top - consolePixelHeight) / 2;
    MoveWindow(consoleWindow, left, top, consolePixelWidth, consolePixelHeight, TRUE);

    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(consoleHandle, &cursorInfo);
    cursorInfo.bVisible = FALSE;
    SetConsoleCursorInfo(consoleHandle, &cursorInfo);

    clearScreen();
}

void printCentered(int y, const char* text, WORD color) {
    int x = (CONSOLE_WIDTH - static_cast<int>(strlen(text))) / 2;
    setCursorPosition(max(0, x), y);
    setTextColor(color);
    cout << text;
}

void startGame() {
    clearScreen();
    printCentered(10, "========================", COLOR_WALL);
    printCentered(12, "        T E T R I S        ", COLOR_TITLE);
    printCentered(14, "========================", COLOR_WALL);
    printCentered(17, "Press any key to start", COLOR_TEXT);
    _getch();
    clearScreen();
}

bool hasShapeCell(int type, int rotation, int localX, int localY) {
    int baseX = localX;
    int baseY = localY;

    for (int i = 0; i < rotation; i++) {
        int nextX = baseY;
        int nextY = 3 - baseX;
        baseX = nextX;
        baseY = nextY;
    }

    return baseX >= 0 && baseX < 4 && baseY >= 0 && baseY < 4 &&
           SHAPES[type][baseY][baseX] == 1;
}

bool canPlace(const vector<vector<int>>& board, const Piece& piece) {
    for (int localY = 0; localY < 4; localY++) {
        for (int localX = 0; localX < 4; localX++) {
            if (!hasShapeCell(piece.type, piece.rotation, localX, localY)) continue;

            int boardX = piece.x + localX;
            int boardY = piece.y + localY;
            if (boardX < 0 || boardX >= BOARD_WIDTH || boardY >= BOARD_HEIGHT) return false;
            if (boardY >= 0 && board[boardY][boardX] != 0) return false;
        }
    }
    return true;
}

bool tryRotateWithWallKick(const vector<vector<int>>& board, Piece& piece) {
    Piece rotated = piece;
    rotated.rotation = (rotated.rotation + 1) % 4;

    const int offsets[][2] = {
        {0, 0},
        {-1, 0},
        {1, 0},
        {-2, 0},
        {2, 0},
        {0, -1},
        {-1, -1},
        {1, -1},
        {0, 1}
    };

    for (const int (&offset)[2] : offsets) {
        Piece kicked = rotated;
        kicked.x += offset[0];
        kicked.y += offset[1];

        if (canPlace(board, kicked)) {
            piece = kicked;
            return true;
        }
    }

    return false;
}

Piece makePiece(int type) {
    Piece piece;
    piece.type = type;
    piece.rotation = 0;
    piece.x = (BOARD_WIDTH - 4) / 2;
    piece.y = 0;
    return piece;
}

int randomPieceType() {
    uniform_int_distribution<int> distribution(0, 6);
    return distribution(randomEngine);
}

void lockPiece(vector<vector<int>>& board, Piece& piece) {
    for (int localY = 0; localY < 4; localY++) {
        for (int localX = 0; localX < 4; localX++) {
            if (!hasShapeCell(piece.type, piece.rotation, localX, localY)) continue;

            int boardX = piece.x + localX;
            int boardY = piece.y + localY;
            if (boardY >= 0 && boardY < BOARD_HEIGHT) board[boardY][boardX] = piece.type + 1;
        }
    }
}

int clearLines(vector<vector<int>>& board) {
    int cleared = 0;

    for (int y = BOARD_HEIGHT - 1; y >= 0; y--) {
        bool full = true;
        for (int x = 0; x < BOARD_WIDTH; x++) {
            if (board[y][x] == 0) {
                full = false;
                break;
            }
        }

        if (full) {
            cleared++;
            board.erase(board.begin() + y);
            board.insert(board.begin(), vector<int>(BOARD_WIDTH, 0));
            y++;
        }
    }

    return cleared;
}

void drawPreview(int boardX, int boardY, int type) {
    const int previewX = boardX + BOARD_WIDTH * 2 + 4;

    setCursorPosition(previewX, boardY - 2);
    setTextColor(COLOR_TITLE);
    cout << "[ NEXT ]";

    setCursorPosition(previewX - 1, boardY - 1);
    setTextColor(COLOR_WALL);
    cout << "+----------+";

    for (int row = 0; row < 6; row++) {
        setCursorPosition(previewX - 1, boardY + row);
        cout << "|          |";
    }

    setCursorPosition(previewX - 1, boardY + 6);
    cout << "+----------+";

    for (int localY = 0; localY < 4; localY++) {
        for (int localX = 0; localX < 4; localX++) {
            if (SHAPES[type][localY][localX] == 1) {
                setCursorPosition(previewX + localX * 2 + 2, boardY + localY + 1);
                setTextColor(PIECE_COLORS[type]);
                cout << "[]";
            }
        }
    }
    setTextColor(COLOR_TEXT);
}

void drawGame(const vector<vector<int>>& board, const Piece& piece, int nextType, int score, int lines) {
    const int boardPixelWidth = BOARD_WIDTH * 2;
    const int boardX = (CONSOLE_WIDTH - boardPixelWidth) / 2 - 5;
    const int boardY = 5;

    setCursorPosition(boardX - 1, boardY - 2);
    setTextColor(COLOR_TITLE);
    cout << "  T E T R I S  ";

    for (int y = 0; y < BOARD_HEIGHT; y++) {
        setCursorPosition(boardX - 2, boardY + y);
        setTextColor(COLOR_WALL);
        cout << "||";

        for (int x = 0; x < BOARD_WIDTH; x++) {
            bool active = false;
            for (int localY = 0; localY < 4; localY++) {
                for (int localX = 0; localX < 4; localX++) {
                    if (hasShapeCell(piece.type, piece.rotation, localX, localY) &&
                        piece.x + localX == x && piece.y + localY == y) {
                        active = true;
                    }
                }
            }

            if (active) {
                setTextColor(PIECE_COLORS[piece.type]);
                cout << "[]";
            } else if (board[y][x] != 0) {
                setTextColor(PIECE_COLORS[board[y][x] - 1]);
                cout << "[]";
            } else {
                setTextColor(COLOR_EMPTY);
                cout << ". ";
            }
        }

        setTextColor(COLOR_WALL);
        cout << "||";
    }

    setCursorPosition(boardX - 2, boardY + BOARD_HEIGHT);
    setTextColor(COLOR_WALL);
    cout << "----------------------";

    const int infoX = boardX - 18;
    setCursorPosition(infoX, boardY + 2);
    setTextColor(COLOR_TEXT);
    cout << "SCORE";
    setCursorPosition(infoX, boardY + 3);
    setTextColor(COLOR_SCORE);
    cout << score;

    setCursorPosition(infoX, boardY + 6);
    setTextColor(COLOR_TEXT);
    cout << "LINES";
    setCursorPosition(infoX, boardY + 7);
    setTextColor(COLOR_SCORE);
    cout << lines;

    setCursorPosition(infoX, boardY + 11);
    setTextColor(COLOR_TEXT);
    cout << "CONTROLS";
    setCursorPosition(infoX, boardY + 12);
    cout << "< > Move";
    setCursorPosition(infoX, boardY + 13);
    cout << "V Drop";
    setCursorPosition(infoX, boardY + 14);
    cout << "^ Rotate";
    setCursorPosition(infoX, boardY + 15);
    cout << "ENTER Exit";

    drawPreview(boardX, boardY + 2, nextType);
    setTextColor(COLOR_TEXT);
}

bool endGame(int score, int lines) {
    clearScreen();
    printCentered(13, "========================", 0x0C);
    printCentered(15, "       GAME OVER       ", 0x0C);
    printCentered(17, ("Score: " + to_string(score)).c_str(), COLOR_SCORE);
    printCentered(18, ("Lines: " + to_string(lines)).c_str(), COLOR_TITLE);
    printCentered(21, "[Y / 1] Retry", COLOR_TEXT);
    printCentered(22, "[N / 2] Exit", COLOR_TEXT);

    while (true) {
        if (!_kbhit()) {
            Sleep(20);
            continue;
        }

        int key = _getch();
        if (key == 'y' || key == 'Y' || key == '1') return true;
        if (key == 'n' || key == 'N' || key == '2' || key == 27) return false;
    }
}

int main() {
    setupConsole();
    startGame();

    while (true) {
        vector<vector<int>> board(BOARD_HEIGHT, vector<int>(BOARD_WIDTH, 0));
        Piece current = makePiece(randomPieceType());
        int nextType = randomPieceType();
        int score = 0;
        int lines = 0;
        DWORD lastFall = GetTickCount();
        bool exitGame = false;

        if (!canPlace(board, current)) {
            if (!endGame(score, lines)) break;
            continue;
        }

        while (true) {
            if (_kbhit()) {
                int key = _getch();
                if (key == 0 || key == 224) key = _getch();

                if (key == 13) {
                    exitGame = true;
                    break;
                }

                Piece moved = current;

                if (key == 75) moved.x--;
                else if (key == 77) moved.x++;
                else if (key == 80) {
                    while (true) {
                        Piece dropped = current;
                        dropped.y++;
                        if (!canPlace(board, dropped)) break;
                        current = dropped;
                    }

                    lockPiece(board, current);
                    int cleared = clearLines(board);
                    if (cleared > 0) {
                        const int lineScores[] = {0, 100, 300, 500, 800};
                        score += lineScores[cleared];
                        lines += cleared;
                    }

                    current = makePiece(nextType);
                    nextType = randomPieceType();
                    lastFall = GetTickCount();

                    if (!canPlace(board, current)) {
                        drawGame(board, current, nextType, score, lines);
                        if (!endGame(score, lines)) exitGame = true;
                        break;
                    }
                    continue;
                }
                else if (key == 72) {
                    tryRotateWithWallKick(board, current);
                    continue;
                }

                if (canPlace(board, moved)) current = moved;
            }

            DWORD now = GetTickCount();
            if (now - lastFall >= 500) {
                Piece fallen = current;
                fallen.y++;

                if (canPlace(board, fallen)) {
                    current = fallen;
                } else {
                    lockPiece(board, current);
                    int cleared = clearLines(board);
                    if (cleared > 0) {
                        const int lineScores[] = {0, 100, 300, 500, 800};
                        score += lineScores[cleared];
                        lines += cleared;
                    }

                    current = makePiece(nextType);
                    nextType = randomPieceType();

                    if (!canPlace(board, current)) {
                        drawGame(board, current, nextType, score, lines);
                        if (!endGame(score, lines)) exitGame = true;
                        break;
                    }
                }
                lastFall = now;
            }

            drawGame(board, current, nextType, score, lines);
            Sleep(20);
        }

        if (exitGame) break;
    }

    clearScreen();
    printCentered(15, "Bye!", COLOR_TEXT);
    setCursorPosition(0, CONSOLE_HEIGHT - 1);
    return 0;
}
