#include "search.hpp"
#include "bitboard.hpp"
#include "board.hpp"
#include "move.hpp"
#include "movegen.hpp"
#include "nnue.hpp"
#include <limits.h>
#include <algorithm>
#include <limits>
#include <optional>

#define as static_cast

static int ScoreMove(const Board& board, Move move)
{
	if (move.type == MoveType::enPassant)
		return 10;
	
	auto ourColour = board.WhoToMove;
	auto enemyColour = (ourColour == Colour::white) ? Colour::black : Colour::white;
	const int attacker = as<int>(*PieceOn(board, ourColour, move.from));
	
	for (auto victim : {PieceType::pawn, PieceType::knight, PieceType::bishop, PieceType::rook, PieceType::queen, PieceType::king})
	{
		if (TestBit(board.pieces[as<int>(enemyColour)][as<int>(victim)], move.to))
		{
			return 10 * (as<int>(victim) + 1) - attacker;
		}
	}
	
	return 0;
}

static void ScoreMoves(const Board& board, const MoveList& list, Arr<int, 256>& scores)
{
    // scores[i] = ScoreMove(board, list.moves[i]) for i < list.count
	for (int i = 0; i < list.count; i++)
	{
		scores[i] = ScoreMove(board, list.moves[i]);
	}
}

//literally just selection sort.
// this could be the priority queues kinda thing as well, it effectively is the same thing
// but not implementing it how that is usually implemented because most of the time its going to be around
// ~35 moves per position on average and not worth it for such a small number
static Move PickMove(MoveList& list, Arr<int, 256>& scores, int start)
{
    // swaps the best scoring move in [start, count) into position start
	int best = start;
	for (int i = start + 1; i < list.count; i++)
	{
		if (scores[i] > scores[best])
			best = i;
	}
	
	std::swap(list.moves[start], list.moves[best]);
	std::swap(scores[start], scores[best]);
	
	return list.moves[start];
}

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
	Arr<int, 256> scores;
	ScoreMoves(board, listOfMoves, scores);
	
	if (listOfMoves.count == 0)
	{
		if (!InCheck(board)) return 0;
		return maximizingPlayer ? -MATE + ply : MATE - ply;	//second case is the stalemate case
	}
	
	   
	
	if (maximizingPlayer)
	{
		int maxEval = std::numeric_limits<int>::lowest();	// technically supposed to be -inf but this is more than good enough
		for (int i = 0; i < listOfMoves.count; i++)
		{
			PickMove(listOfMoves, scores, i);
			auto move = listOfMoves.moves[i];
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
		for (int i = 0; i < listOfMoves.count; i++)
		{
			PickMove(listOfMoves, scores, i);
			auto move = listOfMoves.moves[i];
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
	Arr<int, 256> scores;
	ScoreMoves(board, listOfMoves, scores);
	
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
		for (int i = 0; i < listOfMoves.count; i++)
		{
			PickMove(listOfMoves, scores, i);
			auto currentMove = listOfMoves.moves[i];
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
		for (int i = 0; i < listOfMoves.count; i++)
		{
			PickMove(listOfMoves, scores, i);
			auto currentMove = listOfMoves.moves[i];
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
	Arr<int, 256> scores;
	ScoreMoves(board, listOfMoves, scores);
	
	// no depth stuff for quiescence
	
	if (listOfMoves.count == 0 && inCheck)
	{
		return maximizingPlayer ? -MATE + ply : MATE - ply;
	}
		
	if (maximizingPlayer)
	{
		int maxEval = (inCheck) ? -MATE : standPat;	//standpat used instead of the lowest
		for (int i = 0; i < listOfMoves.count; i++)
		{
			PickMove(listOfMoves, scores, i);
			auto move = listOfMoves.moves[i];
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
		for (int i = 0; i < listOfMoves.count; i++)
		{
			PickMove(listOfMoves, scores, i);
			auto move = listOfMoves.moves[i];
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

