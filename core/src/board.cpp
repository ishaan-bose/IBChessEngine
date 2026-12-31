#include "board.hpp"
#include "bitboard.hpp"
#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>

#define as static_cast

void PutPiece(Board& board, Colour colour, PieceType type, int square)
{
	SetBit(board.pieces[as<size_t>(colour)][as<size_t>(type)], square);
}

void PrintBoard(const Board &board)
{
	using enum PieceType;
	
	for (int i = 7; i >= 0; i--)
	{
		std::cout << RowToRank(i) << ' ';
		for (int j = 0; j < 8; j++) 
		{
			char symbol = '.';	// stays a dot if no piece is found on this square
			for (auto colour : {Colour::white, Colour::black})
			{
				for (auto piece : {pawn, knight, bishop, rook, queen, king})
				{
					if (TestBit(board.pieces[as<size_t>(colour)][as<size_t>(piece)], GetSquare(i, j)))
					{
						symbol = PieceEnumToChar(piece, colour);
					}
				}
			}
			std::cout << symbol << ' ';
		}
		std::cout << '\n';
	}
	std::cout << "  a b c d e f g h\n";
}

Board BoardFromFen(const std::string& fen)
{
	Board board;
	
	std::istringstream input(fen);
	std::string pieces, side, castling, enPassant;
	input >> pieces >> side >> castling >> enPassant;
	
	std::istringstream ranks(pieces);
	std::string rankText;
	
	for (int i = 7; i >= 0; i--)
	{
		std::getline(ranks, rankText, '/');
		int col = 0;

		for (char curSquare : rankText)
		{
			switch (curSquare)
			{
				case 'p':
					PutPiece(board, Colour::black, PieceType::pawn, GetSquare(i, col));
					col++;
					break;

				case 'n':
					PutPiece(board, Colour::black, PieceType::knight, GetSquare(i, col));
					col++;
					break;

				case 'b':
					PutPiece(board, Colour::black, PieceType::bishop, GetSquare(i, col));
					col++;
					break;

				case 'r':
					PutPiece(board, Colour::black, PieceType::rook, GetSquare(i, col));
					col++;
					break;

				case 'q':
					PutPiece(board, Colour::black, PieceType::queen, GetSquare(i, col));
					col++;
					break;

				case 'k':
					PutPiece(board, Colour::black, PieceType::king, GetSquare(i, col));
					col++;
					break;

				case 'P':
					PutPiece(board, Colour::white, PieceType::pawn, GetSquare(i, col));
					col++;
					break;

				case 'N':
					PutPiece(board, Colour::white, PieceType::knight, GetSquare(i, col));
					col++;
					break;

				case 'B':
					PutPiece(board, Colour::white, PieceType::bishop, GetSquare(i, col));
					col++;
					break;

				case 'R':
					PutPiece(board, Colour::white, PieceType::rook, GetSquare(i, col));
					col++;
					break;

				case 'Q':
					PutPiece(board, Colour::white, PieceType::queen, GetSquare(i, col));
					col++;
					break;

				case 'K':
					PutPiece(board, Colour::white, PieceType::king, GetSquare(i, col));
					col++;
					break;


				case '1': case '2': case '3': case '4':
				case '5': case '6': case '7': case '8':
					col += curSquare - '0';
					break;
			}
		}
	}
	
	board.WhoToMove = (side[0] == 'w') ? Colour::white : Colour::black;
	
	board.castlingRights |= (castling.find('K') != std::string::npos) ? 1 : 0;
	board.castlingRights |= (castling.find('Q') != std::string::npos) ? 2 : 0;
	board.castlingRights |= (castling.find('k') != std::string::npos) ? 4 : 0;
	board.castlingRights |= (castling.find('q') != std::string::npos) ? 8 : 0;
	
	board.enPassantSquare =  (enPassant[0] == '-') ? -1 : GetSquare(enPassant[1] - '1', enPassant[0] - 'a');
	
	int halfMoveClockNum, FullMoveNum;
	if( input >> halfMoveClockNum ) board.halfMoveClock = halfMoveClockNum;
	if( input >> FullMoveNum ) board.fullMoveNumber = FullMoveNum;
	
	return board;
}

//not needed rn I think

// board.cpp
/*
Board FlipBoard(const Board& board)
{
	Board flipped = board;   // copies the move counters too

	// flip top to bottom AND swap colours, in one go
	for (int type = 0; type < 6; type++)
	{
		flipped.pieces[0][type] = __builtin_bswap64(board.pieces[1][type]);
		flipped.pieces[1][type] = __builtin_bswap64(board.pieces[0][type]);
	}

	// bits 0,1 are White's rights, bits 2,3 are Black's: swap the pairs
	flipped.castlingRights = static_cast<OneByteData>(
		((board.castlingRights & 0b0011) << 2) | (board.castlingRights >> 2));

	if (board.enPassantSquare != -1)
		flipped.enPassantSquare = static_cast<OneByteSignedData>(board.enPassantSquare ^ 56);

	flipped.WhoToMove = (board.WhoToMove == Colour::white) ? Colour::black : Colour::white;

	return flipped;
}
*/