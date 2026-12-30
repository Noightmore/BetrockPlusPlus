/*
 * Copyright (c) 2025-2026, Pixel Brush <pixelbrush.dev>
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 *
*/

// Infdev 20100327 terrain for the Beta 1.7.3 overworld, ported from LegacyMcServer
#pragma once
#include "../noise/noise_octaves_perlin.h"
#include "../overworld/chunk_gen.h"
#include "chunk.h"
#include "numeric_structs.h"
#include <cstdint>

/**
 * @brief Generates the Infdev 20100327 terrain shape.
 *        Surface blocks, caves, ores and all other features are inherited from Beta 1.7.3,
 *        so that everything in the game remains obtainable
 *
 */
class InfdevGenerator : public OverworldGenerator {
private:
	NoiseOctavesPerlin infdevLowNoiseGen;
	NoiseOctavesPerlin infdevHighNoiseGen;
	NoiseOctavesPerlin infdevSelectorNoiseGen;

	double GetTerrainDensity(Int3 _samplePos);

protected:
	void GenerateTerrain(Chunk& _chunk) override;

public:
	InfdevGenerator(int64_t _seed);
};
