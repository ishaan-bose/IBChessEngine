#include "search.hpp"
#include "bitboard.hpp"
#include "board.hpp"
#include "move.hpp"
#include "movegen.hpp"
#include "nnue.hpp"
#include <limits.h>
#include <algorithm>
#include <limits>

#define as static_cast

bool InCheck(const Board& board)
{
	auto ourColour = board.WhoToMove;
	auto enemyColour = (ourColour == Colour::white) ? Colour::black : Colour::white;
	auto ourKingBitBoard = board.pieces[as<int>(ourColour)][as<int>(PieceType::king)];
	
	auto allPieces = Occupancy(board, Colour::white) | Occupancy(board, Colour::black);
	
	auto KingSquare = PopLowestSquare(ourKingBitBoard);
	return IsSquareAttacked(board, KingSquare, enemyColour, allPieces);
}

// this is the minimax algorithm with alpha beta pruning
// learnt and understood this concept from Sebastian Lague. credits to his video
// at https://youtu.be/l-hh51ncgDI?si=vBlMfhgnyFj1tX2D
// code is also taken from his video and made suited to C++ and my engine
int MiniMaxAlphaBeta(const Board& board, int depth, int alpha, int beta, bool maximizingPlayer, int ply, const Accumulators& accs)
{
	if (depth == 0)
		return Quiescence(board, alpha, beta, maximizingPlayer, ply, accs);
	
	MoveList listOfMoves;
	GenerateLegalMoves(board, listOfMoves);
	
	if (listOfMoves.count == 0)
	{
		if (!InCheck(board)) return 0;
		return maximizingPlayer ? -MATE + ply : MATE - ply;	//second case is the stalemate case
	}
	
	   
	
	if (maximizingPlayer)
	{
		int maxEval = std::numeric_limits<int>::lowest();	// technically supposed to be -inf but this is more than good enough
		for (auto move : listOfMoves)
		{
			auto copyOfBoard = board;
			MakeMove(copyOfBoard, move);
			auto childAccs = accs; 
			UpdateAccumulators(board, move, childAccs);
			auto eval = MiniMaxAlphaBeta(copyOfBoard, depth - 1, alpha, beta, false, ply + 1, childAccs);
			maxEval = std::max(maxEval, eval);
			alpha = std::max(alpha, eval);
			if(beta <= alpha)
				break;
		}
		
		return maxEval;
	}
	else
	{
		int minEval = std::numeric_limits<int>::max();	// technically supposed to be -inf but this is more than good enough
		for (auto move : listOfMoves)
		{
			auto copyOfBoard = board;
			MakeMove(copyOfBoard, move);
			auto childAccs = accs; 
			UpdateAccumulators(board, move, childAccs);
			auto eval = MiniMaxAlphaBeta(copyOfBoard, depth - 1, alpha, beta, true,  ply + 1, childAccs);
			minEval = std::min(minEval, eval);
			beta = std::min(beta, eval);
			if(beta <= alpha)
				break;
		}
		
		return minEval;
	}
}

Move FindBestMove(const Board& board, int depth)
{
	MoveList listOfMoves;
	GenerateLegalMoves(board, listOfMoves);
	
	Move bestMove;
	Accumulators rootAccs;
	RefreshAccumulators(board, rootAccs);
	
	if(listOfMoves.count == 0)
	{
		return {0, 0, MoveType::normal, PieceType::knight};
	}
	
	if (board.WhoToMove == Colour::white)
	{
		int maxEval = std::numeric_limits<int>::lowest();
		for (auto currentMove : listOfMoves)
		{
			auto copyOfBoard = board;
			MakeMove(copyOfBoard, currentMove);
			auto childAccs = rootAccs;
			UpdateAccumulators(board, currentMove, childAccs);
			auto eval = MiniMaxAlphaBeta(copyOfBoard, depth - 1, maxEval, std::numeric_limits<int>::max(), false, 1, childAccs);
			if (eval > maxEval)
			{
				maxEval = eval;
				bestMove = currentMove;
			}
		}
		
		return bestMove;
	}
	else // black to play, some stuff is flipped.
	{
		int minEval = std::numeric_limits<int>::max();
		for (auto currentMove : listOfMoves)
		{
			auto copyOfBoard = board;
			MakeMove(copyOfBoard, currentMove);
			auto childAccs = rootAccs;
			UpdateAccumulators(board, currentMove, childAccs);
			auto eval = MiniMaxAlphaBeta(copyOfBoard, depth - 1, std::numeric_limits<int>::lowest(), minEval, true, 1, childAccs);
			if (eval < minEval)
			{
				minEval = eval;
				bestMove = currentMove;
			}
		}
		
		return bestMove;
	}
}

int Quiescence(const Board& board, int alpha, int beta, bool maximizingPlayer, int ply, const Accumulators& accs)
{
	bool inCheck = InCheck(board);
	int standPat = 0;
	
	if(!inCheck)
	{
		standPat = Evaluate(accs, board.WhoToMove);
		
		if (maximizingPlayer)
		{
			if (standPat >= beta)
			{
				return standPat;
			}
			alpha = std::max(alpha, standPat);
		}
		else
		{
			if (standPat <= alpha)
			{
				return standPat;
			}
			beta = std::min(beta, standPat);
		}
	}

	//super similar logic to the MiniMaxAlphaBeta function with minor changes and tweaks
	
	auto enemyOccupancy = Occupancy(board, (board.WhoToMove == Colour::white) ? Colour::black : Colour::white);
	
	MoveList listOfMoves;
	GenerateLegalMoves(board, listOfMoves);
	
	// no depth stuff for quiescence
	
	if (listOfMoves.count == 0 && inCheck)
	{
		return maximizingPlayer ? -MATE + ply : MATE - ply;
	}
		
	if (maximizingPlayer)
	{
		int maxEval = (inCheck) ? -MATE : standPat;	//standpat used instead of the lowest
		for (auto move : listOfMoves)
		{
			if(!(TestBit(enemyOccupancy, move.to) || move.type == MoveType::enPassant) && !inCheck)
				continue;
			auto copyOfBoard = board;
			MakeMove(copyOfBoard, move);
			auto childAccs = accs; 
			UpdateAccumulators(board, move, childAccs);
			auto eval = Quiescence(copyOfBoard, alpha, beta, false, ply + 1, childAccs);	// quiescence is recursed instead
			maxEval = std::max(maxEval, eval);
			alpha = std::max(alpha, eval);
			if(beta <= alpha)
				break;
		}
		
		return maxEval;
	}
	else
	{
		int minEval = (inCheck) ?  MATE : standPat; //standpat used instead of the max
		for (auto move : listOfMoves)
		{
			if(!(TestBit(enemyOccupancy, move.to) || move.type == MoveType::enPassant) && !inCheck)
				continue;
			auto copyOfBoard = board;
			MakeMove(copyOfBoard, move);
			auto childAccs = accs; 
			UpdateAccumulators(board, move, childAccs);
			auto eval = Quiescence(copyOfBoard, alpha, beta, true, ply + 1, childAccs);
			minEval = std::min(minEval, eval);
			beta = std::min(beta, eval);
			if(beta <= alpha)
				break;
		}
		
		return minEval;
	}
}