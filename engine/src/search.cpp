#include "search.hpp"
#include "SmallButUsefulHelpers.hpp"
#include "bitboard.hpp"
#include "board.hpp"
#include "move.hpp"
#include "movegen.hpp"
#include "nnue.hpp"
#include "zobrist.hpp"
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits.h>
#include <algorithm>
#include <limits>
#include <optional>
#include <ostream>
#include <atomic>
#include <vector>

#define as static_cast

using Clock = std::chrono::steady_clock;

static Clock::time_point deadline;
static bool stopped = false;
static std::uint64_t nodes = 0;
static int rootDepth = 0;

static std::atomic<bool> stopRequested = false;

void RequestStop() { stopRequested = true; }
void ClearStop()   { stopRequested = false; }
bool StopRequested() { return stopRequested; }

static std::vector<std::uint64_t> history;

constexpr int MAX_REPETITION_LOOKBACK = 16;	// very little gain in looking back further than this for repetition since its very unlikely
// and so what if it happens? big deal, the position in that search path is probably doomed anyways

static bool IsDraw(const Board& board)
{
	if(board.halfMoveClock >= 100)
		return true;
	
	// the real chess rule is 3 fold repetition but this one on purpose flags it as a draw
	// just on the second occurence, because its not worth implementing that extra logic
	// since practically speaking, it is extremely likely that if the position repeated twice, it probably
	// is heading to a draw anyways
	for (int back = 4; back <= MAX_REPETITION_LOOKBACK; back += 2)
	{
		if(back <= board.halfMoveClock && back <= history.size())
			if(history[history.size() - back] == board.hash)
				return true;
	}
	
	return false;
}

static void CheckTime()
{
    nodes++;

    if (rootDepth > 1 && nodes % 2048 == 0 && (stopRequested || Clock::now() >= deadline))
		stopped = true;
}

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
// also, the ordering of the lines of code here matters VERY MUCH, dont simply swap it around, only few of them are swappable
int MiniMaxAlphaBeta(const Board& board, int depth, int alpha, int beta, bool maximizingPlayer, int ply, const Accumulators& accs)
{
	CheckTime();
	if (stopped) return 0;
	
	if (IsDraw(board)) return 0;
	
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
			history.push_back(board.hash);     // the position we are leaving
			auto eval = MiniMaxAlphaBeta(copyOfBoard, depth - 1, alpha, beta, false, ply + 1, childAccs);
			history.pop_back();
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
			history.push_back(board.hash);
			auto eval = MiniMaxAlphaBeta(copyOfBoard, depth - 1, alpha, beta, true,  ply + 1, childAccs);
			history.pop_back();
			minEval = std::min(minEval, eval);
			beta = std::min(beta, eval);
			if(beta <= alpha)
				break;
		}
		
		return minEval;
	}
}


// almost the same as the FindBestMove from the previous commits, just a small tweak to search the previous best if it existed
// we then search the previous best first before other things because statistically that is still probably the best one
// and even if not, it helps do pruning of branches tremendously.
static Move SearchRoot(const Board& board, int depth, std::optional<Move> previousBest, int& score)
{
	MoveList listOfMoves;
	GenerateLegalMoves(board, listOfMoves);
	Arr<int, 256> scores;
	ScoreMoves(board, listOfMoves, scores);
	
	if (previousBest)
	{
		for (int i = 0; i < listOfMoves.count; i++)
		{
			auto move = listOfMoves.moves[i];
			bool isSame = (previousBest->from == move.from) && (previousBest->to == move.to)
				&& (previousBest->type == MoveType::promotion
					? move.promotionPiece == previousBest->promotionPiece
					: move.type == previousBest->type);
			if (isSame)
			{
				scores[i] = 1000;
				break;
			}
		}
	}
	
	std::optional<Move> bestMove;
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
			history.push_back(board.hash);
			auto eval = MiniMaxAlphaBeta(copyOfBoard, depth - 1, maxEval, std::numeric_limits<int>::max(), false, 1, childAccs);
			history.pop_back();
			if (stopped) break;
			if (eval > maxEval)
			{
				maxEval = eval;
				bestMove = currentMove;
			}
		}
		
		score = maxEval;
		return bestMove.value_or(Move{});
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
			history.push_back(board.hash);
			auto eval = MiniMaxAlphaBeta(copyOfBoard, depth - 1, std::numeric_limits<int>::lowest(), minEval, true, 1, childAccs);
			history.pop_back();
			if (stopped) break;
			if (eval < minEval)
			{
				minEval = eval;
				bestMove = currentMove;
			}
		}
		
		score = minEval;
		return bestMove.value_or(Move{});
	}
}

static void PrintInfo(int depth, int score, Move best, Clock::time_point start, bool white)
{
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();

    if (!white) score = -score;   // UCI wants the side to move's view

    std::cout << "info depth " << depth;

    if (std::abs(score) > MATE - 1000)
    {
        const int moves = (MATE - std::abs(score) + 1) / 2;
        std::cout << " score mate " << (score > 0 ? moves : -moves);
    }
    else
        std::cout << " score cp " << score;

    std::cout << " nodes " << nodes
              << " nps " << nodes * 1000 / (ms + 1)
              << " time " << ms
              << " pv " << MoveToString(best) << std::endl;
}

Move FindBestMove(const Board& board, int maxDepth, TimeLimit limit, const std::vector<Key>& gameHistory)
{
	history = gameHistory;
	history.reserve(gameHistory.size() + 128);
	
	#ifndef NDEBUG
		std::cout << "info string history " << history.size() << std::endl;
	#endif
	
	const auto start = Clock::now();
    deadline = start + std::chrono::milliseconds(limit.hard);
    stopped = false;
    nodes = 0;

    std::optional<Move> bestMove;
    for (int depth = 1; depth <= maxDepth; depth++)
    {

        int score = 0;
		rootDepth = depth;
		Move result = SearchRoot(board, depth, bestMove, score);
		if (stopped) break;
		bestMove = result;
		PrintInfo(depth, score, result, start, board.WhoToMove == Colour::white);
		
		if (Clock::now() - start >= std::chrono::milliseconds(limit.soft / 2))
			break;
    }
    return *bestMove;
}

int Quiescence(const Board& board, int alpha, int beta, bool maximizingPlayer, int ply, const Accumulators& accs)
{
	CheckTime();
	if (stopped) return 0;
	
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
