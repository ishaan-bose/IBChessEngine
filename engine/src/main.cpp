#include "SmallButUsefulHelpers.hpp"
#include "attacks.hpp"
#include "board.hpp"
#include <iostream>
#include <sstream>
#include <string>


int main()
{
	// InitSlidingAttacks()
	// board = start position
	//
	// while a line can be read:
	//     take the first word
	//     "uci"        -> id lines, uciok
	//     "isready"    -> readyok
	//     "ucinewgame" -> reset the board
	//     "position"   -> build the board
	//                       startpos: use the start FEN
	//                       fen: join the next six words
	//                       then, for each word after "moves": match and apply
	//     "go"         -> print bestmove + first legal move
	//                       (no legal moves: bestmove 0000)
	//     "quit"       -> leave the loop
	
	std::string line;
	
	InitSlidingAttacks();
	auto board = BoardFromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
	
	Move firstLegalMove = {0};
	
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
					fen += part + " ";      // += adds on; = would overwrite
				}
				board = BoardFromFen(fen);
			}
			else if (command == "startpos")
			{
				board = BoardFromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
			}

			std::string moveString;
			words >> moveString;            // throws away the word "moves"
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
			int wtime, btime, winc, binc, depth, movetime;
			bool isInfiniteDepth = false;
			std::string word;
			while (words >> word)
			{
				if (word == "wtime")
				{
					words >> wtime;
				}
				else if (word == "btime")
				{
					words >> btime;
				}
				else if (word == "winc")
				{
					words >> winc;
				}
				else if (word == "binc")
				{
					words >> binc;
				}
				else if (word == "depth")
				{
					words >> depth;
				}
				else if (word == "infinite")
				{
					isInfiniteDepth = true;
				}
			}
			
			//PLACEHOLDER CODE TO BE REPLACED BY SEARCH LATER
			
			MoveList list;
			GenerateLegalMoves(board, list);
			Move BestMove = list.moves[0];

			if (list.count == 0)
			{
				std::cout << "bestmove 0000" << std::endl;
			}
			else
			{
				std::cout << "bestmove " << MoveToString(BestMove) << std::endl;
			}
			
			//PLACEHOLDER END
		}
	}
	
	return 0;
}
