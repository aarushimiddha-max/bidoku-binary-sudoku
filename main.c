#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "sudoku.h"

/* ===== SETTINGS ===== */
#define SIZE 4              // Keep ONLY 4x4 (no 6x6)
#define HIDE_PERCENT 55     // % blanks (approx)

/* ===== Helpers ===== */
static int bits_to_dec_int(const int *bits, int n) {
    int val = 0;
    for (int i = 0; i < n; i++) {
        val = val * 2 + bits[i];
    }
    return val;
}

static void build_targets_from_solution(int sol[SIZE][SIZE], int rowT[SIZE], int colT[SIZE]) {
    for (int i = 0; i < SIZE; i++) {
        rowT[i] = bits_to_dec_int(sol[i], SIZE);
    }
    for (int j = 0; j < SIZE; j++) {
        int colBits[SIZE];
        for (int i = 0; i < SIZE; i++) colBits[i] = sol[i][j];
        colT[j] = bits_to_dec_int(colBits, SIZE);
    }
}

static void make_puzzle_mask(int fixed[SIZE][SIZE]) {
    // fixed[i][j] = 1 means clue shown, 0 means blank
    srand((unsigned)time(NULL));

    int blanks = 0;
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            int r = rand() % 100; // 0..99
            fixed[i][j] = (r >= HIDE_PERCENT) ? 1 : 0;
            if (fixed[i][j] == 0) blanks++;
        }
    }

    // Guarantee at least 1 blank
    if (blanks == 0) {
        fixed[0][0] = 0;
    }
}

static void init_puzzle_from_solution(int sol[SIZE][SIZE], int fixed[SIZE][SIZE], int puzzle[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (fixed[i][j]) puzzle[i][j] = sol[i][j];
            else puzzle[i][j] = -1; // blank
        }
    }
}

static void print_hints(int rowT[SIZE], int colT[SIZE]) {
    printf("\n=== Line Hints (Binary -> Decimal) ===\n");
    printf("Rows:\n");
    for (int i = 0; i < SIZE; i++) {
        printf("  Row %d = %d\n", i + 1, rowT[i]);
    }
    printf("Columns:\n");
    for (int j = 0; j < SIZE; j++) {
        printf("  Col %d = %d\n", j + 1, colT[j]);
    }
}

static void print_board(int puzzle[SIZE][SIZE], int fixed[SIZE][SIZE]) {
    printf("\n    ");
    for (int j = 0; j < SIZE; j++) printf(" %d  ", j + 1);
    printf("\n");

    for (int i = 0; i < SIZE; i++) {
        printf(" %d  ", i + 1);
        for (int j = 0; j < SIZE; j++) {
            if (puzzle[i][j] == -1) {
                printf(" _  "); // blank like dashes
            } else {
                // show fixed clues slightly differently
                if (fixed[i][j]) printf(" %d* ", puzzle[i][j]);
                else printf(" %d  ", puzzle[i][j]);
            }
        }
        printf("\n");
    }
    printf("\n(* means given clue)\n");
}

static int validate_no_triples(int puzzle[SIZE][SIZE]) {
    // Check rows
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE - 2; j++) {
            int a = puzzle[i][j], b = puzzle[i][j + 1], c = puzzle[i][j + 2];
            if (a != -1 && a == b && b == c) return 0;
        }
    }
    // Check cols
    for (int j = 0; j < SIZE; j++) {
        for (int i = 0; i < SIZE - 2; i++) {
            int a = puzzle[i][j], b = puzzle[i + 1][j], c = puzzle[i + 2][j];
            if (a != -1 && a == b && b == c) return 0;
        }
    }
    return 1;
}

static int validate_counts(int puzzle[SIZE][SIZE]) {
    int half = SIZE / 2;

    // rows
    for (int i = 0; i < SIZE; i++) {
        int z = 0, o = 0, e = 0;
        for (int j = 0; j < SIZE; j++) {
            if (puzzle[i][j] == 0) z++;
            else if (puzzle[i][j] == 1) o++;
            else e++;
        }
        if (z > half || o > half) return 0;
        if (e == 0 && z != half) return 0; // fully filled row must have equal count
    }

    // cols
    for (int j = 0; j < SIZE; j++) {
        int z = 0, o = 0, e = 0;
        for (int i = 0; i < SIZE; i++) {
            if (puzzle[i][j] == 0) z++;
            else if (puzzle[i][j] == 1) o++;
            else e++;
        }
        if (z > half || o > half) return 0;
        if (e == 0 && z != half) return 0;
    }

    return 1;
}

static int is_fully_filled(int puzzle[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            if (puzzle[i][j] == -1) return 0;
    return 1;
}

static int submit_check(int puzzle[SIZE][SIZE], int rowT[SIZE], int colT[SIZE]) {
    // must pass rules
    if (!validate_no_triples(puzzle)) return 0;
    if (!validate_counts(puzzle)) return 0;

    // must be fully filled
    if (!is_fully_filled(puzzle)) return 0;

    // match row decimal targets
    for (int i = 0; i < SIZE; i++) {
        int bits[SIZE];
        for (int j = 0; j < SIZE; j++) bits[j] = puzzle[i][j];
        if (bits_to_dec_int(bits, SIZE) != rowT[i]) return 0;
    }

    // match col decimal targets
    for (int j = 0; j < SIZE; j++) {
        int bits[SIZE];
        for (int i = 0; i < SIZE; i++) bits[i] = puzzle[i][j];
        if (bits_to_dec_int(bits, SIZE) != colT[j]) return 0;
    }

    return 1;
}

/* ===== CGI JSON output (unchanged idea) ===== */
static void run_cgi_json() {
    int board[MAX][MAX];
    int size = SIZE;

    generate_board(board, size);

    printf("Content-Type: application/json\n\n");
    printf("{\"board\":[");
    for (int i = 0; i < size; i++) {
        printf("[");
        for (int j = 0; j < size; j++) {
            printf("%d", board[i][j]);
            if (j < size - 1) printf(",");
        }
        printf("]");
        if (i < size - 1) printf(",");
    }
    printf("]}");
}

/* ===== Terminal Game ===== */
static void run_terminal_game() {
    int sol[MAX][MAX];
    generate_board(sol, SIZE);

    int solution[SIZE][SIZE];
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            solution[i][j] = sol[i][j];

    int rowT[SIZE], colT[SIZE];
    build_targets_from_solution(solution, rowT, colT);

    int fixed[SIZE][SIZE];
    make_puzzle_mask(fixed);

    int puzzle[SIZE][SIZE];
    init_puzzle_from_solution(solution, fixed, puzzle);

    time_t start = time(NULL);

    printf("\n==============================\n");
    printf("   Binary Sudoku (Terminal)\n");
    printf("   Size: %dx%d (ONLY 4x4)\n", SIZE, SIZE);
    printf("==============================\n");
    printf("Rules applied: (1) No 000/111  (2) Equal 0s/1s per full row/col\n");
    printf("Use hints to solve.\n");

    print_hints(rowT, colT);
    print_board(puzzle, fixed);

    while (1) {
        // show live rule warning
        int okRules = validate_no_triples(puzzle) && validate_counts(puzzle);
        if (!okRules) {
            printf("\n[!] Rule warning: currently puzzle violates rules (fix it before submit).\n");
        }

        printf("\nEnter move: row col value   (1-4, 1-4, 0/1)\n");
        printf("Type: 0 0 0  to SUBMIT |  -1 -1 -1  to QUIT\n");
        printf(">> ");

        int r, c, v;
        if (scanf("%d %d %d", &r, &c, &v) != 3) {
            printf("Invalid input. Please enter 3 numbers.\n");
            // clear input buffer
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            continue;
        }

        if (r == -1 && c == -1 && v == -1) {
            printf("Quit.\n");
            return;
        }

        if (r == 0 && c == 0 && v == 0) {
            if (!is_fully_filled(puzzle)) {
                printf("\n❌ Not fully filled. Fill all blanks first.\n");
            } else if (submit_check(puzzle, rowT, colT)) {
                time_t end = time(NULL);
                int elapsed = (int)difftime(end, start);
                printf("\n✅ CORRECT! SOLVED!\n");
                printf("Time: %d:%02d\n", elapsed / 60, elapsed % 60);
                print_board(puzzle, fixed);
                return;
            } else {
                printf("\n❌ Incorrect. Either rules/hints not matching.\n");
            }
            continue;
        }

        // Validate move range
        if (r < 1 || r > SIZE || c < 1 || c > SIZE) {
            printf("❌ Out of range. Row/Col must be 1..%d\n", SIZE);
            continue;
        }
        if (v != 0 && v != 1) {
            printf("❌ Only 0 or 1 allowed.\n");
            continue;
        }

        int i = r - 1;
        int j = c - 1;

        if (fixed[i][j]) {
            printf("❌ This is a fixed clue cell. You cannot change it.\n");
            continue;
        }

        puzzle[i][j] = v;

        // Reprint
        print_board(puzzle, fixed);
    }
}

int main() {
    // If running as CGI (Apache sets this)
    char *query = getenv("QUERY_STRING");
    if (query != NULL) {
        run_cgi_json();
    } else {
        run_terminal_game();
    }
    return 0;
}