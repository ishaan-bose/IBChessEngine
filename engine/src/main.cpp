#include "SmallButUsefulHelpers.hpp"
#include "attacks.hpp"
#include "board.hpp"
#include "move.hpp"
#include "movegen.hpp"
#include "nnue.hpp"
#include "search.hpp"
#include "zobrist.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <chrono>
#include <vector>


int main()
{	
	std::string line;
	
	InitSlidingAttacks();
	
	if (!LoadEmbeddedNetwork())
	{
		std::cerr << "could not load the network" << std::endl;
		return 1;
	}	
	
	Zobrist::Init();
		
	auto board = BoardFromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
	
	std::vector<Key> gameHistory;
	gameHistory.reserve(256);	// reserving vectors always a good practice :)
	
	std::thread searchThread;

	auto stopSearch = [&]
	{
		RequestStop();
		if (searchThread.joinable()) searchThread.join();
	};
	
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
			gameHistory.clear();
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
			
			gameHistory.clear();
			
			std::string moveString;
			words >> moveString;
			while (words >> moveString)
			{
				gameHistory.push_back(board.hash);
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
			
			bool infinite = false;

			while (words >> word)
			{
				if      (word == "wtime")     words >> wtime;
				else if (word == "btime")     words >> btime;
				else if (word == "winc")      words >> winc;
				else if (word == "binc")      words >> binc;
				else if (word == "movestogo") words >> movestogo;
				else if (word == "depth")     words >> depth;
				else if (word == "movetime")  words >> movetime;
				else if (word == "infinite") infinite = true;
			}

			const bool white = board.WhoToMove == Colour::white;
			TimeLimit limit = ComputeTimeLimit(white ? wtime : btime,
											   white ? winc : binc,
											   movestogo);
			int maxDepth = 64;
			const int noLimit = 100'000'000;	// about 1.15 days

			if (movetime > 0)
				limit = {noLimit, std::max(movetime - 50, 10)};

			if (depth > 0)
			{
				maxDepth = depth;
				if (wtime == 0 && btime == 0 && movetime == 0)
					limit = {noLimit, noLimit};
			}
			
			if (infinite) limit = {noLimit, noLimit};

			stopSearch();   // end any earlier search
			ClearStop();

			searchThread = std::thread([board, maxDepth, limit, infinite, gameHistory]
			{
				MoveList list;
				GenerateLegalMoves(board, list);

				Move best{};
				if (list.count > 0) best = FindBestMove(board, maxDepth, limit, gameHistory);

				// UCI: after "go infinite", answer only once told to stop
				while (infinite && !StopRequested())
					std::this_thread::sleep_for(std::chrono::milliseconds(5));

				std::cout << "bestmove " << (list.count > 0 ? MoveToString(best) : "0000") << std::endl;
			});
		}
		else if (command == "stop")
		{
			stopSearch();
		}
	}
	
	stopSearch();
	
	return 0;
}
