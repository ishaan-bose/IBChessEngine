#include "bitboard.hpp"
#include <bit>
#include <iostream>

int RankToRow(int rank)
{
	return rank-1;
}

int FileToColumn(int file)
{
	return file-1;
}

int ColumnToFile(int column)
{
	return column+1;
}

int RowToRank(int row)
{
	return row+1;
}

void SetBit(BitBoard& board, int square)
{
	board = board | 1ULL<<square;
}

bool TestBit(BitBoard board, int square)
{
	return board & 1ULL<<square;
}

void PrintBitboard(BitBoard board)
{
	for (int i = 7; i >= 0; i--)
	{
		std::cout << RowToRank(i) << ' ';
		for (int j = 0; j < 8; j++) 
		{
			std::cout << (TestBit(board, GetSquare(i, j)) ? 'P' : '.') << ' ';
		}
		std::cout << '\n';
	}
	std::cout << "  a b c d e f g h\n";
}

int PopLowestSquare(BitBoard& board)
{
	int LowestSquare = std::countr_zero(board);	//return the position of the lowest 1
	board &= board - 1;	//little confusing if you dont know what is happening
	// so basically when we subtract by 1, the lowest 1 becomes 0 and every zero before it becomes a 1
	// and then when we do the AND operation with the original b, all those now 0 turned into 1's 
	// goes back to being a 0. effectively the lowest 1 now just directly becomes a 0, all within probably
	// 2 instructions I think
	
	return LowestSquare;
}

BitBoard StraightAttacks(int square, BitBoard occupied)
{
    BitBoard result = 0;
	
	int row = square / 8;
	int col = square % 8;
	
	while (row < 7)
	{
		row += 1;
		SetBit(result, GetSquare(row, col));
		if(TestBit(occupied, GetSquare(row, col)))
		{
			break;
		}
	}
	
	row = square / 8;
	col = square % 8;
	
	while (row > 0)
	{
		row -= 1;
		SetBit(result, GetSquare(row, col));
		if(TestBit(occupied, GetSquare(row, col)))
		{
			break;
		}
	}
	
	row = square / 8;
	col = square % 8;
	
	while(col < 7)
	{
		col += 1;
		SetBit(result, GetSquare(row, col));
		if(TestBit(occupied, GetSquare(row, col)))
		{
			break;
		}
	}
	
	row = square / 8;
	col = square % 8;
	
	while(col > 0)
	{
		col -= 1;
		SetBit(result, GetSquare(row, col));
		if(TestBit(occupied, GetSquare(row, col)))
		{
			break;
		}
	}
	
    return result;
}

BitBoard DiagonalAttacks(int square, BitBoard occupied)
{
    BitBoard result = 0;
	
	int row = square / 8;
	int col = square % 8;
	
	while (row < 7 && col < 7)
	{
		row += 1;
		col += 1;
		SetBit(result, GetSquare(row, col));
		if(TestBit(occupied, GetSquare(row, col)))
		{
			break;
		}
	}
	
	row = square / 8;
	col = square % 8;
	
	while (row < 7 && col > 0)
	{
		row += 1;
		col -= 1;
		SetBit(result, GetSquare(row, col));
		if(TestBit(occupied, GetSquare(row, col)))
		{
			break;
		}
	}
	
	row = square / 8;
	col = square % 8;
	
	while (row > 0 && col < 7)
	{
		row -= 1;
		col += 1;
		SetBit(result, GetSquare(row, col));
		if(TestBit(occupied, GetSquare(row, col)))
		{
			break;
		}
	}
	
	row = square / 8;
	col = square % 8;
	
	while (row > 0 && col > 0)
	{
		row -= 1;
		col -= 1;
		SetBit(result, GetSquare(row, col));
		if(TestBit(occupied, GetSquare(row, col)))
		{
			break;
		}
	}
	
    return result;
}