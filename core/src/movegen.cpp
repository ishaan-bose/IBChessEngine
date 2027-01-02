#include "attacks.hpp"
#include "bitboard.hpp"
#include "board.hpp"
#include "move.hpp"
#include "zobrist.hpp"
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>

#define as static_cast

constexpr BitBoard FILE_A = 0x0101010101010101ULL;
constexpr BitBoard FILE_H = 0x8080808080808080ULL;
constexpr BitBoard RANK_1 = 0x00000000000000FFULL;
constexpr BitBoard RANK_3 = 0x0000000000FF0000ULL;
constexpr BitBoard RANK_6 = 0x0000FF0000000000ULL;
constexpr BitBoard RANK_8 = 0xFF00000000000000ULL;

// which castling rights SURVIVE when this square is moved from or to
constexpr Arr<OneByteData, 64> CASTLING_MASK = {
//   a   b   c   d   e   f   g   h
    0b1101, 0b1111, 0b1111, 0b1111, 0b1100, 0b1111, 0b1111, 0b1110,   // rank 1
    0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111,   // rank 2
    0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111,   // rank 3
    0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111,   // rank 4
    0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111,   // rank 5
    0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111,   // rank 6
    0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111, 0b1111,   // rank 7
    0b0111, 0b1111, 0b1111, 0b1111, 0b0011, 0b1111, 0b1111, 0b1011,   // rank 8
};


BitBoard Occupancy(const Board& board, Colour colour)
{
	BitBoard result = 0;
	for (auto bitboard : board.pieces[as<int>(colour)])
	{
		result |= bitboard;
	}
	return result;
}

bool IsSquareAttacked(const Board& board, int square, Colour by, BitBoard occupied)
{
    const auto& ArrayOfOtherColourPieces = board.pieces[as<int>(by)];
	auto otherColour = 1 - as<int>(by);
	
	if (PawnAttacks[otherColour][square] & ArrayOfOtherColourPieces[as<int>(PieceType::pawn)])
	{
		return true;
	}
	
	if (KnightAttacks[square] & ArrayOfOtherColourPieces[as<int>(PieceType::knight)])
	{
		return true;
	}
	
	if (KingAttacks[square] & ArrayOfOtherColourPieces[as<int>(PieceType::king)])
	{
		return true;
	}
	
	
	//either rook or queen
	if (RookAttacks(square, occupied) & (ArrayOfOtherColourPieces[as<int>(PieceType::rook)]
	| ArrayOfOtherColourPieces[as<int>(PieceType::queen)]))
	{
		return true;
	}
	
	//either bishop or queen
	if (BishopAttacks(square, occupied) & (ArrayOfOtherColourPieces[as<int>(PieceType::bishop)]
	| ArrayOfOtherColourPieces[as<int>(PieceType::queen)]))
	{
		return true;
	}

	return false;
}

//compiler please inline ts 🙏
static inline void AddMoves(MoveList& list, int from, BitBoard targets)
{
    // while targets != 0: pop a square, add a normal move from "from" to it
	
	while (targets != 0)
	{
		auto to = PopLowestSquare(targets);
		list.Add({as<OneByteData>(from), as<OneByteData>(to), MoveType::normal, PieceType::knight});
		// again, since its not a promotion type, it shouldn't matter much, so simply I am going to promote it to a Knight
		// which will never ever happen, because I like knights :)
	}
}

static bool PinAllows(int from, int to, BitBoard pinned, int kingSquare)
{
    if(!TestBit(pinned, from))
		return true;
	
	return TestBit(Line[kingSquare][from], to);
}

//this too compiler-san
static inline void AddPawnMoves(MoveList& list, BitBoard targets, int offset, MoveType type,
                         BitBoard pinnedMask, int kingSquare)
{
	auto promotions = targets & (RANK_1 | RANK_8);
	targets = targets & ~promotions;
	
	while (targets != 0)
	{
		auto to = PopLowestSquare(targets);
		auto from = to - offset;
		if (PinAllows(from, to, pinnedMask, kingSquare))
		{
			list.Add({as<OneByteData>(from), as<OneByteData>(to), type, PieceType::knight});
			// again, it DOESN'T MATTER WHAT TYPE OF PROMOTION IT IS.
		}
	}
	
	while (promotions != 0)
	{
		auto to = PopLowestSquare(promotions);
		auto from = to - offset;
		if (PinAllows(from, to, pinnedMask, kingSquare))
		{
			//FINALLY IT MATTERS PROMOTION TYPE
			list.Add({as<OneByteData>(from), as<OneByteData>(to), MoveType::promotion, PieceType::knight});
			list.Add({as<OneByteData>(from), as<OneByteData>(to), MoveType::promotion, PieceType::bishop});
			list.Add({as<OneByteData>(from), as<OneByteData>(to), MoveType::promotion, PieceType::rook});
			list.Add({as<OneByteData>(from), as<OneByteData>(to), MoveType::promotion, PieceType::queen});
		}
	}
}

void GenerateLegalMoves(const Board& board, MoveList& list)
{	 
	auto ourColour = board.WhoToMove;
	auto enemyColour = (ourColour == Colour::white) ? Colour::black : Colour::white;
	auto ourPieces = Occupancy(board, ourColour);
	auto enemyPieces = Occupancy(board, enemyColour);
	auto allOccupiedSquares = Occupancy(board, enemyColour) | ourPieces;
	
	const auto& ours = board.pieces[as<int>(ourColour)];
	const auto& theirs = board.pieces[as<int>(enemyColour)];
	
	auto ourPawns = ours[as<int>(PieceType::pawn)];
	auto ourKing = ours[as<int>(PieceType::king)];
	auto ourKnights = ours[as<int>(PieceType::knight)];
	auto ourDiagonalPieces = ours[as<int>(PieceType::bishop)] | ours[as<int>(PieceType::queen)];
	auto ourStraightPieces = ours[as<int>(PieceType::rook)] | ours[as<int>(PieceType::queen)];
	
	
	auto enemyPawns = theirs[as<int>(PieceType::pawn)];
	auto enemyKnights = theirs[as<int>(PieceType::knight)];
	auto enemyDiagonalPieces = theirs[as<int>(PieceType::bishop)] | theirs[as<int>(PieceType::queen)];
	auto enemyStraightPieces = theirs[as<int>(PieceType::rook)] | theirs[as<int>(PieceType::queen)];
	
	auto ourKingSquare = std::countr_zero(ourKing);
	
	auto whoIsGivingCheckToUs =
		(PawnAttacks[as<int>(ourColour)][ourKingSquare] & enemyPawns) |
		(KnightAttacks[ourKingSquare] & enemyKnights) |
		(BishopAttacks(ourKingSquare, allOccupiedSquares) & enemyDiagonalPieces) |
		(RookAttacks(ourKingSquare, allOccupiedSquares) & enemyStraightPieces);
	
	//technically more than 1 can give check to us, read more to find out how that is handled.
	
	//we need this because or else it is possible the king ends up going to a square that a naive
	//library may think is legal and valid, but is infact illegal, because this is NOT a naive library
	//this is a PRO GAMER CHESS LIBRARY
	auto bitBoardWithoutOurKing = allOccupiedSquares & ~(1ULL << ourKingSquare);
	auto targetSquares = KingAttacks[ourKingSquare] & ~ourPieces;
	
	while (targetSquares != 0)
	{
		auto to = PopLowestSquare(targetSquares);
		if (!IsSquareAttacked(board, to, enemyColour, bitBoardWithoutOurKing))	//check first if where we end up is itself somewhere safe or not
		{
			list.Add({as<OneByteData>(ourKingSquare), as<OneByteData>(to), MoveType::normal, PieceType::knight});	// since this is a king move, it doesn't really matter
			// what the promotion piece is, not like the king can promote as far as I am aware... unless 😳
			// the promotion that would never happen can be a knight, because I like horsies
		}
	}
	
	BitBoard checkMask;
	
	auto howManyPiecesGivingUsCheck = std::popcount(whoIsGivingCheckToUs);
	
	switch (howManyPiecesGivingUsCheck)
	{
		case 0:
		{
			checkMask = ~0ULL;
			break;
		}
		case 1:
		{
			checkMask = Between[ourKingSquare][std::countr_zero(whoIsGivingCheckToUs)] | whoIsGivingCheckToUs;
			break;
		}
		case 2:
		{
			return;	//if this was the case then only king moves matter, hence we return early.
		}
	}
	
	//	CASTLING:
	
	if (!howManyPiecesGivingUsCheck)
	{
		// black's squares are white's plus 56
		const int offset = (ourColour == Colour::white) ? 0 : 56;

		const int kingSideBit  = (ourColour == Colour::white) ? 1 : 4;
		const int QueenSideBit  = (ourColour == Colour::white) ? 2 : 8;

		if (board.castlingRights & kingSideBit)
		{
			const BitBoard mustBeEmpty =
				(1ULL << (5 + offset)) | (1ULL << (6 + offset));
			
			if ( !(mustBeEmpty & allOccupiedSquares)
			&& !IsSquareAttacked(board, 5 + offset /*this is the f square*/, enemyColour, allOccupiedSquares)
			&& !IsSquareAttacked(board, 6 + offset /*this is the g square*/, enemyColour, allOccupiedSquares))
			{
				list.Add({as<OneByteData>(4 + offset), as<OneByteData>(6 + offset), MoveType::castling, PieceType::knight});
			}
		}
		
		if (board.castlingRights & QueenSideBit)
		{
			const BitBoard mustBeEmpty =
				(1ULL << (1 + offset)) | (1ULL << (2 + offset)) | (1ULL << (3 + offset));
			
			if ( !(mustBeEmpty & allOccupiedSquares)
			&& !IsSquareAttacked(board, 2 + offset /*this is the c square*/, enemyColour, allOccupiedSquares)
			&& !IsSquareAttacked(board, 3 + offset /*this is the d square*/, enemyColour, allOccupiedSquares))
			{
				list.Add({as<OneByteData>(4 + offset), as<OneByteData>(2 + offset), MoveType::castling, PieceType::knight});
			}
		}
	}
		
	BitBoard pinnedMask = 0;
	auto PiecesPinningUs =
		(BishopAttacks(ourKingSquare, 0) & enemyDiagonalPieces) |
		(RookAttacks(ourKingSquare, 0) & enemyStraightPieces);
	
	while (PiecesPinningUs != 0)
	{
		int sniperSquare = PopLowestSquare(PiecesPinningUs);
		BitBoard blockers = Between[ourKingSquare][sniperSquare] & allOccupiedSquares;

		if (std::popcount(blockers) == 1)
			pinnedMask |= blockers & ourPieces;    // adds nothing if the blocker is of the enemy
	}
	
	//note that a pinned knight can never move, so hence we are doing it right away here.
	auto knightsTarget = ourKnights & ~pinnedMask;
	
	while (knightsTarget)
	{
		auto from = PopLowestSquare(knightsTarget);
		auto targets = KnightAttacks[from] & ~ourPieces & checkMask;
		
		AddMoves(list, from, targets);
	}
	
	//for bishops and queens
	while (ourDiagonalPieces != 0)
	{
		auto from = PopLowestSquare(ourDiagonalPieces);
		auto targets = BishopAttacks(from, allOccupiedSquares) & ~ourPieces & checkMask;
		
		if(pinnedMask & (1ULL << from))
			targets &= Line[ourKingSquare][from];
		
		AddMoves(list, from, targets);
	}
	
	//for rooks and queens
	while (ourStraightPieces != 0)
	{
		auto from = PopLowestSquare(ourStraightPieces);
		auto targets = RookAttacks(from, allOccupiedSquares) & ~ourPieces & checkMask;
		
		if(pinnedMask & (1ULL << from))
			targets &= Line[ourKingSquare][from];
		
		AddMoves(list, from, targets);
	}
	
	// now for the complicated ahh stuff, PAWNS

	const int forward = (ourColour == Colour::white) ? 8 : -8;
	auto empty = ~allOccupiedSquares;
	
	BitBoard singlePush, doublePush, towardA, towardH;
	
	if (ourColour == Colour::white) 
	{
		singlePush = (ourPawns << 8) & empty;
		doublePush = ((singlePush & RANK_3) << 8) & empty;
		towardA = ((ourPawns & ~FILE_A) << 7) & enemyPieces;
		towardH = ((ourPawns & ~FILE_H) << 9) & enemyPieces;
	}
	else
	{
		singlePush = (ourPawns >> 8) & empty;
		doublePush = ((singlePush & RANK_6) >> 8) & empty;
		towardA = ((ourPawns & ~FILE_A) >> 9) & enemyPieces;
		towardH = ((ourPawns & ~FILE_H) >> 7) & enemyPieces;
	}
	
	AddPawnMoves(list, singlePush & checkMask, forward, MoveType::normal, pinnedMask, ourKingSquare);
	AddPawnMoves(list, doublePush & checkMask, 2 * forward, MoveType::doublePush, pinnedMask, ourKingSquare);
	AddPawnMoves(list, towardA & checkMask, (ourColour == Colour::white) ? 7: -9, MoveType::normal, pinnedMask, ourKingSquare);
	AddPawnMoves(list, towardH & checkMask, (ourColour == Colour::white) ? 9: -7, MoveType::normal, pinnedMask, ourKingSquare);
	
	
	// EN PASSANT
	if (board.enPassantSquare != -1)
	{
		const OneByteData enPassSquare = board.enPassantSquare;
		const int captured = enPassSquare - forward;                 // the pawn being taken
		const BitBoard capturedBit = 1ULL << captured;

		// our pawns that can capture onto ep
		BitBoard candidates = PawnAttacks[as<int>(enemyColour)][enPassSquare] & ourPawns;

		while (candidates)
		{
			const int from = PopLowestSquare(candidates);
			
			auto after = (allOccupiedSquares & ~(1ULL << from) & ~capturedBit) | (1ULL << enPassSquare);
			
			bool ourKingInDanger = (PawnAttacks[as<int>(ourColour)][ourKingSquare] & enemyPawns & ~capturedBit) |
			(KnightAttacks[ourKingSquare] & enemyKnights) |
			(BishopAttacks(ourKingSquare, after) & enemyDiagonalPieces) |
			(RookAttacks(ourKingSquare, after) & enemyStraightPieces);
			
			if (!ourKingInDanger)
			{
				list.Add({as<OneByteData>(from), as<OneByteData>(enPassSquare), MoveType::enPassant, PieceType::knight});
			}
		}
	}
}

void MakeMove(Board& board, Move move)
{	
	auto ourColour = board.WhoToMove;
	auto enemyColour = (ourColour == Colour::white) ? Colour::black : Colour::white;
	const int forward = (ourColour == Colour::white) ? 8 : -8;
	
	auto& enemy = board.pieces[as<int>(enemyColour)];
	auto& ours = board.pieces[as<int>(ourColour)];
	
	BitBoard fromBit = 1ULL << move.from;
	BitBoard toBit = 1ULL << move.to;
	
	// there is always a piece of ours on move.from
	const int moving = as<int>(*PieceOn(board, ourColour, move.from));
	
	board.hash ^= Zobrist::pieceSquareHash[as<int>(ourColour)][moving][move.from];	// XOR out where we are moving from
	board.hash ^= Zobrist::pieceSquareHash[as<int>(ourColour)][moving][move.to];	// and XOR into where we end up
	// there will be a special promotion undoing of this hash and adding promotion piece instead

	const auto captured = PieceOn(board, enemyColour, move.to);
	const bool isCapture = captured.has_value();
	
	board.hash ^= (isCapture) ? Zobrist::pieceSquareHash[as<int>(enemyColour)][as<int>(*captured)][move.to] : 0ULL;
	//xoring with 0 means it stays the same
	
	if (isCapture)
	{
		enemy[as<int>(*captured)] &= ~toBit;
	}

    ours[moving] ^= fromBit | toBit;   // flips from 1->0 and to 0->1

	board.hash ^= (board.enPassantSquare != -1) ? Zobrist::enPassantFileHash[board.enPassantSquare & 7] : 0ULL;
	
	switch (move.type)
	{
        case MoveType::enPassant:
		{
			enemy[as<int>(PieceType::pawn)] &= ~(1ULL << (move.to - forward));
			board.hash ^= Zobrist::pieceSquareHash[as<int>(enemyColour)][as<int>(PieceType::pawn)][move.to - forward];
			break;
		}
        case MoveType::castling:
		{
			// (kingside if move.to > move.from)
			auto rookFrom = (move.to > move.from) ? move.to + 1 : move.to - 2 ;
			auto rookTo = (move.to > move.from) ? move.to - 1 : move.to + 1 ;
			ours[as<int>(PieceType::rook)] &= ~(1ULL << rookFrom);
			ours[as<int>(PieceType::rook)] |= 1ULL << rookTo;
			board.hash ^= Zobrist::pieceSquareHash[as<int>(ourColour)][as<int>(PieceType::rook)][rookFrom];
			board.hash ^= Zobrist::pieceSquareHash[as<int>(ourColour)][as<int>(PieceType::rook)][rookTo];
			break;
		}

        case MoveType::promotion:
		{
			ours[as<int>(PieceType::pawn)] &= ~toBit;
			ours[as<int>(move.promotionPiece)] |= toBit;
			board.hash ^= Zobrist::pieceSquareHash[as<int>(ourColour)][moving][move.to];	// undoing
			// the hash is the exact same operation.
			board.hash ^= Zobrist::pieceSquareHash[as<int>(ourColour)][as<int>(move.promotionPiece)][move.to];	// putting
			// promotion piece instead
			break;
		}
	}

	board.hash ^= Zobrist::castlingHash[board.castlingRights];
    board.castlingRights &= CASTLING_MASK[move.from] & CASTLING_MASK[move.to];
	board.hash ^= Zobrist::castlingHash[board.castlingRights];
	
	board.enPassantSquare = (move.type == MoveType::doublePush) ? as<OneByteSignedData>(move.to - forward) : -1;
	
	board.hash ^= (board.enPassantSquare != -1) ? Zobrist::enPassantFileHash[(move.to - forward) & 7] : 0ULL;
	
	board.halfMoveClock = (moving == as<int>(PieceType::pawn) || isCapture) ? 0 : board.halfMoveClock + 1;
	board.fullMoveNumber += (ourColour == Colour::black) ? 1 : 0;
	
	board.hash ^= Zobrist::blackToMoveHash;	//do this every move

	board.WhoToMove = enemyColour;
}

std::uint64_t Perft(const Board& board, int depth)
{
	if (depth == 0)
	{
		return 1;
	}
	
	MoveList list;
	GenerateLegalMoves(board, list);
	
	if (depth == 1)
	{
		return list.count;
	}
	
	std::uint64_t total = 0;
	for (const Move& move : list)
	{
		Board copy = board;
		MakeMove(copy, move);
		total += Perft(copy, depth - 1);
	}
	
	return total;
}