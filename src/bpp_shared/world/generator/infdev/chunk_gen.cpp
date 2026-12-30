/*
 * Copyright (c) 2025-2026, Pixel Brush <pixelbrush.dev>
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 *
*/

#include "chunk_gen.h"
#include "blocks.h"
#include "constants.h"
#include "java_random.h"
#include <algorithm>

namespace {
constexpr int32_t CELL_SIZE = 4;
constexpr int32_t CELLS_XZ = CHUNK_WIDTH / CELL_SIZE;
constexpr int32_t CELLS_Y = CHUNK_HEIGHT / CELL_SIZE;
constexpr double NOISE_SCALE = 684.412;
constexpr double NOISE_SCALE_Y = 984.412;
} // namespace

InfdevGenerator::InfdevGenerator(int64_t _seed) : OverworldGenerator(_seed) {
	// Infdev seeds its noise from a fresh random. Order matters!
	Java::Random infdevRand(_seed);
	infdevLowNoiseGen = NoiseOctavesPerlin(infdevRand, 16);
	infdevHighNoiseGen = NoiseOctavesPerlin(infdevRand, 16);
	infdevSelectorNoiseGen = NoiseOctavesPerlin(infdevRand, 8);
}

/**
 * @brief Sample the terrain density. Anything above 0 is solid
 *
 * @param _samplePos Position in cells, i.e. block position / 4
 */
double InfdevGenerator::GetTerrainDensity(Int3 _samplePos) {
	const double x = double(_samplePos.x);
	const double y = double(_samplePos.y);
	const double z = double(_samplePos.z);

	double heightBias = y * CELL_SIZE - WATER_LEVEL;
	if (heightBias < 0.0)
		heightBias *= 3.0;

	const Vec3 noisePos{ x * NOISE_SCALE, y * NOISE_SCALE_Y, z * NOISE_SCALE };
	auto sampleDensity = [&](NoiseOctavesPerlin& _noiseGen) {
		return std::clamp(_noiseGen.GenerateOctaves(noisePos) / 512.0 - heightBias, -10.0, 10.0);
	};

	const double selector = infdevSelectorNoiseGen.GenerateOctaves(
	                            Vec3{ x * NOISE_SCALE / 80.0, y * NOISE_SCALE / 400.0, z * NOISE_SCALE / 80.0 }) /
	                        2.0;
	if (selector < -1.0)
		return sampleDensity(infdevLowNoiseGen);
	if (selector > 1.0)
		return sampleDensity(infdevHighNoiseGen);

	const double low = sampleDensity(infdevLowNoiseGen);
	const double high = sampleDensity(infdevHighNoiseGen);
	return low + (high - low) * ((selector + 1.0) / 2.0);
}

void InfdevGenerator::GenerateTerrain(Chunk& _chunk) {
	double density[CELLS_XZ + 1][CELLS_XZ + 1][CELLS_Y + 1];
	for (int32_t x = 0; x <= CELLS_XZ; ++x) {
		for (int32_t z = 0; z <= CELLS_XZ; ++z) {
			for (int32_t y = 0; y <= CELLS_Y; ++y)
				density[x][z][y] = GetTerrainDensity({ _chunk.cpos.x * CELLS_XZ + x, y, _chunk.cpos.z * CELLS_XZ + z });
		}
	}

	FillWater(_chunk);

	for (int32_t blockX = 0; blockX < CHUNK_WIDTH; ++blockX) {
		const int32_t cellX = blockX / CELL_SIZE;
		const double lerpX = double(blockX % CELL_SIZE) / CELL_SIZE;
		for (int32_t blockZ = 0; blockZ < CHUNK_WIDTH; ++blockZ) {
			const int32_t cellZ = blockZ / CELL_SIZE;
			const double lerpZ = double(blockZ % CELL_SIZE) / CELL_SIZE;
			for (int32_t blockY = 0; blockY < CHUNK_HEIGHT; ++blockY) {
				const int32_t cellY = blockY / CELL_SIZE;
				const double lerpY = double(blockY % CELL_SIZE) / CELL_SIZE;

				// Interpolate along Y, then X, then Z, to match Infdev
				auto sampleColumn = [&](int32_t _x, int32_t _z) {
					const double* column = density[_x][_z];
					return column[cellY] + (column[cellY + 1] - column[cellY]) * lerpY;
				};
				const double x0z0 = sampleColumn(cellX, cellZ);
				const double x0z1 = sampleColumn(cellX, cellZ + 1);
				const double x1z0 = sampleColumn(cellX + 1, cellZ);
				const double x1z1 = sampleColumn(cellX + 1, cellZ + 1);
				const double z0 = x0z0 + (x1z0 - x0z0) * lerpX;
				const double z1 = x0z1 + (x1z1 - x0z1) * lerpX;
				if (z0 + (z1 - z0) * lerpZ > 0.0)
					_chunk.SetBlockRaw({ uint8_t(blockX), uint8_t(blockY), uint8_t(blockZ) }, BLOCK_STONE);
			}
		}
	}
}
