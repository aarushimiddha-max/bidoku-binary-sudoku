#include "sudoku.h"

int check_win(int board[MAX][MAX], int size)
{
    return is_valid_board(board, size);
}