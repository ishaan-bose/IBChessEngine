#include "bitboard.hpp"
#include "board.hpp"
#include <initializer_list>
#include <iostream>

int main()
{
	BitBoard board = 0;

	// starting position, so rows 0, 1, 6 and 7 are filled
	for (int i : {0, 1, 6, 7})
	{
		for (int j = 0; j < 8; j++)
		{
			SetBit(board, GetSquare(i, j));
		}
	}

	PrintBitboard(board);
	
	std::cout << "\n\n=======================\n\n";

	// test of PrintBoard with the normal starting position
	using enum PieceType;
	Board game;
	Arr<PieceType, 8> backRank = {rook, knight, bishop, queen, king, bishop, knight, rook};

	for (int j = 0; j < 8; j++)
	{
		PutPiece(game, Colour::white, backRank[j], GetSquare(0, j));
		PutPiece(game, Colour::white, pawn, GetSquare(1, j));
		PutPiece(game, Colour::black, pawn, GetSquare(6, j));
		PutPiece(game, Colour::black, backRank[j], GetSquare(7, j));
	}

	PrintBoard(game);
}
