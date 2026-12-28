#pragma once
#include "bitboard.hpp"
#include "board.hpp"
#include "move.hpp"
#include <cstdint>

BitBoard Occupancy(const Board& board, Colour colour);

bool IsSquareAttacked(const Board& board, int square, Colour by, BitBoard occupied);

void GenerateLegalMoves(const Board& board, MoveList& list);

void MakeMove(Board& board, Move move);

std::uint64_t Perft(const Board& board, int depth);