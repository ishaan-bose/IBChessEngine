#pragma once
#include "bitboard.hpp"
#include "board.hpp"

enum class MoveType : OneByteData { normal, doublePush, enPassant, castling, promotion };

struct Move
{
	OneByteData from;
	OneByteData to;
	MoveType type;
	PieceType promotionPiece;
};

// purposely leaving everything uninitialized so that during actual move generation it doesn't waste time
// doing that initialization nonsense
struct MoveList
{
    Arr<Move, 256> moves;
    int count = 0;

    void Add(Move move) {moves[count++] = move;}

    const Move* begin() const { return moves.data(); }
	const Move* end()   const { return moves.data() + count; }
};

