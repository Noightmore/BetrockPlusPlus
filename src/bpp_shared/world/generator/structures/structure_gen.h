/*
 * Copyright (c) 2026, Pixel Brush <pixelbrush.dev>
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 *
*/

// Optional overworld structures: Infdev brick pyramids, abandoned camps, fishing huts, mineshafts and villages.
// All placement is derived from the world seed, so chunks can generate in any order.
#pragma once
#include "chunk.h"
#include "constants.h"
#include "java_random.h"
#include "numeric_structs.h"
#include "world_wrapper.h"
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <unordered_map>

// Y of the highest solid block of every column in a chunk, indexed by x * CHUNK_WIDTH + z
using SurfaceHeights = std::array<uint8_t, CHUNK_AREA>;

enum class VillagePlot : uint8_t {
	None, // Too steep or too wet to build on
	Empty,
	Plaza,
	Blacksmith,
	Farm,
	Cabin,
	Cottage,
	Mineshaft
};

struct Village {
	static constexpr int32_t SIZE = 4; // In chunks

	Int2 origin{ 0, 0 }; // Chunk position of the first plot
	bool exists = false;
	std::array<VillagePlot, size_t(SIZE* SIZE)> plots{};
	std::array<uint8_t, size_t(SIZE* SIZE)> floorHeights{};

	// Only valid for chunks that belong to the village
	size_t GetPlotIndex(Int2 _cpos) const {
		return size_t((_cpos.z - origin.z) * SIZE + _cpos.x - origin.x);
	}
	VillagePlot GetPlot(Int2 _cpos) const {
		return plots[GetPlotIndex(_cpos)];
	}
};

struct Fishery {
	Int2 cpos;
	Int2 hut; // Relative to the chunk
};

class StructureGenerator {
public:
	// Has to return the terrain of any chunk, without caves or features
	using HeightSampler = std::function<SurfaceHeights(Int2)>;

	StructureGenerator(int64_t _seed, HeightSampler _sampleHeights);

	// Bricks are part of the terrain, so this runs before caves get carved
	void GeneratePyramid(Chunk& _chunk) const;
	// Places the part of any structure that belongs to this chunk
	void Populate(Int2 _cpos, WorldWrapper& _world);
	// Whether trees and lakes have to stay away from this block column
	bool IsReserved(Int2 _pos, int32_t _margin);
	bool IsNearMineshaft(Int2 _pos, int32_t _margin);

	const Village& GetVillage(Int2 _region);
	bool HasCamp(Int2 _cpos);
	bool HasMineshaft(Int2 _cpos);
	// Returns the position of the fishing hut in this chunk, if there is one
	std::optional<Int2> GetFishery(Int2 _cpos);
	Int2 GetPyramidCenter(Int2 _region) const;

private:
	int64_t seed;
	HeightSampler sampleHeights;
	std::unordered_map<Int2, Village> villages;
	std::unordered_map<Int2, std::optional<Int2>> camps;
	std::unordered_map<Int2, std::optional<Fishery>> fisheries;

	Java::Random GetRandom(Int2 _pos, int64_t _salt) const;
	bool IsNearPyramid(Int2 _pos, int32_t _distance) const;
	bool IsNearVillage(Int2 _cpos);
	bool PlanVillage(Village& _village, Java::Random& _rand);
	const Village* FindVillage(Int2 _cpos);
	void PopulateVillage(const Village& _village, Int2 _cpos, WorldWrapper& _world);
	bool IsCampSite(Int2 _cpos);
	std::optional<Int2> FindFisherySite(Int2 _cpos);
	void PopulateFishery(Int2 _cpos, Int2 _hut, WorldWrapper& _world);
	void PopulateMineshaft(Int2 _cpos, WorldWrapper& _world);
	void PopulateCamp(Int2 _cpos, WorldWrapper& _world);
};
