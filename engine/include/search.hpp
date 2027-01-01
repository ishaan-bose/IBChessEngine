#pragma once

#include "board.hpp"
#include "move.hpp"

constexpr int MATE = 30000;

int MiniMaxAlphaBeta(const Board& board, int depth, int alpha, int beta, bool maximizingPlayer, int ply);

Move FindBestMove(const Board& board, int depth);

bool InCheck(const Board& board);

int Quiescence(const Board& board, int alpha, int beta, bool maximizingPlayer, int ply);