#include "attacks.hpp"
#include "bitboard.hpp"
#include "board.hpp"
#include <array>
#include <bit>

#define as static_cast

//this part of the program is for a super fast lookup for knight attacks
//and is done ONLY at the start of program and not continuously
//infact doing it with constexpr can also be fine ngl though its fine not necessary
Arr<BitBoard, 64> MakeKnightAttacks()
{
	Arr<BitBoard, 64> table {};
	const int jumps[8][2] = { {2,1}, {1,2}, {-1, -2}, {-2, -1}, {-1, 2}, {2, -1}, {1, -2}, {-2, 1}};
	
	for (int square = 0; square < 64; square++)
	{
		int row = square / 8;
        int col = square % 8;
		
		for (auto jump : jumps) 
		{
			int newRow = row + jump[0];
			int newColumn = col + jump[1];
			
			if(0 <= newRow && newRow <= 7 && 0 <= newColumn && newColumn <= 7)
			{
				SetBit(table[square], GetSquare(newRow, newColumn));
			}
		}
	}
	
	return table;
}

//similarly for king ones
Arr<BitBoard, 64> MakeKingAttacks()
{
	Arr<BitBoard, 64> table {};
	const int jumps[8][2] = { {1,0}, {0,1}, {-1, 0}, {0, -1}, {1, -1}, {-1, 1}, {1, 1}, {-1, -1}};
	
	for (int square = 0; square < 64; square++) 
	{
		int row = square / 8;
        int col = square % 8;
		
		for (auto jump : jumps) 
		{
			int newRow = row + jump[0];
			int newColumn = col + jump[1];
			
			if(0 <= newRow && newRow <= 7 && 0 <= newColumn && newColumn <= 7)
			{
				SetBit(table[square], GetSquare(newRow, newColumn));
			}
		}
	}
	
	return table;
}



const Arr<BitBoard, 64> KnightAttacks = MakeKnightAttacks();
const Arr<BitBoard, 64> KingAttacks = MakeKingAttacks();

// Magic numbers from Shallow Blue (src/attacks.h), MIT licence,
// Copyright (c) 2017-2019 Rhys Rustad-Elliott
// https://github.com/GunshipPenguin/shallow-blue

const Arr<BitBoard, 64> RookMagics = {
    0xa8002c000108020ULL, 0x6c00049b0002001ULL, 0x100200010090040ULL, 0x2480041000800801ULL,
    0x280028004000800ULL, 0x900410008040022ULL, 0x280020001001080ULL, 0x2880002041000080ULL,
    0xa000800080400034ULL, 0x4808020004000ULL, 0x2290802004801000ULL, 0x411000d00100020ULL,
    0x402800800040080ULL, 0xb000401004208ULL, 0x2409000100040200ULL, 0x1002100004082ULL,
    0x22878001e24000ULL, 0x1090810021004010ULL, 0x801030040200012ULL, 0x500808008001000ULL,
    0xa08018014000880ULL, 0x8000808004000200ULL, 0x201008080010200ULL, 0x801020000441091ULL,
    0x800080204005ULL, 0x1040200040100048ULL, 0x120200402082ULL, 0xd14880480100080ULL,
    0x12040280080080ULL, 0x100040080020080ULL, 0x9020010080800200ULL, 0x813241200148449ULL,
    0x491604001800080ULL, 0x100401000402001ULL, 0x4820010021001040ULL, 0x400402202000812ULL,
    0x209009005000802ULL, 0x810800601800400ULL, 0x4301083214000150ULL, 0x204026458e001401ULL,
    0x40204000808000ULL, 0x8001008040010020ULL, 0x8410820820420010ULL, 0x1003001000090020ULL,
    0x804040008008080ULL, 0x12000810020004ULL, 0x1000100200040208ULL, 0x430000a044020001ULL,
    0x280009023410300ULL, 0xe0100040002240ULL, 0x200100401700ULL, 0x2244100408008080ULL,
    0x8000400801980ULL, 0x2000810040200ULL, 0x8010100228810400ULL, 0x2000009044210200ULL,
    0x4080008040102101ULL, 0x40002080411d01ULL, 0x2005524060000901ULL, 0x502001008400422ULL,
    0x489a000810200402ULL, 0x1004400080a13ULL, 0x4000011008020084ULL, 0x26002114058042ULL,
};

const Arr<BitBoard, 64> BishopMagics = {
    0x89a1121896040240ULL, 0x2004844802002010ULL, 0x2068080051921000ULL, 0x62880a0220200808ULL,
    0x4042004000000ULL, 0x100822020200011ULL, 0xc00444222012000aULL, 0x28808801216001ULL,
    0x400492088408100ULL, 0x201c401040c0084ULL, 0x840800910a0010ULL, 0x82080240060ULL,
    0x2000840504006000ULL, 0x30010c4108405004ULL, 0x1008005410080802ULL, 0x8144042209100900ULL,
    0x208081020014400ULL, 0x4800201208ca00ULL, 0xf18140408012008ULL, 0x1004002802102001ULL,
    0x841000820080811ULL, 0x40200200a42008ULL, 0x800054042000ULL, 0x88010400410c9000ULL,
    0x520040470104290ULL, 0x1004040051500081ULL, 0x2002081833080021ULL, 0x400c00c010142ULL,
    0x941408200c002000ULL, 0x658810000806011ULL, 0x188071040440a00ULL, 0x4800404002011c00ULL,
    0x104442040404200ULL, 0x511080202091021ULL, 0x4022401120400ULL, 0x80c0040400080120ULL,
    0x8040010040820802ULL, 0x480810700020090ULL, 0x102008e00040242ULL, 0x809005202050100ULL,
    0x8002024220104080ULL, 0x431008804142000ULL, 0x19001802081400ULL, 0x200014208040080ULL,
    0x3308082008200100ULL, 0x41010500040c020ULL, 0x4012020c04210308ULL, 0x208220a202004080ULL,
    0x111040120082000ULL, 0x6803040141280a00ULL, 0x2101004202410000ULL, 0x8200000041108022ULL,
    0x21082088000ULL, 0x2410204010040ULL, 0x40100400809000ULL, 0x822088220820214ULL,
    0x40808090012004ULL, 0x910224040218c9ULL, 0x402814422015008ULL, 0x90014004842410ULL,
    0x1000042304105ULL, 0x10008830412a00ULL, 0x2520081090008908ULL, 0x40102000a0a60140ULL,
};

Arr<BitBoard, 64> RookMasks;
Arr<int, 64>      RookShifts;
Arr<int, 64>      RookStarts;
Arr<BitBoard, 102400> RookTable;

Arr<BitBoard, 64> BishopMasks;
Arr<int, 64>      BishopShifts;
Arr<int, 64>      BishopStarts;
Arr<BitBoard, 5248> BishopTable;

Arr<Arr<BitBoard, 64>, 64> Between;
Arr<Arr<BitBoard, 64>, 64> Line;

BitBoard RookMask(int square)
{
	BitBoard mask = 0;
	
	int row = square / 8;
	int col = square % 8;
	
	while (row < 6)
	{
		row += 1;
		SetBit(mask, GetSquare(row, col));
	}
	
	row = square / 8;
	col = square % 8;
	
	while (row > 1)
	{
		row -= 1;
		SetBit(mask, GetSquare(row, col));
	}
	
	row = square / 8;
	col = square % 8;
	
	while(col < 6)
	{
		col += 1;
		SetBit(mask, GetSquare(row, col));
	}
	
	row = square / 8;
	col = square % 8;
	
	while(col > 1)
	{
		col -= 1;
		SetBit(mask, GetSquare(row, col));
	}
	
    return mask;
	
}

BitBoard BishopMask(int square)
{
    // diagonal walk on an empty board, with all four edges cut off
    return DiagonalAttacks(square, 0) & 0x007E7E7E7E7E7E00ULL;
}

// technically lot of places here rooks and bishops are mentioned but since queen also uses the same code it applies to it as well!
void InitSlidingAttacks()
{
    int start = 0;
    for (int square = 0; square < 64; square++)
    {
		
		auto mask = RookMasks[square] = RookMask(square);	// the mask contains the squares that it can go and also needs a blocker check
		// hence end squares dont count
		RookShifts[square] = 64 - std::popcount(mask);	//how much to shift the top bits of the final result of the multiplication back down
		// here we see how many top bits are set to 1, and shift it all down by 64 - [that much]
		RookStarts[square] = start;	//wouldnt be needed if every chunk of bitboards was 4096 bitboards big but this is jsut a way to save some memory

        BitBoard subset = 0;
        do {
			
			auto attacks = StraightAttacks(square, subset);	//what attacks are possible in a board with given occupancy of blockers
			// and since all the blockers we care about are the subsets, we pass that in. This is the one *generating* it at the very start
			// and this StraightAttacks will not be called EVER again after this.
			
			auto index = (subset * RookMagics[square]) >> RookShifts[square];	// we index into it
			
			RookTable[start + index] = attacks; // ok fine NOW we index into it with what was before just the computed index
            
            subset = (subset - mask) & mask;
			
			/*
			THIS ONE LINER THING IS QUITE AN ADVANCED BIT MANIPULATION TRICK!
			
			we are binary counting down all possible permutations of blockers (I say permutations but its still not done in a binary
			permutation like way instead its done in some other weird ass way, but it still goes through every possible subset)
			until we hit 0 which means we are done iterating through all the subsets, which means the binary counting is done.
			this actually goes more kinda into depth about how bits work, but essentially from my understanding
			the subtraction while technically is a subtraction mathematically, its best not to think of it that way.
			rather think in the CPU what happens binary wise. all subtraction done in CPU's are two's complement
			and that itself is a one's complement + 1. so in the loop subset is *some* particular subset of the mask
			meaning that it has some of the bits that corresponds to a square being occupied like on or off, and everything else
			is still 0 as it is in the mask. mask just has everything that can be a potential blocker square as 1
			now when we "subtract" (aka one's complement + 1) we flip all the bits of the mask, which means now it is mostly filled
			with 1's except in the place where it was supposed to mask. and this place now has 0's. now since subset is strictly a subset
			as the name implies obviously, all its bits that are 1 strictly fit into all the 0's nice and snuggly.
			and now here the adding of 1 from the two's complement comes into picture, we obviously want this to iterate through stuff,
			so when we add a 1, since most bits of this new subset fitted into mask thingy are just 1, it nicely and neatly just ripples through it
			all until it can actually find an empty 0. while many other bits are affected here, it will not matter since we are ANDing it with the original
			mask anyways. this effectively does the binary counting within the masked bits subset itself, and we just make sure it is strictly
			within the mask by just ANDing it with it.
			*/
			
        } while (subset != 0);

        start += 1 << std::popcount(mask);
    }
	
	// now the bishop and diagonal equivalent to it
	
	start = 0;
    for (int square = 0; square < 64; square++)
    {
		
		auto mask = BishopMasks[square] = BishopMask(square);
		BishopShifts[square] = 64 - std::popcount(mask);
		BishopStarts[square] = start;

        BitBoard subset = 0;
        do {
			
			auto attacks = DiagonalAttacks(square, subset);	
			
			auto index = (subset * BishopMagics[square]) >> BishopShifts[square];
			
			BishopTable[start + index] = attacks;
            subset = (subset - mask) & mask;
			
        } while (subset != 0);

        start += 1 << std::popcount(mask);
    }
	
	for (int a = 0; a < 64; a++)
	{
		for (int b = 0; b < 64; b++) 
		{
			BitBoard bitA = 0;
			BitBoard bitB = 0;
			SetBit(bitB, b);
			SetBit(bitA, a);
			
			if(StraightAttacks(a, 0) & bitB)
			{
				Line[a][b] = (StraightAttacks(a, 0) & StraightAttacks(b, 0)) | bitA | bitB;
				Between[a][b] = StraightAttacks(a, bitB) & StraightAttacks(b, bitA);
			}
			else if(DiagonalAttacks(a, 0) & bitB)
			{
				Line[a][b] = (DiagonalAttacks(a, 0) & DiagonalAttacks(b, 0)) | bitA | bitB;
				Between[a][b] = DiagonalAttacks(a, bitB) & DiagonalAttacks(b, bitA);
			}
			else
			{
				Line[a][b] = Between[a][b] = 0;
			}
		}
	}
}

BitBoard RookAttacks(int square, BitBoard occupied)
{
	auto 		blockers = occupied & RookMasks[square];
	return RookTable[RookStarts[square] + ((blockers * RookMagics[square]) >> RookShifts[square])];
}

BitBoard BishopAttacks(int square, BitBoard occupied)
{
    auto blockers = occupied & BishopMasks[square];
	return BishopTable[BishopStarts[square] + ((blockers * BishopMagics[square]) >> BishopShifts[square])];
}

BitBoard QueenAttacks(int square, BitBoard occupied)
{
    return RookAttacks(square, occupied) | BishopAttacks(square, occupied);
}

Arr<Arr<BitBoard, 64>, 2> MakePawnAttacks()
{
	Arr<Arr<BitBoard, 64>, 2> PawnAttacks {};
	
	//first for white

	for (int square = 0; square < 64; square++)
	{
		int newRow = (square / 8) + 1;
		int newColumn = (square % 8) + 1;
		
		if(0 <= newRow && newRow <= 7 && 0 <= newColumn && newColumn <= 7)
		{
			SetBit(PawnAttacks[as<int>(Colour::white)][square], GetSquare(newRow, newColumn));
		}
		
		newRow = (square / 8) + 1;
		newColumn = (square % 8) - 1;
		
		if(0 <= newRow && newRow <= 7 && 0 <= newColumn && newColumn <= 7)
		{
			SetBit(PawnAttacks[as<int>(Colour::white)][square], GetSquare(newRow, newColumn));
		}
		
		newRow = (square / 8) - 1;
		newColumn = (square % 8) + 1;
		
		if(0 <= newRow && newRow <= 7 && 0 <= newColumn && newColumn <= 7)
		{
			SetBit(PawnAttacks[as<int>(Colour::black)][square], GetSquare(newRow, newColumn));
		}
		
		newRow = (square / 8) - 1;
		newColumn = (square % 8) - 1;
		
		if(0 <= newRow && newRow <= 7 && 0 <= newColumn && newColumn <= 7)
		{
			SetBit(PawnAttacks[as<int>(Colour::black)][square], GetSquare(newRow, newColumn));
		}
	}
	
	return PawnAttacks;
}

const Arr<Arr<BitBoard, 64>, 2> PawnAttacks = MakePawnAttacks();
