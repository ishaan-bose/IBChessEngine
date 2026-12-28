#include "attacks.hpp"
#include "bitboard.hpp"
#include "board.hpp"
#include "move.hpp"
#include "movegen.hpp"
#include "gtest/gtest.h"
#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iomanip>
#include <iostream>
#include <string_view>

Board StartingBoard()
{
	using enum PieceType;
	Board board;
	Arr<PieceType, 8> backRank = {rook, knight, bishop, queen, king, bishop, knight, rook};

	for (int j = 0; j < 8; j++)
	{
		PutPiece(board, Colour::white, backRank[j], GetSquare(0, j));
		PutPiece(board, Colour::white, pawn, GetSquare(1, j));
		PutPiece(board, Colour::black, pawn, GetSquare(6, j));
		PutPiece(board, Colour::black, backRank[j], GetSquare(7, j));
	}

	return board;
}

TEST(Bitboard, GetSquareCorners)
{
	EXPECT_EQ(GetSquare(0, 0), 0);	// a1
	EXPECT_EQ(GetSquare(0, 7), 7);	// h1
	EXPECT_EQ(GetSquare(7, 0), 56);	// a8
	EXPECT_EQ(GetSquare(7, 7), 63);	// h8
}

TEST(Bitboard, SetAndTestBit)
{
	BitBoard board = 0;
	SetBit(board, 0);
	SetBit(board, 63);

	EXPECT_TRUE(TestBit(board, 0));
	EXPECT_TRUE(TestBit(board, 63));
	EXPECT_FALSE(TestBit(board, 32));
}

TEST(Bitboard, PopLowestSquare)
{
	BitBoard board = 0;
	SetBit(board, 40);
	SetBit(board, 5);

	EXPECT_EQ(PopLowestSquare(board), 5);
	EXPECT_EQ(PopLowestSquare(board), 40);
	EXPECT_EQ(board, 0u);
}

TEST(Pieces, CharConversionBothWays)
{
	using enum PieceType;
	for (auto colour : {Colour::white, Colour::black})
	{
		for (auto piece : {pawn, knight, bishop, rook, queen, king})
		{
			char letter = PieceEnumToChar(piece, colour);
			auto [gotPiece, gotColour] = CharToPieceEnum(letter);

			EXPECT_EQ(gotPiece, piece) << "letter " << letter;
			EXPECT_EQ(gotColour, colour) << "letter " << letter;
		}
	}
}

TEST(Attacks, Knight)
{
	auto table = MakeKnightAttacks();

	// from a1 a knight can only reach b3 and c2
	BitBoard expected = 0;
	SetBit(expected, GetSquare(2, 1));
	SetBit(expected, GetSquare(1, 2));
	EXPECT_EQ(table[GetSquare(0, 0)], expected);

	// from the middle (d4) it has all 8 moves
	EXPECT_EQ(std::popcount(table[GetSquare(3, 3)]), 8);

	// total number of knight moves over the whole board is 336
	int total = 0;
	for (BitBoard attacks : table)
	{
		total += std::popcount(attacks);
	}
	EXPECT_EQ(total, 336);
}

TEST(Attacks, King)
{
	auto table = MakeKingAttacks();

	// 3 moves from a corner (a1), 8 from the middle (d4), 420 over the whole board
	EXPECT_EQ(std::popcount(table[GetSquare(0, 0)]), 3);
	EXPECT_EQ(std::popcount(table[GetSquare(3, 3)]), 8);

	int total = 0;
	for (BitBoard attacks : table)
	{
		total += std::popcount(attacks);
	}
	EXPECT_EQ(total, 420);
}

TEST(Attacks, Pawn)
{
	auto table = MakePawnAttacks();
	EXPECT_EQ(PawnAttacks, table);	// the global one is filled the same way
	const auto& white = table[static_cast<std::size_t>(Colour::white)];
	const auto& black = table[static_cast<std::size_t>(Colour::black)];

	// from d4 white attacks c5 and e5, black attacks c3 and e3
	BitBoard expectedWhite = 0;
	SetBit(expectedWhite, GetSquare(4, 2));
	SetBit(expectedWhite, GetSquare(4, 4));
	EXPECT_EQ(white[GetSquare(3, 3)], expectedWhite);

	BitBoard expectedBlack = 0;
	SetBit(expectedBlack, GetSquare(2, 2));
	SetBit(expectedBlack, GetSquare(2, 4));
	EXPECT_EQ(black[GetSquare(3, 3)], expectedBlack);

	// on the side files there is only one attack, with no wrapping to the other side
	BitBoard onlyB3 = 0;
	SetBit(onlyB3, GetSquare(2, 1));
	EXPECT_EQ(white[GetSquare(1, 0)], onlyB3);	// white pawn on a2

	BitBoard onlyG6 = 0;
	SetBit(onlyG6, GetSquare(5, 6));
	EXPECT_EQ(black[GetSquare(6, 7)], onlyG6);	// black pawn on h7

	// nothing is beyond the last rank
	for (int j = 0; j < 8; j++)
	{
		EXPECT_EQ(white[GetSquare(7, j)], 0u) << "column " << j;
		EXPECT_EQ(black[GetSquare(0, j)], 0u) << "column " << j;
	}

	// 7 ranks with 14 attacks each, for both colours
	int totalWhite = 0;
	int totalBlack = 0;
	for (int square = 0; square < 64; square++)
	{
		totalWhite += std::popcount(white[square]);
		totalBlack += std::popcount(black[square]);
	}
	EXPECT_EQ(totalWhite, 98);
	EXPECT_EQ(totalBlack, 98);
}

TEST(Attacks, StraightStopsAtBlocker)
{
	// from a1 with a piece on a3 and nothing on the first rank
	BitBoard occupied = 0;
	SetBit(occupied, GetSquare(2, 0));

	BitBoard expected = 0;
	SetBit(expected, GetSquare(1, 0));
	SetBit(expected, GetSquare(2, 0));	// the blocker itself is included
	for (int j = 1; j < 8; j++)
	{
		SetBit(expected, GetSquare(0, j));
	}

	EXPECT_EQ(StraightAttacks(GetSquare(0, 0), occupied), expected);
}

TEST(Attacks, DiagonalStopsAtBlocker)
{
	// from a1 with a piece on c3
	BitBoard occupied = 0;
	SetBit(occupied, GetSquare(2, 2));

	BitBoard expected = 0;
	SetBit(expected, GetSquare(1, 1));
	SetBit(expected, GetSquare(2, 2));

	EXPECT_EQ(DiagonalAttacks(GetSquare(0, 0), occupied), expected);
}

TEST(Attacks, BetweenAndLineExamples)
{
	int a1 = GetSquare(0, 0);
	int d4 = GetSquare(3, 3);
	int h8 = GetSquare(7, 7);

	// between a1 and d4 are b2 and c3, without the ends
	BitBoard between = 0;
	SetBit(between, GetSquare(1, 1));
	SetBit(between, GetSquare(2, 2));
	EXPECT_EQ(Between[a1][d4], between);

	// the line through them is the whole diagonal from a1 to h8
	EXPECT_EQ(Line[a1][d4], 0x8040201008040201ULL);
	EXPECT_EQ(Line[d4][h8], 0x8040201008040201ULL);

	// the whole first rank and the whole a file
	EXPECT_EQ(Line[a1][GetSquare(0, 3)], 0x00000000000000FFULL);
	EXPECT_EQ(Line[a1][GetSquare(3, 0)], 0x0101010101010101ULL);

	// neighbours have nothing between them
	EXPECT_EQ(Between[a1][GetSquare(0, 1)], 0u);

	// a knight jump is not on any line, and neither is a square with itself
	EXPECT_EQ(Line[a1][GetSquare(2, 1)], 0u);
	EXPECT_EQ(Between[a1][GetSquare(2, 1)], 0u);
	EXPECT_EQ(Line[d4][d4], 0u);
	EXPECT_EQ(Between[d4][d4], 0u);
}

// every pair of squares, compared with a slow walk over the board
TEST(Attacks, BetweenAndLineAllPairs)
{
	for (int a = 0; a < 64; a++)
	{
		for (int b = 0; b < 64; b++)
		{
			int rowStep = b / 8 - a / 8;
			int colStep = b % 8 - a % 8;
			bool aligned = a != b && (rowStep == 0 || colStep == 0 || rowStep == colStep || rowStep == -colStep);

			BitBoard between = 0;
			BitBoard line = 0;
			if (aligned)
			{
				// one step from a towards b, each part is -1, 0 or 1
				rowStep = (rowStep > 0) - (rowStep < 0);
				colStep = (colStep > 0) - (colStep < 0);

				for (int i = -7; i <= 7; i++)
				{
					int row = a / 8 + i * rowStep;
					int col = a % 8 + i * colStep;
					if (row < 0 || row > 7 || col < 0 || col > 7)
					{
						continue;
					}

					int square = GetSquare(row, col);
					SetBit(line, square);
					if (i > 0 && square != b && (rowStep ? (row - b / 8) * rowStep < 0 : (col - b % 8) * colStep < 0))
					{
						SetBit(between, square);
					}
				}
			}

			ASSERT_EQ(Between[a][b], between) << "squares " << a << " and " << b;
			ASSERT_EQ(Line[a][b], line) << "squares " << a << " and " << b;
		}
	}
}

// the lookup tables must give the same answer as the slow walk,
// for every square and every possible set of blockers on its lines
TEST(Magic, RookMatchesSlowWalk)
{
	for (int square = 0; square < 64; square++)
	{
		BitBoard lines = StraightAttacks(square, 0);
		BitBoard subset = 0;
		do
		{
			ASSERT_EQ(RookAttacks(square, subset), StraightAttacks(square, subset))
				<< "square " << square << ", blockers " << subset;
			subset = (subset - lines) & lines;
		} while (subset != 0);
	}
}

TEST(Magic, BishopMatchesSlowWalk)
{
	for (int square = 0; square < 64; square++)
	{
		BitBoard lines = DiagonalAttacks(square, 0);
		BitBoard subset = 0;
		do
		{
			ASSERT_EQ(BishopAttacks(square, subset), DiagonalAttacks(square, subset))
				<< "square " << square << ", blockers " << subset;
			subset = (subset - lines) & lines;
		} while (subset != 0);
	}
}

TEST(Magic, QueenIsRookPlusBishop)
{
	BitBoard occupied = StartingBoard().pieces[0][0];	// white pawns as blockers
	int d4 = GetSquare(3, 3);

	EXPECT_EQ(QueenAttacks(d4, occupied), StraightAttacks(d4, occupied) | DiagonalAttacks(d4, occupied));
}

TEST(MoveList, AddAndLoop)
{
	MoveList list;
	EXPECT_EQ(list.begin(), list.end());	// empty at the start

	list.Add({12, 28, MoveType::doublePush, PieceType::pawn});
	list.Add({6, 21, MoveType::normal, PieceType::pawn});

	ASSERT_EQ(list.count, 2);
	EXPECT_EQ(list.end() - list.begin(), 2);
	EXPECT_EQ(list.begin()[0].to, 28);
	EXPECT_EQ(list.begin()[1].from, 6);
}

TEST(Movegen, Occupancy)
{
	Board board = StartingBoard();

	EXPECT_EQ(Occupancy(board, Colour::white), 0x000000000000FFFFULL);	// ranks 1 and 2
	EXPECT_EQ(Occupancy(board, Colour::black), 0xFFFF000000000000ULL);	// ranks 7 and 8
	EXPECT_EQ(Occupancy(Board{}, Colour::white), 0u);
}

// puts one white piece on an otherwise empty board and asks if white attacks the target
bool AttackedByOnePiece(PieceType piece, int from, int target)
{
	Board board;
	PutPiece(board, Colour::white, piece, from);
	return IsSquareAttacked(board, target, Colour::white, Occupancy(board, Colour::white));
}

TEST(Movegen, EachPieceAttacks)
{
	using enum PieceType;
	int d4 = GetSquare(3, 3);

	EXPECT_TRUE(AttackedByOnePiece(pawn, d4, GetSquare(4, 4)));		// e5
	EXPECT_TRUE(AttackedByOnePiece(knight, d4, GetSquare(5, 4)));	// e6
	EXPECT_TRUE(AttackedByOnePiece(bishop, d4, GetSquare(6, 6)));	// g7
	EXPECT_TRUE(AttackedByOnePiece(rook, d4, GetSquare(7, 3)));		// d8
	EXPECT_TRUE(AttackedByOnePiece(queen, d4, GetSquare(6, 6)));	// g7
	EXPECT_TRUE(AttackedByOnePiece(queen, d4, GetSquare(7, 3)));	// d8
	EXPECT_TRUE(AttackedByOnePiece(king, d4, GetSquare(4, 3)));		// d5
}

TEST(Movegen, NotAttacked)
{
	using enum PieceType;
	int d4 = GetSquare(3, 3);

	EXPECT_FALSE(AttackedByOnePiece(pawn, d4, GetSquare(4, 3)));	// straight ahead
	EXPECT_FALSE(AttackedByOnePiece(pawn, d4, GetSquare(2, 4)));	// backwards
	EXPECT_FALSE(AttackedByOnePiece(rook, d4, GetSquare(6, 6)));	// diagonal
	EXPECT_FALSE(AttackedByOnePiece(bishop, d4, GetSquare(7, 3)));	// straight
	EXPECT_FALSE(AttackedByOnePiece(king, d4, GetSquare(5, 3)));	// two squares away
}

TEST(Movegen, BlackPawnAttacksDownwards)
{
	Board board;
	PutPiece(board, Colour::black, PieceType::pawn, GetSquare(3, 3));
	BitBoard occupied = Occupancy(board, Colour::black);

	EXPECT_TRUE(IsSquareAttacked(board, GetSquare(2, 4), Colour::black, occupied));		// e3
	EXPECT_FALSE(IsSquareAttacked(board, GetSquare(4, 4), Colour::black, occupied));	// e5
	EXPECT_FALSE(IsSquareAttacked(board, GetSquare(2, 4), Colour::white, occupied));	// wrong colour
}

TEST(Movegen, BlockedRook)
{
	Board board;
	PutPiece(board, Colour::white, PieceType::rook, GetSquare(0, 0));
	PutPiece(board, Colour::black, PieceType::pawn, GetSquare(3, 0));
	BitBoard occupied = Occupancy(board, Colour::white) | Occupancy(board, Colour::black);

	EXPECT_TRUE(IsSquareAttacked(board, GetSquare(3, 0), Colour::white, occupied));		// the blocker
	EXPECT_FALSE(IsSquareAttacked(board, GetSquare(4, 0), Colour::white, occupied));	// behind it
}

// perft counts every position after "depth" moves. the expected numbers are the published ones,
// so a wrong number means a bug in GenerateLegalMoves or MakeMove
void ExpectPerft(const char* fen, std::initializer_list<std::uint64_t> expected)
{
	Board board = BoardFromFen(fen);

	int depth = 1;
	for (std::uint64_t nodes : expected)
	{
		auto start = std::chrono::steady_clock::now();
		std::uint64_t found = Perft(board, depth);
		std::chrono::duration<double> seconds = std::chrono::steady_clock::now() - start;

		EXPECT_EQ(found, nodes) << "depth " << depth << " of " << fen;

		std::cout << "  depth " << depth << ": " << std::setw(10) << found << " nodes, "
			<< std::fixed << std::setprecision(3) << seconds.count() << " s";
		// the small depths finish too fast for the speed to mean anything
		if (found >= 1000000)
		{
			std::cout << ", " << std::setprecision(1) << found / seconds.count() / 1e6 << " million nodes/s";
		}
		std::cout << '\n';

		depth++;
	}
}

TEST(Perft, DepthZero)
{
	EXPECT_EQ(Perft(StartingBoard(), 0), 1u);
}

TEST(Perft, StartingPosition)
{
	ExpectPerft("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", {20, 400, 8902, 197281, 4865609, 119060324, 3195901860});
}

TEST(Perft, Kiwipete)
{
	ExpectPerft("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", {48, 2039, 97862, 4085603, 193690690, 8031647685});
}

TEST(Perft, EnPassantEndgame)
{
	ExpectPerft("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", {14, 191, 2812, 43238});
}

TEST(Perft, PromotionsAndCastling)
{
	ExpectPerft("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", {6, 264, 9467});
}

TEST(Perft, PromotionWithCheck)
{
	ExpectPerft("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", {44, 1486, 62379});
}

int main(int argc, char** argv)
{
	testing::InitGoogleTest(&argc, argv);
	InitSlidingAttacks();	// fills the rook and bishop tables once

	// without --all only the two big perft tests run, --all runs every test
	bool runAll = false;
	for (int i = 1; i < argc; i++)
	{
		if (std::string_view(argv[i]) == "--all")
		{
			runAll = true;
		}
	}

	// "*" means no --gtest_filter was given, which would otherwise be overwritten here
	if (!runAll && GTEST_FLAG_GET(filter) == "*")
	{
		GTEST_FLAG_SET(filter, "Perft.StartingPosition:Perft.Kiwipete");
	}

	return RUN_ALL_TESTS();
}
