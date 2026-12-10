// Khusus macOS/Linux. Mamakai ncurses.
// Kompilasi: g++ -std=c++11 tetris.cpp -lncurses -o tetris
// Jalankan: ./tetris
// Kontrol: panahkanan/kiri atau A/D bergerak, W/panah atas memutar, S/panah bawah turun, Spasi langsung jatuh cepat, P jeda, Q keluar.


#include <ncurses.h>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>

const int ROWS = 20;
const int BOARD_COLS = 10;
const int MAX_SCORES = 100;

// 0 berarti kotak kosong. Angka 1 sampai 7 menunjukkan jenis balok.
int board[ROWS][BOARD_COLS];

// Bentuk balok ditulis dalam kotak 4 x 4. Angka 1 berarti ada bagian balok.
int shapes[7][4][4] = {
    { {0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0} }, // I
    { {0,0,0,0}, {0,1,1,0}, {0,1,1,0}, {0,0,0,0} }, // O
    { {0,1,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }, // T
    { {0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0} }, // S
    { {1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} }, // Z
    { {1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }, // J
    { {0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }  // L
};

int pieceType;
int nextPiece;
int pieceX;
int pieceY;
int rotation;
int score;
int lines;
int level;
int startingLevel;
int gameOver;
int paused;
int colorsEnabled = 0;
int highScores[MAX_SCORES];
std::string highScoreNames[MAX_SCORES];
std::string playerName = "Pemain";
int scoreCount = 0;
int scoreSaved = 0;

// Mengurutkan skor dari yang paling besar ke yang paling kecil.
void urutkanSkor() {
    for (int i = 0; i < scoreCount - 1; i++) {
        for (int j = 0; j < scoreCount - i - 1; j++) {
            if (highScores[j] < highScores[j + 1]) {
                int temp = highScores[j];
                highScores[j] = highScores[j + 1];
                highScores[j + 1] = temp;

                std::string tempName = highScoreNames[j];
                highScoreNames[j] = highScoreNames[j + 1];
                highScoreNames[j + 1] = tempName;
            }
        }
    }
}

// Membaca baris dengan format peringkat|nama|skor dari file.txt.
void bacaSkorDariFile() {
    std::ifstream file("file.txt");
    scoreCount = 0;

    if (!file.is_open()) return;

    std::string line;
    while (scoreCount < MAX_SCORES && std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::string::size_type firstSeparator = line.find('|');
        if (firstSeparator == std::string::npos) continue;
        std::string::size_type secondSeparator = line.find('|', firstSeparator + 1);
        if (secondSeparator == std::string::npos) continue;

        std::string name = line.substr(firstSeparator + 1,
                                       secondSeparator - firstSeparator - 1);
        std::string scoreText = line.substr(secondSeparator + 1);
        char *end = 0;
        long parsedScore = std::strtol(scoreText.c_str(), &end, 10);
        if (end == scoreText.c_str() || *end != '\0') continue;

        highScores[scoreCount] = static_cast<int>(parsedScore);
        highScoreNames[scoreCount] = name.empty() ? "Pemain" : name;
        scoreCount++;
    }

    file.close();
    urutkanSkor();
}

// Mencari posisi nama dan skor pemain di daftar peringkat.
int cariPosisiSkor(int target, const std::string &name) {
    for (int i = 0; i < scoreCount; i++) {
        if (highScores[i] == target && highScoreNames[i] == name) return i;
    }
    return -1;
}

// Menyimpan nama dan skor, lalu menulis ulang peringkat ke file.txt.
void simpanSkorKeFile() {
    if (scoreCount < MAX_SCORES) {
        highScores[scoreCount] = score;
        highScoreNames[scoreCount] = playerName;
        scoreCount++;
    } else if (score > highScores[scoreCount - 1]) {
        highScores[scoreCount - 1] = score;
        highScoreNames[scoreCount - 1] = playerName;
    }

    urutkanSkor();

    std::ofstream file("file.txt");
    if (!file.is_open()) return;

    file <<"peringkat|nama pemain|skor\n";
    for (int i = 0; i < scoreCount; i++)
        file << i + 1 << "|" << highScoreNames[i] << "|" << highScores[i] << "\n";

    file.close();
}

// Setiap jenis balok punya warna sendiri.
void siapkanWarna() {
    if (!has_colors() || start_color() == ERR) return;

    init_pair(1, COLOR_CYAN, COLOR_BLACK);    // I
    init_pair(2, COLOR_YELLOW, COLOR_BLACK);  // O
    init_pair(3, COLOR_MAGENTA, COLOR_BLACK); // T
    init_pair(4, COLOR_GREEN, COLOR_BLACK);   // S
    init_pair(5, COLOR_RED, COLOR_BLACK);     // Z
    init_pair(6, COLOR_BLUE, COLOR_BLACK);    // J
    init_pair(7, COLOR_WHITE, COLOR_BLACK);   // L
    colorsEnabled = 1;
}

// Menyalin bentuk balok, lalu memutarnya sesuai nilai turn.
void salinDanPutarBentuk(int type, int turn, int result[4][4]) {
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 4; col++)
            result[row][col] = shapes[type][row][col];

    for (int count = 0; count < turn; count++) {
        int turned[4][4] = {};
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 4; col++) {
                turned[col][3 - row] = result[row][col];
            }
        }
        for (int row = 0; row < 4; row++)
            for (int col = 0; col < 4; col++)
                result[row][col] = turned[row][col];
    }
}

// Hasilnya 1 kalau balok muat, dan 0 kalau menabrak batas atau balok lain.
int bisaBergerak(int newX, int newY, int newRotation) {
    int shape[4][4];
    salinDanPutarBentuk(pieceType, newRotation, shape);

    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (shape[row][col] == 1) {
                int x = newX + col;
                int y = newY + row;
                if (x < 0 || x >= BOARD_COLS || y >= ROWS) return 0;
                if (y >= 0 && board[y][x] != 0) return 0;
            }
        }
    }
    return 1;
}

// Mengambil balok berikutnya. Kalau posisi awal penuh, permainan selesai.
void munculkanBalokBaru() {
    pieceType = nextPiece;
    nextPiece = rand() % 7;
    pieceX = 3;
    pieceY = 0;
    rotation = 0;

    if (!bisaBergerak(pieceX, pieceY, rotation)) gameOver = 1;
}

// Baris penuh dihapus. Skor dan level ikut diperbarui.
void hapusBarisPenuh() {
    int cleared = 0;

    for (int row = ROWS - 1; row >= 0; row--) {
        int full = 1;
        for (int col = 0; col < BOARD_COLS; col++) {
            if (board[row][col] == 0) full = 0;
        }

        if (full == 1) {
            for (int moveRow = row; moveRow > 0; moveRow--) {
                for (int col = 0; col < BOARD_COLS; col++)
                    board[moveRow][col] = board[moveRow - 1][col];
            }
            for (int col = 0; col < BOARD_COLS; col++) board[0][col] = 0;
            cleared++;
            row++; // Memeriksa baris yang baru saja turun.
        }
    }

    if (cleared == 1) score += 100 * level;
    if (cleared == 2) score += 300 * level;
    if (cleared == 3) score += 500 * level;
    if (cleared == 4) score += 800 * level;

    lines += cleared;
    level = startingLevel + lines / 5;
    if (level > 3) level = 3;
}

// Saat balok berhenti, simpan ke papan lalu munculkan balok baru.
void kunciBalok() {
    int shape[4][4];
    salinDanPutarBentuk(pieceType, rotation, shape);

    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (shape[row][col] == 1) {
                int x = pieceX + col;
                int y = pieceY + row;
                if (y >= 0 && y < ROWS && x >= 0 && x < BOARD_COLS)
                    board[y][x] = pieceType + 1;
            }
        }
    }

    hapusBarisPenuh();
    munculkanBalokBaru();
}

// Mengosongkan papan dan mengatur ulang nilai permainan.
void aturUlangPermainan() {
    for (int row = 0; row < ROWS; row++)
        for (int col = 0; col < BOARD_COLS; col++)
            board[row][col] = 0;

    score = 0;
    lines = 0;
    level = startingLevel;
    gameOver = 0;
    paused = 0;
    scoreSaved = 0;
    nextPiece = rand() % 7;
    munculkanBalokBaru();
}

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

// Menjalankan aksi sesuai tombol yang ditekan.
void tanganiTombol(int key, int &fallCounter) {
    if (key == KEY_LEFT || key == 'a' || key == 'A') {
        if (bisaBergerak(pieceX - 1, pieceY, rotation)) pieceX--;
    } else if (key == KEY_RIGHT || key == 'd' || key == 'D') {
        if (bisaBergerak(pieceX + 1, pieceY, rotation)) pieceX++;
    } else if (key == KEY_UP || key == 'w' || key == 'W') {
        int newRotation = (rotation + 1) % 4;
        if (bisaBergerak(pieceX, pieceY, newRotation)) rotation = newRotation;
    } else if (key == KEY_DOWN || key == 's' || key == 'S') {
        if (bisaBergerak(pieceX, pieceY + 1, rotation)) {
            pieceY++;
            score++;
        } else {
            kunciBalok();
        }
        fallCounter = 0;
    } else if (key == ' ') {
        while (bisaBergerak(pieceX, pieceY + 1, rotation)) {
            pieceY++;
            score += 2;
        }
        kunciBalok();
        fallCounter = 0;
    }
}

// Mengulang permainan sampai pemain memilih keluar.
void jalankanPermainan() {
    int running = 1;
    int fallCounter = 0;

    while (running) {
        int key = getch();

        if (key == 'q' || key == 'Q' || key == 27) {
            running = 0;
        } else if (gameOver) {
            if (key == 'r' || key == 'R') {
                aturUlangPermainan();
                fallCounter = 0;
            }
        } else if (key == 'p' || key == 'P') {
            paused = !paused;
        } else if (!paused) {
            tanganiTombol(key, fallCounter);
        }

        if (gameOver && !scoreSaved) {
            simpanSkorKeFile();
            scoreSaved = 1;
        }

        if (!gameOver && !paused) {
            fallCounter++;
            int speed = 20;
            if (level == 2) speed = 13;
            if (level == 3) speed = 7;

            if (fallCounter >= speed) {
                if (bisaBergerak(pieceX, pieceY + 1, rotation))
                    pieceY++;
                else
                    kunciBalok();
                fallCounter = 0;
            }
        }

        gambarPermainan();
        napms(30); // Tunggu 30 milidetik sebelum menggambar ulang.
    }
}

int main() {
    srand(time(0));
    bacaSkorDariFile();

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    timeout(0);
    siapkanWarna();

    char namaMasukan[21] = {};
    mvaddstr(7, 4, "Masukkan nama (maksimal 20 karakter): ");
    refresh();
    echo();
    curs_set(1);
    timeout(-1);
    getnstr(namaMasukan, 20);
    noecho();
    curs_set(0);
    timeout(0);
    if (namaMasukan[0] != '\0') playerName = namaMasukan;
    for (std::string::size_type i = 0; i < playerName.size(); i++)
        if (playerName[i] == '|') playerName[i] = '_';

    startingLevel = pilihLevelAwal();
    if (startingLevel != 0) {
        aturUlangPermainan();
        jalankanPermainan();
    }

    endwin();
    return 0;
}
