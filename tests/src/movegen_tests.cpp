// 100 move generation tests. each one gives a position and every legal move in it.
// the expected moves come from a separate reference generator, which matched the published perft counts.
//
// move names: from and to square, then
//   :double  pawn double push      :ep      en passant
//   :castle  castling (king move)  =n =b =r =q  promotion
#include "board.hpp"
#include "move.hpp"
#include "movegen.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace
{

struct MoveGenCase
{
	const char* name;
	const char* fen;
	const char* moves;
};

const MoveGenCase cases[] = {
	{"StartWhite",
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
		"a2a3 a2a4:double b1a3 b1c3 b2b3 b2b4:double c2c3 c2c4:double d2d3 d2d4:double e2e3 e2e4:double f2f3 f2f4:double g1f3 g1h3 g2g3 g2g4:double h2h3 h2h4:double"},
	{"StartBlack",
		"rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1",
		"a7a5:double a7a6 b7b5:double b7b6 b8a6 b8c6 c7c5:double c7c6 d7d5:double d7d6 e7e5:double e7e6 f7f5:double f7f6 g7g5:double g7g6 g8f6 g8h6 h7h5:double h7h6"},
	{"LoneKingsMiddle",
		"8/8/4k3/8/8/3K4/8/8 w - - 0 1",
		"d3c2 d3c3 d3c4 d3d2 d3d4 d3e2 d3e3 d3e4"},
	{"LoneKingCorner",
		"7k/8/8/8/8/8/8/K7 w - - 0 1",
		"a1a2 a1b1 a1b2"},
	{"KingsOpposing",
		"8/8/3k4/8/3K4/8/8/8 w - - 0 1",
		"d4c3 d4c4 d4d3 d4e3 d4e4"},
	{"KnightMiddle",
		"7k/8/8/8/3N4/8/8/K7 w - - 0 1",
		"a1a2 a1b1 a1b2 d4b3 d4b5 d4c2 d4c6 d4e2 d4e6 d4f3 d4f5"},
	{"KnightCorner",
		"7k/8/8/8/8/8/8/N3K3 w - - 0 1",
		"a1b3 a1c2 e1d1 e1d2 e1e2 e1f1 e1f2"},
	{"BlackKnights",
		"1n2k1n1/8/8/8/8/8/8/4K3 b - - 0 1",
		"b8a6 b8c6 b8d7 e8d7 e8d8 e8e7 e8f7 e8f8 g8e7 g8f6 g8h6"},
	{"BishopOpen",
		"6k1/8/8/8/3B4/8/8/1K6 w - - 0 1",
		"b1a1 b1a2 b1b2 b1c1 b1c2 d4a1 d4a7 d4b2 d4b6 d4c3 d4c5 d4e3 d4e5 d4f2 d4f6 d4g1 d4g7 d4h8"},
	{"BishopBlocked",
		"7k/8/1p3p2/8/3B4/8/1P3P2/K7 w - - 0 1",
		"a1a2 a1b1 b2b3 b2b4:double d4b6 d4c3 d4c5 d4e3 d4e5 d4f6 f2f3 f2f4:double"},
	{"RookOpen",
		"7k/8/8/8/3R4/8/8/K7 w - - 0 1",
		"a1a2 a1b1 a1b2 d4a4 d4b4 d4c4 d4d1 d4d2 d4d3 d4d5 d4d6 d4d7 d4d8 d4e4 d4f4 d4g4 d4h4"},
	{"RookBlocked",
		"7k/3p4/8/8/1P1R2p1/8/3P4/K7 w - - 0 1",
		"a1a2 a1b1 a1b2 b4b5 d2d3 d4c4 d4d3 d4d5 d4d6 d4d7 d4e4 d4f4 d4g4"},
	{"QueenOpen",
		"6k1/8/8/8/3Q4/8/8/1K6 w - - 0 1",
		"b1a1 b1a2 b1b2 b1c1 b1c2 d4a1 d4a4 d4a7 d4b2 d4b4 d4b6 d4c3 d4c4 d4c5 d4d1 d4d2 d4d3 d4d5 d4d6 d4d7 d4d8 d4e3 d4e4 d4e5 d4f2 d4f4 d4f6 d4g1 d4g4 d4g7 d4h4 d4h8"},
	{"BlackQueen",
		"4k3/8/8/3q4/8/8/8/4K3 b - - 0 1",
		"d5a2 d5a5 d5a8 d5b3 d5b5 d5b7 d5c4 d5c5 d5c6 d5d1 d5d2 d5d3 d5d4 d5d6 d5d7 d5d8 d5e4 d5e5 d5e6 d5f3 d5f5 d5f7 d5g2 d5g5 d5g8 d5h1 d5h5 e8d7 e8d8 e8e7 e8f7 e8f8"},
	{"TwoQueens",
		"4k3/8/8/8/8/8/8/QQ2K3 w - - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b2 a1c3 a1d4 a1e5 a1f6 a1g7 a1h8 b1a2 b1b2 b1b3 b1b4 b1b5 b1b6 b1b7 b1b8 b1c1 b1c2 b1d1 b1d3 b1e4 b1f5 b1g6 b1h7 e1d1 e1d2 e1e2 e1f1 e1f2"},
	{"PawnSinglePushOnly",
		"4k3/8/8/8/8/3P4/8/4K3 w - - 0 1",
		"d3d4 e1d1 e1d2 e1e2 e1f1 e1f2"},
	{"PawnDoubleBlockedFar",
		"4k3/8/8/8/3p4/8/3P4/4K3 w - - 0 1",
		"d2d3 e1d1 e1e2 e1f1 e1f2"},
	{"PawnFullyBlocked",
		"4k3/8/8/8/8/3p4/3P4/4K3 w - - 0 1",
		"e1d1 e1f1 e1f2"},
	{"PawnCaptures",
		"4k3/8/8/8/8/2n1b3/3P4/4K3 w - - 0 1",
		"d2c3 d2d3 d2d4:double d2e3 e1f1"},
	{"BlackPawnCaptures",
		"4k3/3p4/2N1B3/8/8/8/8/4K3 b - - 0 1",
		"d7c6 d7d5:double d7d6 d7e6 e8f8"},
	{"PawnNoWrapWhite",
		"4k3/8/8/7p/P7/8/8/4K3 w - - 0 1",
		"a4a5 e1d1 e1d2 e1e2 e1f1 e1f2"},
	{"PawnNoWrapCapture",
		"4k3/8/8/1p5p/P6P/p5p1/8/4K3 w - - 0 1",
		"a4a5 a4b5 e1d1 e1d2 e1e2 e1f1"},
	{"PromotionPush",
		"8/P6k/8/8/8/8/8/K7 w - - 0 1",
		"a1a2 a1b1 a1b2 a7a8=b a7a8=n a7a8=q a7a8=r"},
	{"PromotionCapture",
		"1n1n3k/2P5/8/8/8/8/8/K7 w - - 0 1",
		"a1a2 a1b1 a1b2 c7b8=b c7b8=n c7b8=q c7b8=r c7c8=b c7c8=n c7c8=q c7c8=r c7d8=b c7d8=n c7d8=q c7d8=r"},
	{"PromotionBlocked",
		"n6k/P7/8/8/8/8/8/4K3 w - - 0 1",
		"e1d1 e1d2 e1e2 e1f1 e1f2"},
	{"BlackPromotion",
		"4k3/8/8/8/8/8/1p6/R1R1K3 b - - 0 1",
		"b2a1=b b2a1=n b2a1=q b2a1=r b2b1=b b2b1=n b2b1=q b2b1=r b2c1=b b2c1=n b2c1=q b2c1=r e8d7 e8d8 e8e7 e8f7 e8f8"},
	{"PromotionNextToRook",
		"r5k1/1P6/8/8/8/8/8/K7 w - - 0 1",
		"a1b1 a1b2 b7a8=b b7a8=n b7a8=q b7a8=r"},
	{"PromotionCapturesPinner",
		"1b5k/2P5/8/8/8/6K1/8/8 w - - 0 1",
		"c7b8=b c7b8=n c7b8=q c7b8=r g3f2 g3f3 g3f4 g3g2 g3g4 g3h2 g3h3 g3h4"},
	{"EnPassantWhite",
		"4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1",
		"e1d1 e1d2 e1e2 e1f1 e1f2 e5d6:ep e5e6"},
	{"EnPassantBlack",
		"4k3/8/8/8/3Pp3/8/8/4K3 b - d3 0 1",
		"e4d3:ep e4e3 e8d7 e8d8 e8e7 e8f7 e8f8"},
	{"EnPassantTwoAttackers",
		"4k3/8/8/2PpP3/8/8/8/4K3 w - d6 0 1",
		"c5c6 c5d6:ep e1d1 e1d2 e1e2 e1f1 e1f2 e5d6:ep e5e6"},
	{"EnPassantEdgeFile",
		"4k3/8/8/pP6/8/8/8/4K3 w - a6 0 1",
		"b5a6:ep b5b6 e1d1 e1d2 e1e2 e1f1 e1f2"},
	{"EnPassantNotAvailable",
		"4k3/8/8/3pP3/8/8/8/4K3 w - - 0 1",
		"e1d1 e1d2 e1e2 e1f1 e1f2 e5e6"},
	{"EnPassantPinnedOnRank",
		"8/8/8/K2pP2r/8/8/8/4k3 w - d6 0 1",
		"a5a4 a5a6 a5b4 a5b5 a5b6 e5e6"},
	{"EnPassantPinnedOnRankBlack",
		"4K3/8/8/8/k2Pp2R/8/8/8 b - d3 0 1",
		"a4a3 a4a5 a4b3 a4b4 a4b5 e4e3"},
	{"EnPassantPinnedDiagonal",
		"4k3/6b1/8/3pP3/8/8/1K6/8 w - d6 0 1",
		"b2a1 b2a2 b2a3 b2b1 b2b3 b2c1 b2c2 b2c3"},
	{"EnPassantOpensDiagonal",
		"7k/1b6/8/3pP3/8/8/6K1/8 w - d6 0 1",
		"e5e6 g2f1 g2f2 g2f3 g2g1 g2g3 g2h1 g2h2 g2h3"},
	{"EnPassantCapturesChecker",
		"4k3/8/8/3pP3/4K3/8/8/8 w - d6 0 1",
		"e4d3 e4d4 e4d5 e4e3 e4f3 e4f4 e4f5 e5d6:ep"},
	{"EnPassantBlocksCheck",
		"5K2/8/8/3pP3/8/b7/8/4k3 w - d6 0 1",
		"e5d6:ep f8e8 f8f7 f8g7 f8g8"},
	{"EnPassantDoesNotStopCheck",
		"4k3/8/8/2bpP3/8/8/8/6K1 w - d6 0 1",
		"g1f1 g1g2 g1h1 g1h2"},
	{"EnPassantKeepsFileClosed",
		"3rk3/8/8/3pP3/8/8/8/3K4 w - d6 0 1",
		"d1c1 d1c2 d1d2 d1e1 d1e2 e5d6:ep e5e6"},
	{"CastleBothWhite",
		"4k3/8/8/8/8/8/8/R3K2R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1:castle e1d1 e1d2 e1e2 e1f1 e1f2 e1g1:castle h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleBothBlack",
		"r3k2r/8/8/8/8/8/8/4K3 b kq - 0 1",
		"a8a1 a8a2 a8a3 a8a4 a8a5 a8a6 a8a7 a8b8 a8c8 a8d8 e8c8:castle e8d7 e8d8 e8e7 e8f7 e8f8 e8g8:castle h8f8 h8g8 h8h1 h8h2 h8h3 h8h4 h8h5 h8h6 h8h7"},
	{"CastleNoRights",
		"r3k2r/8/8/8/8/8/8/R3K2R w - - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1d1 e1d2 e1e2 e1f1 e1f2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleOnlyKingSide",
		"r3k2r/8/8/8/8/8/8/R3K2R w Kq - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1d1 e1d2 e1e2 e1f1 e1f2 e1g1:castle h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleOnlyQueenSide",
		"r3k2r/8/8/8/8/8/8/R3K2R b Kq - 0 1",
		"a8a1 a8a2 a8a3 a8a4 a8a5 a8a6 a8a7 a8b8 a8c8 a8d8 e8c8:castle e8d7 e8d8 e8e7 e8f7 e8f8 h8f8 h8g8 h8h1 h8h2 h8h3 h8h4 h8h5 h8h6 h8h7"},
	{"CastleBlockedKingSide",
		"4k3/8/8/8/8/8/8/R3KB1R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1:castle e1d1 e1d2 e1e2 e1f2 f1a6 f1b5 f1c4 f1d3 f1e2 f1g2 f1h3 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleBlockedB1",
		"4k3/8/8/8/8/8/8/RN2K2R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 b1a3 b1c3 b1d2 e1d1 e1d2 e1e2 e1f1 e1f2 e1g1:castle h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleB1AttackedAllowed",
		"1r2k3/8/8/8/8/8/8/R3K3 w Q - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1:castle e1d1 e1d2 e1e2 e1f1 e1f2"},
	{"CastleThroughCheckF",
		"4kr2/8/8/8/8/8/8/R3K2R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1:castle e1d1 e1d2 e1e2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleIntoCheckG",
		"4k1r1/8/8/8/8/8/8/R3K2R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1:castle e1d1 e1d2 e1e2 e1f1 e1f2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleThroughCheckD",
		"3rk3/8/8/8/8/8/8/R3K2R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1e2 e1f1 e1f2 e1g1:castle h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleIntoCheckC",
		"2r1k3/8/8/8/8/8/8/R3K2R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1d1 e1d2 e1e2 e1f1 e1f2 e1g1:castle h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleWhileInCheck",
		"4r1k1/8/8/8/8/8/8/R3K2R w KQ - 0 1",
		"e1d1 e1d2 e1f1 e1f2"},
	{"CastleRookAttackedAllowed",
		"4k2r/8/8/8/8/8/8/R3K2R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1:castle e1d1 e1d2 e1e2 e1f1 e1f2 e1g1:castle h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleStoppedByPawn",
		"4k3/8/8/8/8/8/6p1/R3K2R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1:castle e1d1 e1d2 e1e2 e1f2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleStoppedByKnight",
		"4k3/8/8/8/8/4n3/8/R3K2R w KQ - 0 1",
		"a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1d2 e1e2 e1f2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8"},
	{"CastleBlackThroughCheck",
		"r3k2r/8/8/8/8/8/8/3RKR2 b kq - 0 1",
		"a8a1 a8a2 a8a3 a8a4 a8a5 a8a6 a8a7 a8b8 a8c8 a8d8 e8e7 h8f8 h8g8 h8h1 h8h2 h8h3 h8h4 h8h5 h8h6 h8h7"},
	{"CheckByRook",
		"4r2k/8/8/8/8/8/3P1P2/3QKB2 w - - 0 1",
		"d1e2 f1e2"},
	{"CheckByBishop",
		"6k1/8/8/8/1b6/8/8/RN2K1NR w - - 0 1",
		"b1c3 b1d2 e1d1 e1e2 e1f1 e1f2"},
	{"CheckByKnight",
		"6k1/8/8/8/8/3n4/1R6/4K2Q w - - 0 1",
		"e1d1 e1d2 e1e2 e1f1"},
	{"CheckByPawn",
		"6k1/8/8/8/8/8/3p4/R3K2R w KQ - 0 1",
		"e1d1 e1d2 e1e2 e1f1 e1f2"},
	{"CheckByQueenAdjacent",
		"7k/8/8/8/8/8/4q3/4K3 w - - 0 1",
		"e1e2"},
	{"CheckDefendedQueen",
		"4r2k/8/8/8/8/8/4q3/4K3 w - - 0 1",
		""},
	{"CheckBlockOrCapture",
		"r6k/8/8/8/8/8/2R4B/K7 w - - 0 1",
		"a1b1 a1b2 c2a2"},
	{"CheckKingRetreatAlongRay",
		"7k/8/8/8/r3K3/8/8/8 w - - 0 1",
		"e4d3 e4d5 e4e3 e4e5 e4f3 e4f5"},
	{"CheckPawnBlocks",
		"7k/8/8/8/8/8/1PPP4/r2K4 w - - 0 1",
		"d1e2"},
	{"CheckAlongRankKingOnly",
		"7k/8/8/K6r/8/8/8/8 w - - 0 1",
		"a5a4 a5a6 a5b4 a5b6"},
	{"CheckDoublePushBlock",
		"7k/8/8/8/K6r/8/2P5/8 w - - 0 1",
		"a4a3 a4a5 a4b3 a4b5 c2c4:double"},
	{"CheckBlockByPromotion",
		"8/2P4k/8/8/8/8/8/1r5K w - - 0 1",
		"h1g2 h1h2"},
	{"CheckPinnedCannotBlock",
		"4r2k/8/8/b7/8/2N5/8/3QK3 w - - 0 1",
		"d1e2 e1d2 e1f1 e1f2"},
	{"DoubleCheckRookKnight",
		"4r1k1/8/8/8/8/3n4/8/Q3K3 w - - 0 1",
		"e1d1 e1d2 e1f1"},
	{"DoubleCheckBishopRook",
		"4r1k1/8/8/8/1b6/8/8/R3K2R w KQ - 0 1",
		"e1d1 e1f1 e1f2"},
	{"BlackInCheck",
		"3qk3/8/8/1B6/8/8/8/4K3 b - - 0 1",
		"d8d7 e8e7 e8f7 e8f8"},
	{"PinnedKnight",
		"4r2k/8/8/8/8/8/4N3/4K3 w - - 0 1",
		"e1d1 e1d2 e1f1 e1f2"},
	{"PinnedRookOnFile",
		"4r2k/8/8/8/8/8/4R3/4K3 w - - 0 1",
		"e1d1 e1d2 e1f1 e1f2 e2e3 e2e4 e2e5 e2e6 e2e7 e2e8"},
	{"PinnedBishopOnFile",
		"4r2k/8/8/8/8/8/4B3/4K3 w - - 0 1",
		"e1d1 e1d2 e1f1 e1f2"},
	{"PinnedBishopOnDiagonal",
		"7k/8/8/8/1b6/8/3B4/4K3 w - - 0 1",
		"d2b4 d2c3 e1d1 e1e2 e1f1 e1f2"},
	{"PinnedRookOnDiagonal",
		"7k/8/8/8/1b6/8/3R4/4K3 w - - 0 1",
		"e1d1 e1e2 e1f1 e1f2"},
	{"PinnedQueenDiagonal",
		"7k/8/8/7b/8/8/4Q3/3K4 w - - 0 1",
		"d1c1 d1c2 d1d2 d1e1 e2f3 e2g4 e2h5"},
	{"PinnedPawnFile",
		"4r2k/8/8/8/8/8/4P3/4K3 w - - 0 1",
		"e1d1 e1d2 e1f1 e1f2 e2e3 e2e4:double"},
	{"PinnedPawnRank",
		"7k/8/8/8/8/8/r2PK3/8 w - - 0 1",
		"e2d1 e2d3 e2e1 e2e3 e2f1 e2f2 e2f3"},
	{"PinnedPawnCapturesPinner",
		"7k/8/8/8/8/2b5/3P4/4K3 w - - 0 1",
		"d2c3 e1d1 e1e2 e1f1 e1f2"},
	{"TwoBlockersNotPinned",
		"4r2k/8/8/8/8/4N3/4B3/4K3 w - - 0 1",
		"e1d1 e1d2 e1f1 e1f2 e2a6 e2b5 e2c4 e2d1 e2d3 e2f1 e2f3 e2g4 e2h5 e3c2 e3c4 e3d1 e3d5 e3f1 e3f5 e3g2 e3g4"},
	{"EnemyBlockerNotPin",
		"4r2k/8/8/8/4p3/8/4R3/4K3 w - - 0 1",
		"e1d1 e1d2 e1f1 e1f2 e2a2 e2b2 e2c2 e2d2 e2e3 e2e4 e2f2 e2g2 e2h2"},
	{"Checkmate",
		"rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 0 1",
		""},
	{"BackRankMate",
		"3R2k1/5ppp/8/8/8/8/8/6K1 b - - 0 1",
		""},
	{"Stalemate",
		"7k/5Q2/6K1/8/8/8/8/8 b - - 0 1",
		""},
	{"Kiwipete",
		"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
		"a1b1 a1c1 a1d1 a2a3 a2a4:double b2b3 c3a4 c3b1 c3b5 c3d1 d2c1 d2e3 d2f4 d2g5 d2h6 d5d6 d5e6 e1c1:castle e1d1 e1f1 e1g1:castle e2a6 e2b5 e2c4 e2d1 e2d3 e2f1 e5c4 e5c6 e5d3 e5d7 e5f7 e5g4 e5g6 f3d3 f3e3 f3f4 f3f5 f3f6 f3g3 f3g4 f3h3 f3h5 g2g3 g2g4:double g2h3 h1f1 h1g1"},
	{"PerftEndgame",
		"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
		"a5a4 a5a6 b4a4 b4b1 b4b2 b4b3 b4c4 b4d4 b4e4 b4f4 e2e3 e2e4:double g2g3 g2g4:double"},
	{"PerftPosition4",
		"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
		"b4c5 c4c5 d2d4:double f1f2 f3d4 g1h1"},
	{"PerftPosition5",
		"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 0 1",
		"a2a3 a2a4:double b1a3 b1c3 b1d2 b2b3 b2b4:double c1d2 c1e3 c1f4 c1g5 c1h6 c2c3 c4a6 c4b3 c4b5 c4d3 c4d5 c4e6 c4f7 d1d2 d1d3 d1d4 d1d5 d1d6 d7c8=b d7c8=n d7c8=q d7c8=r e1d2 e1f1 e1f2 e1g1:castle e2c3 e2d4 e2f4 e2g1 e2g3 g2g3 g2g4:double h1f1 h1g1 h2h3 h2h4:double"},
	{"RandomGame1",
		"rnbqkbnr/1ppppp2/8/p5pp/1P6/5PK1/P1PPP1PP/RNBQ1BNR w kq h6 0 1",
		"a2a3 a2a4:double b1a3 b1c3 b4a5 b4b5 c1a3 c1b2 c2c3 c2c4:double d1e1 d2d3 d2d4:double e2e3 e2e4:double f3f4 g1h3 g3f2 g3h3 h2h3 h2h4:double"},
	{"RandomGame2",
		"1rn5/p1p1qpk1/3pp1pr/4b3/1P2PBP1/3PnQ1p/NP2BP1P/R2KR3 w - - 0 1",
		"d1c1 d1d2 f2e3 f3e3 f4e3"},
	{"RandomGame3",
		"R7/2p4r/K7/1P6/3p1k2/8/4P1P1/8 w - - 0 1",
		"a6a5 a6a7 a6b7 a8a7 a8b8 a8c8 a8d8 a8e8 a8f8 a8g8 a8h8 b5b6 e2e3 e2e4:double g2g3 g2g4:double"},
	{"RandomGame4",
		"2kr3r/Pp1p1ppp/1bp2nbN/1P1P4/BBn1P3/4qN2/Pb4PP/4RK2 w - - 0 1",
		"a2a3 a4b3 a4c2 a4d1 a7a8=b a7a8=n a7a8=q a7a8=r b4a3 b4a5 b4c3 b4c5 b4d2 b4d6 b4e7 b4f8 b5c6 d5c6 d5d6 e1a1 e1b1 e1c1 e1d1 e1e2 e1e3 e4e5 f3d2 f3d4 f3e5 f3g1 f3g5 f3h4 g2g3 g2g4:double h2h3 h2h4:double h6f5 h6f7 h6g4 h6g8"},
	{"RandomGame5",
		"r1b3kr/p3qppp/2pQ3B/1pn5/8/1B5n/PPP1N1PP/RN2K1b1 w Q - 0 1",
		"a2a3 a2a4:double b1a3 b1c3 b1d2 b3a4 b3c4 b3d5 b3e6 b3f7 c2c3 c2c4:double d6b8 d6c5 d6c6 d6c7 d6d1 d6d2 d6d3 d6d4 d6d5 d6d7 d6d8 d6e5 d6e6 d6e7 d6f4 d6f6 d6g3 d6g6 e1d1 e1d2 e1f1 g2g3 g2g4:double g2h3 h6c1 h6d2 h6e3 h6f4 h6g5 h6g7"},
	{"RandomGame6",
		"r1b1kb1r/n1p3pp/4p2n/pp1P1p2/2Q3Pq/NP6/P1PP1P2/R1B1KBN1 b Qkq - 0 1",
		"a5a4 a7c6 a8b8 b5b4 b5c4 c7c5:double c7c6 c8a6 c8b7 c8d7 e6d5 e6e5 e8d7 e8d8 e8e7 e8f7 f5f4 f5g4 f8a3 f8b4 f8c5 f8d6 f8e7 g7g5:double g7g6 h4d8 h4e7 h4f2 h4f6 h4g3 h4g4 h4g5 h4h1 h4h2 h4h3 h4h5 h6f7 h6g4 h6g8 h8g8"},
	{"RandomGame7",
		"3rk2r/p1ppqp1n/1n4pB/3pb3/1pQ1P1P1/2N4p/PPP1BP1P/R3KR2 b Qk - 0 1",
		"a7a5:double a7a6 b4b3 b4c3 b6a4 b6a8 b6c4 b6c8 c7c5:double c7c6 d5c4 d5d4 d5e4 d7d6 d8a8 d8b8 d8c8 e5c3 e5d4 e5d6 e5f4 e5f6 e5g3 e5g7 e5h2 e7c5 e7d6 e7e6 e7f6 e7f8 e7g5 e7h4 f7f5:double f7f6 g6g5 h7f6 h7f8 h7g5 h8f8 h8g8"},
	{"RandomGame8",
		"8/8/1p3r2/3p2P1/1K6/7k/8/3R4 w - - 0 1",
		"b4a3 b4a4 b4b3 b4b5 b4c3 d1a1 d1b1 d1c1 d1d2 d1d3 d1d4 d1d5 d1e1 d1f1 d1g1 d1h1 g5f6 g5g6"},
};

std::string SquareName(int square)
{
	return {static_cast<char>('a' + square % 8), static_cast<char>('1' + square / 8)};
}

std::string MoveName(const Move& move)
{
	std::string name = SquareName(move.from) + SquareName(move.to);

	switch (move.type)
	{
		case MoveType::normal:		break;
		case MoveType::doublePush:	name += ":double"; break;
		case MoveType::enPassant:	name += ":ep"; break;
		case MoveType::castling:	name += ":castle"; break;
		case MoveType::promotion:
			name += '=';
			name += PieceEnumToChar(move.promotionPiece, Colour::black);	// black gives lowercase
			break;
	}

	return name;
}

class MoveGen : public testing::TestWithParam<MoveGenCase> {};

TEST_P(MoveGen, LegalMoves)
{
	SCOPED_TRACE(GetParam().fen);

	MoveList list;
	GenerateLegalMoves(BoardFromFen(GetParam().fen), list);

	std::vector<std::string> actual;
	for (const Move& move : list)
	{
		actual.push_back(MoveName(move));
	}

	std::vector<std::string> expected;
	std::istringstream input(GetParam().moves);
	for (std::string name; input >> name;)
	{
		expected.push_back(name);
	}

	std::sort(actual.begin(), actual.end());
	std::sort(expected.begin(), expected.end());

	// only show what is different, so a failure is easy to read
	std::vector<std::string> missing;
	std::vector<std::string> extra;
	std::set_difference(expected.begin(), expected.end(), actual.begin(), actual.end(), std::back_inserter(missing));
	std::set_difference(actual.begin(), actual.end(), expected.begin(), expected.end(), std::back_inserter(extra));

	EXPECT_TRUE(missing.empty()) << "moves not generated: " << testing::PrintToString(missing);
	EXPECT_TRUE(extra.empty()) << "moves that should not be there: " << testing::PrintToString(extra);
}

INSTANTIATE_TEST_SUITE_P(Positions, MoveGen, testing::ValuesIn(cases),
	[](const testing::TestParamInfo<MoveGenCase>& info) { return std::string(info.param.name); });

}
