#include "SmallButUsefulHelpers.hpp"
#include "attacks.hpp"
#include "board.hpp"
#include "move.hpp"
#include "movegen.hpp"
#include "nnue.hpp"
#include "search.hpp"
#include <iostream>
#include <sstream>
#include <string>

int main()
{	
	std::string line;
	
	InitSlidingAttacks();
	
	if (!LoadEmbeddedNetwork())
	{
		std::cerr << "could not load the network" << std::endl;
		return 1;
	}	
	
	auto board = BoardFromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
	
	while (std::getline(std::cin, line))
	{
		std::istringstream words(line);
		std::string command;
		
		words >> command;

		if (command == "uci")
		{
			std::cout << "id name IBChessEngine(V1.0)" << std::endl;	   // endl instead of \n because flushing is important now
			std::cout << "id author Ishaan Bose" << std::endl;
			std::cout << "uciok" << std::endl;
		}
		else if (command == "isready")
		{
			std::cout << "readyok" << std::endl;
		}
		else if (command == "ucinewgame")
		{
			board = BoardFromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
		}
		else if (command == "position")
		{
			words >> command;
			if (command == "fen")
			{
				std::string fen, part;
				for (int i = 0; i < 6; i++)
				{
					words >> part;
					fen += part + " ";
				}
				board = BoardFromFen(fen);
			}
			else if (command == "startpos")
			{
				board = BoardFromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
			}

			std::string moveString;
			words >> moveString;
			while (words >> moveString)
			{
				MakeMoveFromString(board, moveString);
			}
		}
		else if (command == "quit")
		{
			break;
		}
		else if (command == "go")
		{
			int wtime = 0, btime = 0, winc = 0, binc = 0;
			int movestogo = 0, depth = 0, movetime = 0;
			std::string word;

			while (words >> word)
			{
				if      (word == "wtime")     words >> wtime;
				else if (word == "btime")     words >> btime;
				else if (word == "winc")      words >> winc;
				else if (word == "binc")      words >> binc;
				else if (word == "movestogo") words >> movestogo;
				else if (word == "depth")     words >> depth;
				else if (word == "movetime")  words >> movetime;
			}

			const bool white = board.WhoToMove == Colour::white;
			TimeLimit limit = ComputeTimeLimit(white ? wtime : btime,
											   white ? winc : binc,
											   movestogo);
			int maxDepth = 64;
			const int noLimit = 1'000'000;   // about 11 days

			if (movetime > 0)
				limit = {noLimit, std::max(movetime - 50, 10)};

			if (depth > 0)
			{
				maxDepth = depth;
				if (wtime == 0 && btime == 0 && movetime == 0)
					limit = {noLimit, noLimit};
			}

			MoveList list;
			GenerateLegalMoves(board, list);

			if (list.count == 0)
				std::cout << "bestmove 0000" << std::endl;
			else
				std::cout << "bestmove " << MoveToString(FindBestMove(board, maxDepth, limit)) << std::endl;
		}
	}
	
	return 0;
}
