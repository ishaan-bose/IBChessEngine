#pragma once

#include "bitboard.hpp"
#include <array>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <string>
#include <utility>

enum class Colour : OneByteData { white, black };
enum class PieceType : OneByteData { pawn, knight, bishop, rook, queen, king };

template <typename T, std::size_t N>
using Arr = std::array<T, N>;

inline char PieceEnumToChar(PieceType p, Colour colour)
{
	// same order as PieceType, uppercase for white and lowercase for black
	const char* letters = (colour == Colour::white) ? "PNBRQK" : "pnbrqk";
	return letters[static_cast<std::size_t>(p)];
}

inline std::pair<PieceType, Colour> CharToPieceEnum(char c)
{
	// uppercase is white and lowercase is black
	Colour colour = (c >= 'A' && c <= 'Z') ? Colour::white : Colour::black;

	using enum PieceType;
	for (auto piece : {pawn, knight, bishop, rook, queen, king})
	{
		if (PieceEnumToChar(piece, colour) == c)
		{
			return {piece, colour};
		}
	}

	return {pawn, colour};
}

struct Board 
{
	Arr<Arr<BitBoard, 6>, 2> pieces {};
	Colour WhoToMove = Colour::white;
	OneByteData castlingRights = 0;
	OneByteSignedData enPassantSquare = -1;	// -1 means no enPassant square currently
	OneByteData halfMoveClock = 0;
	TwoByteData fullMoveNumber = 1;
	std::uint64_t hash = 0;
};

// which piece of this colour stands on the square, empty if there is none
inline std::optional<PieceType> PieceOn(const Board& board, Colour colour, int square)
{
	const auto& pieces = board.pieces[static_cast<std::size_t>(colour)];
	const BitBoard squareBit = 1ULL << square;

	using enum PieceType;
	for (auto piece : {pawn, knight, bishop, rook, queen, king})
	{
		if (pieces[static_cast<std::size_t>(piece)] & squareBit)
		{
			return piece;
		}
	}

	return std::nullopt;
}



void PutPiece(Board& board, Colour colour, PieceType type, int square);
void PrintBoard(const Board& board);

Board BoardFromFen(const std::string& fen);

// not needed rn i think
/*Board FlipBoard(const Board& board); */