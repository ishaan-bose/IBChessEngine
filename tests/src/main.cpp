#include "attacks.hpp"
#include "bitboard.hpp"
#include "board.hpp"
#include <gtest/gtest.h>
#include <bit>
#include <initializer_list>
#include <iostream>
#include <string>

// all 64 squares as one string, a1 first and h8 last, so a failed test is easy to read
std::string BoardToString(const Board& board)
{
	std::string squares(64, '.');

	using enum PieceType;
	for (auto colour : {Colour::white, Colour::black})
	{
		for (auto piece : {pawn, knight, bishop, rook, queen, king})
		{
			BitBoard bits = board.pieces[static_cast<std::size_t>(colour)][static_cast<std::size_t>(piece)];
			while (bits)
			{
				squares[PopLowestSquare(bits)] = PieceEnumToChar(piece, colour);
			}
		}
	}

	return squares;
}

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

TEST(Fen, PiecePlacement)
{
	Board board = BoardFromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

	EXPECT_EQ(BoardToString(board), BoardToString(StartingBoard()));
}

TEST(Fen, GameState)
{
	Board board = BoardFromFen("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b Kq e3 4 12");

	EXPECT_EQ(board.WhoToMove, Colour::black);
	EXPECT_EQ(board.castlingRights, 1 | 8);
	EXPECT_EQ(board.enPassantSquare, GetSquare(2, 4));
	EXPECT_EQ(board.halfMoveClock, 4);
	EXPECT_EQ(board.fullMoveNumber, 12);
}

TEST(Print, StartingPosition)
{
	// nothing is checked here, look at the output yourself
	std::cout << '\n';
	PrintBoard(StartingBoard());
	std::cout << '\n';
}

int main(int argc, char** argv)
{
	testing::InitGoogleTest(&argc, argv);
	InitSlidingAttacks();	// fills the rook and bishop tables once
	return RUN_ALL_TESTS();
}
