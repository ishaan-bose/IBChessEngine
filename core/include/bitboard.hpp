#pragma once

#include <cstdint>
#include <cassert>

using BitBoard = std::uint64_t;
using OneByteData = std::uint8_t;
using TwoByteData = std::uint16_t;
using OneByteSignedData = std::int8_t;
using TwoByteSignedData = std::int16_t;

int RankToRow(int rank);
int ColumnToFile(int column);

int RowToRank(int row);
int FileToColumn(int file);

// using convention that column is the file but shifted by 1, 
// so it is from 0 through 7. similarly for row it is from 0 through 7
inline int GetSquare(OneByteData row, OneByteData column)
{
	return row*8 + column;
}

void SetBit(BitBoard& board, int square);
bool TestBit(BitBoard board, int square);

void PrintBitboard(BitBoard board);

int PopLowestSquare(BitBoard& board);

BitBoard StraightAttacks(int square, BitBoard occupied);  // up, down, left, right for rook and queen
BitBoard DiagonalAttacks(int square, BitBoard occupied);  // the four diagonals for bishop and queen 