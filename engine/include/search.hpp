#pragma once

#include "SmallButUsefulHelpers.hpp"
#include "board.hpp"
#include "move.hpp"
#include "nnue.hpp"
#include "zobrist.hpp"
#include <vector>

constexpr int MATE = 30000;

int MiniMaxAlphaBeta(const Board& board, int depth, int alpha, int beta, bool maximizingPlayer, int ply, const Accumulators& acc);

Move FindBestMove(const Board& board, int maxDepth, TimeLimit limit, const std::vector<Key>& gameHistory);

bool InCheck(const Board& board);

int Quiescence(const Board& board, int alpha, int beta, bool maximizingPlayer, int ply, const Accumulators& accs);


void RequestStop();
void ClearStop();
bool StopRequested();