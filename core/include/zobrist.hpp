#pragma once
#include "board.hpp"
#include <cstdint>

using Key = std::uint64_t;

namespace Zobrist
{
    extern Key pieceSquareHash[2][6][64];
	extern Key blackToMoveHash;
	extern Key castlingHash[16];
	extern Key enPassantFileHash[8];
	
	Key ComputeHash(const Board& board);

    void Init();
}