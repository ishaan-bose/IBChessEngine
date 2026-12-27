#pragma once
#include "bitboard.hpp"
#include <array>

extern const std::array<BitBoard, 64> KnightAttacks;
extern const std::array<BitBoard, 64> KingAttacks;

std::array<BitBoard, 64> MakeKnightAttacks();
std::array<BitBoard, 64> MakeKingAttacks();

void InitSlidingAttacks();
BitBoard RookAttacks(int square, BitBoard occupied);
BitBoard BishopAttacks(int square, BitBoard occupied);
BitBoard QueenAttacks(int square, BitBoard occupied);