#pragma once

#include "board.hpp"
#include "move.hpp"
#include <cstdint>
#include <string>

constexpr int INPUTS = 768;
constexpr int HIDDEN = 128;          // 1024 for the big network later
constexpr int KING_BUCKETS = 1;      // 4 later
constexpr int OUTPUT_BUCKETS = 1;    // 8 later

constexpr int QA = 255;
constexpr int QB = 64;
constexpr int SCALE = 400;

using Accumulator = Arr<std::int16_t, HIDDEN>;
using Accumulators = Arr<Accumulator, 2>;

struct NetworkHeader
{
	char magic[4];
	std::uint32_t version, kingBuckets, hiddenSize, outputBuckets, qa, qb, scale;
	std::uint8_t kingBucketTable[32];
};
static_assert(sizeof(NetworkHeader) == 64);

struct Network
{
	Arr<Arr<Arr<std::int16_t, HIDDEN>, INPUTS>, KING_BUCKETS> featureWeights;
	Arr<std::int16_t, HIDDEN> featureBias;
	Arr<Arr<std::int16_t, 2 * HIDDEN>, OUTPUT_BUCKETS> outputWeights;
	Arr<std::int16_t, OUTPUT_BUCKETS> outputBias;
};

bool LoadNetwork(const std::string& path);
bool LoadEmbeddedNetwork();

int FeatureIndex(Colour view, Colour pieceColour, PieceType type, int square);

void RefreshAccumulators(const Board& board, Accumulators& acc);

void UpdateAccumulators(const Board& before, Move move, Accumulators& acc);

int Evaluate(const Accumulators& acc, Colour sideToMove);