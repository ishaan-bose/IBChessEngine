#include "attacks.hpp"
#include "bitboard.hpp"
#include "board.hpp"
#include "move.hpp"
#include <bit>

#define as static_cast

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
    auto ArrayOfOtherColourPieces = board.pieces[as<int>(by)];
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


void GenerateLegalMoves(const Board& board, MoveList& list)
{
	/*
	 * us, them    = side to move, and the other colour
	own         = Occupancy(board, us)
	occupied    = own | Occupancy(board, them)
	kingSquare  = countr_zero(our king bitboard)
	 * */
	 
	auto ourColour = board.WhoToMove;
	auto enemyColour = (ourColour == Colour::white) ? Colour::black : Colour::white;
	auto ourPieces = Occupancy(board, ourColour);
	auto allOccupiedSquares = Occupancy(board, enemyColour) | ourPieces;
	auto ourKingSquare = std::countr_zero(board.pieces[as<int>(ourColour)][as<int>(PieceType::king)]);
	
	//quite a very weird and hard to read looking ahh code. read it slowly and carefully.
	auto whoIsGivingCheckToUs = (
		( PawnAttacks[as<int>(ourColour)][ourKingSquare] & board.pieces[as<int>(enemyColour)][as<int>(PieceType::pawn)]) | 
		( KnightAttacks[ourKingSquare] & board.pieces[as<int>(enemyColour)][as<int>(PieceType::knight)]) |
		( BishopAttacks(ourKingSquare, allOccupiedSquares) & (board.pieces[as<int>(enemyColour)][as<int>(PieceType::bishop)] | board.pieces[as<int>(enemyColour)][as<int>(PieceType::queen)])) | 
		( RookAttacks(ourKingSquare, allOccupiedSquares) & (board.pieces[as<int>(enemyColour)][as<int>(PieceType::rook)] | board.pieces[as<int>(enemyColour)][as<int>(PieceType::queen)]))
	);
	
	auto bitBoardWithoutOurKing = allOccupiedSquares & ~(1ULL << ourKingSquare);
	auto targetSquares = KingAttacks[ourKingSquare] & ~ourPieces;
	
	while (targetSquares != 0)
	{
		auto to = PopLowestSquare(targetSquares);
		if (!IsSquareAttacked(board, to, enemyColour, bitBoardWithoutOurKing))
		{
			list.Add({as<OneByteData>(ourKingSquare), as<OneByteData>(to), MoveType::normal, PieceType::knight});	// since this is a king move, it doesn't really matter
			// what the promotion piece is, not like the king can promote as far as I am aware... unless 😳
			// the promotion that would never happen can be a knight, because I like horsies
		}
	}
	
	// TODO: implement the move gen of other pieces and also handle pins and such.
	
}