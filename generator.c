#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "sudoku.h"

void shuffle(int *arr, int n)
{
    for (int i = 0; i < n; i++)
    {
        int j = rand() % n;
        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}

void generate_board(int board[MAX][MAX], int size)
{
    srand(time(NULL));

    for (int i = 0; i < size; i++)
    {
        for (int j = 0; j < size; j++)
        {
            board[i][j] = (i + j) % 2;
        }
    }

    for (int i = 0; i < size; i++)
    {
        if (rand() % 2)
        {
            for (int j = 0; j < size; j++)
            {
                board[i][j] = 1 - board[i][j];
            }
        }
    }
}