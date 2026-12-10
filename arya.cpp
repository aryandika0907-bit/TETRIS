// arya.cpp - Tampilan (menu level, gambar papan dan informasi)
#include <ncurses.h>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>

const int ROWS = 20;
const int BOARD_COLS = 10;
const int MAX_SCORES = 100;

extern int board[ROWS][BOARD_COLS];
extern int shapes[7][4][4];
extern int pieceType, nextPiece, pieceX, pieceY, rotation;
extern int score, lines, level, startingLevel, gameOver, paused;
extern int colorsEnabled, scoreCount, scoreSaved;
extern int highScores[MAX_SCORES];
extern std::string highScoreNames[MAX_SCORES];
extern std::string playerName;

void salinDanPutarBentuk(int type, int turn, int result[4][4]);
int cariPosisiSkor(int target, const std::string &name);

// Pemain memilih level sebelum mulai bermain.
int pilihLevelAwal() {
    int selected = 1;
    int key;

    while (1) {
        erase();
        int height, width;
        getmaxyx(stdscr, height, width);

        if (height < 22 || width < 45) {
            mvaddstr(0, 0, "Perbesar terminal menjadi minimal 45 kolom x 22 baris.");
        } else {
            int center = width / 2;
            mvaddstr(4, center - 6, "TETRIS");
            mvaddstr(7, center - 9, "PILIH LEVEL AWAL");

            for (int i = 1; i <= 3; i++) {
                if (i == selected) attron(A_REVERSE);
                if (i == 1) mvaddstr(10, center - 10, "1. Mudah   (pelan)");
                if (i == 2) mvaddstr(12, center - 10, "2. Sedang  (normal)");
                if (i == 3) mvaddstr(14, center - 10, "3. Sulit   (cepat)");
                if (i == selected) attroff(A_REVERSE);
            }
            mvaddstr(17, center - 16, "Panah atas/bawah lalu Enter; Q untuk keluar.");
            mvaddstr(19, center - 16, "Setiap 5 baris yang dihapus naik satu level.");
        }
        refresh();

        key = getch();
        if (key == 'q' || key == 'Q' || key == 27) return 0;
        if (key == KEY_UP && selected > 1) selected--;
        if (key == KEY_DOWN && selected < 3) selected++;
        if (key >= '1' && key <= '3') return key - '0';
        if (key == '\n' || key == KEY_ENTER) return selected;
        napms(30);
    }
}

// Menggambar balok berwarna. Nomor warna mengikuti jenis balok (1 sampai 7).
void gambarBalokBerwarna(int screenY, int screenX, int color) {
    if (colorsEnabled) attron(COLOR_PAIR(color) | A_BOLD);
    mvaddstr(screenY, screenX, "[]");
    if (colorsEnabled) attroff(COLOR_PAIR(color) | A_BOLD);
}

// Mengubah posisi pada papan menjadi posisi pada layar, lalu menggambar balok.
void gambarKotakPapan(int x, int y, int color) {
    if (y >= 0 && y < ROWS)
        gambarBalokBerwarna(y + 3, x * 2 + 2, color);
}

// Menggambar papan permainan dan informasi di sampingnya.
void gambarPermainan() {
    erase();
    int height, width;
    getmaxyx(stdscr, height, width);

    if (height < 24 || width < 48) {
        mvaddstr(0, 0, "Perbesar terminal menjadi minimal 48 kolom x 24 baris.");
        refresh();
        return;
    }

    // Bingkai papan permainan.
    mvaddch(2, 1, ACS_ULCORNER);
    mvhline(2, 2, ACS_HLINE, BOARD_COLS * 2);
    mvaddch(2, 22, ACS_URCORNER);
    for (int row = 0; row < ROWS; row++) {
        mvaddch(row + 3, 1, ACS_VLINE);
        mvaddch(row + 3, 22, ACS_VLINE);
    }
    mvaddch(23, 1, ACS_LLCORNER);
    mvhline(23, 2, ACS_HLINE, BOARD_COLS * 2);
    mvaddch(23, 22, ACS_LRCORNER);

    // Isi papan dan balok yang sedang bergerak.
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < BOARD_COLS; col++) {
            if (board[row][col] != 0) {
                gambarBalokBerwarna(row + 3, col * 2 + 2, board[row][col]);
            } else {
                mvaddstr(row + 3, col * 2 + 2, "  ");
            }
        }
    }

    int currentShape[4][4];
    salinDanPutarBentuk(pieceType, rotation, currentShape);
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 4; col++)
            if (currentShape[row][col] == 1)
                gambarKotakPapan(pieceX + col, pieceY + row, pieceType + 1);

    // Informasi permainan.
    mvprintw(2, 27, "SKOR : %d", score);
    mvprintw(4, 27, "LEVEL: %d / 3", level);
    mvprintw(6, 27, "BARIS: %d", lines);
    if (!gameOver) {
        int preview[4][4];
        salinDanPutarBentuk(nextPiece, 0, preview);
        mvaddstr(9, 27, "BERIKUTNYA:");
        for (int row = 0; row < 4; row++)
            for (int col = 0; col < 4; col++)
                if (preview[row][col] == 1)
                    gambarBalokBerwarna(11 + row, 29 + col * 2, nextPiece + 1);

        mvaddstr(17, 27, "Gerak: panah kanan/ kiri atau A/D");
        mvaddstr(18, 27, "Putar: panah atas / W");
        mvaddstr(19, 27, "Turun: panah bawah / S");
        mvaddstr(20, 27, "Jatuh cepat: Spasi");
        mvaddstr(21, 27, "Jeda: P   Keluar: Q");
    } else {
        mvaddstr(9, 27, "PERINGKAT TERTINGGI:");
        for (int i = 0; i < 5 && i < scoreCount; i++)
            mvprintw(11 + i, 27, "%d. %-12.12s %d", i + 1,
                     highScoreNames[i].c_str(), highScores[i]);

        int rank = cariPosisiSkor(score, playerName);
        if (rank >= 0)
            mvprintw(18, 27, "Peringkat %s: %d", playerName.c_str(), rank + 1);
        else
            mvaddstr(18, 27, "Skor belum masuk 100 besar");
    }

    if (paused) mvaddstr(12, 5, "      JEDA      ");
    if (gameOver) {
        mvaddstr(10, 5, "   GAME OVER   ");
        mvaddstr(12, 3, "R untuk main lagi");
    }
    refresh();
}
