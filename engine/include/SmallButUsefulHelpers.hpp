#pragma once
#include "bitboard.hpp"
#include "board.hpp"
#include "move.hpp"
#include "movegen.hpp"
#include <string>
#include <string_view>


inline void MakeMoveFromString(Board& board, std::string_view moveString)
{
	MoveList list;
	GenerateLegalMoves(board, list);
	int from = GetSquare(moveString[1] - '1', moveString[0] - 'a');
	int to = GetSquare(moveString[3] - '1', moveString[2] - 'a');
	PieceType promotionPiece = PieceType::knight;	//dummy if its not promotion type move
	
	if (moveString.length() == 5)
	{
		switch (moveString[4])
		{
			case 'q':
			{
				promotionPiece = PieceType::queen;
				break;
			}
			case 'r':
			{
				promotionPiece = PieceType::rook;
				break;
			}
			case 'b':
			{
				promotionPiece = PieceType::bishop;
				break;
			}
			// its already knight by default lol
		}
	}
	
	for (auto move : list)
	{
		if (move.from == from && move.to == to)
		{
			move.promotionPiece = promotionPiece;
			MakeMove(board, move);
			return;
		}
	}
}



inline std::string MoveToString(const Move& move)
{
	std::string StringMove(4, ' ');;
	char FromRow = move.from / 8;
	char FromCol = move.from % 8;
	char ToRow = move.to / 8;
	char ToCol = move.to % 8;
	
	StringMove[0] = FromCol + 'a';
	StringMove[1] = FromRow + '1';
	StringMove[2] = ToCol + 'a';
	StringMove[3] = ToRow + '1';
	
	if(move.type == MoveType::promotion)
	{
		switch (move.promotionPiece)
		{
                case PieceType::knight:
				{
					StringMove.append("n");
					break;
				}
                case PieceType::bishop:
				{
					StringMove.append("b");
					break;
				}
                case PieceType::rook:
				{
					StringMove.append("r");
					break;
				}
                case PieceType::queen:
				{
					StringMove.append("q");
					break;
				}
        }
	}
	
	return StringMove;
}