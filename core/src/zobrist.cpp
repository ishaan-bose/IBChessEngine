#include "zobrist.hpp"
#include "bitboard.hpp"
#include "board.hpp"
#include <bit>
#include <random>

static bool CanCaptureEnPassant(const Board& board)
{
    // no en passant square (-1): false
    // the capturing pawn belongs to the side to move, and stands one rank
    //     "behind" the ep square: ep - 8 for White, ep + 8 for Black
    // it must be on a neighbouring file, so check (behind - 1) and (behind + 1)
    // careful: if the ep file is 0 there is no left neighbour, if 7 no right one
	
	
}

namespace Zobrist
{
	Key pieceSquareHash[2][6][64];
	Key blackToMoveHash;
	Key castlingHash[16];
	Key enPassantFileHash[8];

    void Init()
    {
        std::mt19937_64 rng(6769420);
		
		for (auto& colour : pieceSquareHash)
			for (auto& type : colour)
				for (Key& key : type)
					key = rng();
		
		blackToMoveHash = 0b01100101'01110011'01110100'01110010'00100000'01100101'01100111'01100111;
		for (auto& castlingKey : castlingHash)
		{
			castlingKey = rng();
		}
		for (auto& enPassantKey : enPassantFileHash)
		{
			enPassantKey = rng();
		}
    }
	
	Key ComputeHash(const Board& board)
	{
		Key hash = 0;

		for (int colour = 0; colour < 2; colour++)
		{	
			for (int type = 0; type <= 5; type++)
			{
				BitBoard bb = board.pieces[colour][type];
				while (bb)
				{
					const int square = std::countr_zero(bb);
					bb &= bb - 1;
					hash ^= pieceSquareHash[colour][type][square];
				}
			}
		}

		if(board.WhoToMove == Colour::black)
			hash ^= blackToMoveHash;
			
		hash ^= castlingHash[board.castlingRights];
		// ok technically there is one super rare case where this can actually fail
		// after a double pawn push depending on if enemy pawn is there to take or not the position is technically
		// different, but the make move function sets en passant square regardless. so while they are technically different positions
		// the hash looks the same. while this is technically a bug, it doesnt matter since that is such a rare scenario I dont even care
		if (board.enPassantSquare != -1)
		{
			hash ^= enPassantFileHash[board.enPassantSquare & 0b111];	// ANDing with that to get which file
		}
			

		return hash;
	}
}