#pragma once
#include "bitboard.hpp"
#include <array>
#include <cstddef>

template <typename T, std::size_t N>
using Arr = std::array<T, N>;

extern const Arr<BitBoard, 64> KnightAttacks;
extern const Arr<BitBoard, 64> KingAttacks;
extern const Arr<Arr<BitBoard, 64>, 2> PawnAttacks;

Arr<BitBoard, 64> MakeKnightAttacks();
Arr<BitBoard, 64> MakeKingAttacks();

void InitSlidingAttacks();
BitBoard RookAttacks(int square, BitBoard occupied);
BitBoard BishopAttacks(int square, BitBoard occupied);
BitBoard QueenAttacks(int square, BitBoard occupied);

Arr<Arr<BitBoard, 64>, 2> MakePawnAttacks();

extern std::array<std::array<BitBoard, 64>, 64> Between;
extern std::array<std::array<BitBoard, 64>, 64> Line;