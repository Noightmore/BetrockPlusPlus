/*
 * Copyright (c) 2026, Pixel Brush <pixelbrush.dev>
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 *
*/

#include "structure_gen.h"
#include "blocks.h"
#include "enums/items.h"
#include "inventory/item_stack.h"
#include "items/item_properties.h"
#include "tile_entities/tile_entity_chest.h"
#include "tile_entities/tile_entity_furnace.h"
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace {
constexpr int32_t PYRAMID_REGION_SIZE = 1024; // In blocks
constexpr int32_t PYRAMID_HEIGHT = CHUNK_HEIGHT - 1;

constexpr int32_t VILLAGE_REGION_SIZE = 32; // In chunks
constexpr int32_t VILLAGE_ATTEMPTS = 48;
constexpr int32_t VILLAGE_MAX_SLOPE = 7;
constexpr size_t VILLAGE_MIN_PLOTS = 8;
constexpr int32_t VILLAGE_DISTANCE = 256; // How far camps and fishing huts have to stay away, in blocks

// At most one camp per region. The margin keeps those of neighboring regions apart
constexpr int32_t CAMP_REGION_SIZE = 12; // In chunks
constexpr int32_t CAMP_REGION_MARGIN = 5;
constexpr int32_t CAMP_ATTEMPTS = 12;
constexpr int32_t CAMP_OFFSET = 3; // Within the chunk, in blocks
constexpr int32_t CAMP_MAX_SLOPE = 4;

constexpr int32_t MINESHAFT_RARITY = 300; // One in this many chunks
constexpr int32_t MINESHAFT_MAX_SLOPE = 4;
constexpr int32_t MINESHAFT_MAX_DEPTH = 50;
constexpr int32_t VILLAGE_MINESHAFT_CHANCE = 30; // In percent

// At most one fisherman's rest per region. The margin keeps those of neighboring regions apart
constexpr int32_t FISHERY_REGION_SIZE = 16; // In chunks
constexpr int32_t FISHERY_REGION_MARGIN = 6;
constexpr int32_t FISHERY_ATTEMPTS = 64; // Most of these are too close to a village

constexpr int32_t HUT_WIDTH = 7;
constexpr int32_t HUT_DEPTH = 5;
constexpr int32_t DOCK_LENGTH = 8;

constexpr int64_t SALT_PYRAMID = 13871;
constexpr int64_t SALT_VILLAGE = 20100618;
constexpr int64_t SALT_PLOT = 20100624;
constexpr int64_t SALT_CAMP = 20100629;
constexpr int64_t SALT_FISHERY = 20110114;
constexpr int64_t SALT_MINESHAFT = 20110208;

constexpr uint8_t WOOL_BLACK = 15;
constexpr uint8_t SLAB_COBBLESTONE = 3;
constexpr uint8_t TORCH_ON_FLOOR = 5;

enum class LootType : uint8_t {
	Camp,
	Fishing,
	Mineshaft,
	Farm,
	Blacksmith
};

// Layers go from the floor upwards, rows from north to south, characters from west to east.
// Doors face north, unless noted otherwise. See PlaceSymbol for what the characters mean.
using Layer = std::vector<std::string_view>;
struct Blueprint {
	std::vector<Layer> layers;
	int32_t doorX; // Where a path has to lead to, or -1
	bool hasDoorTorches = true;
};

const Blueprint CABIN{ {
	                       { "PPPPPPP", "PPPPPPP", "PPPPPPP", "PPPPPPP", "PPPPPPP", "PPPPPPP" },
	                       { "LPPDPPL", "P.....P", "P.....P", "Pb...bP", "PB...BP", "LPPPPPL" },
	                       { "LPPUPPL", "P3...3P", "G.....G", "G.....G", "P.....P", "LPGGGPL" },
	                       { "LPPPPPL", "P.....P", "P.....P", "P.....P", "P.....P", "LPPPPPL" },
	                       { "^^^^^^^", "P.....P", "P.....P", "P.....P", "P.....P", "vvvvvvv" },
	                       { "       ", "^^^^^^^", "P.....P", "P.....P", "vvvvvvv", "       " },
	                       { "       ", "       ", "^^^^^^^", "vvvvvvv", "       ", "       " },
	                   },
	                   3 };

const Blueprint COTTAGE{ {
	                         { "CCCCCC", "CCCCCC", "CCCCCC", "CCCCCC", "CCCCCC", "CCCCCC" },
	                         { "CCDCCC", "C....C", "C....C", "C...bC", "C...BC", "CCCCCC" },
	                         { "CPUPPC", "P3...P", "G....G", "G....G", "P....P", "CPGGPC" },
	                         { "CPPPPC", "P....P", "P....P", "P....P", "P....P", "CPPPPC" },
	                         { "LLLLLL", "LPPPPL", "LPPPPL", "LPPPPL", "LPPPPL", "LLLLLL" },
	                     },
	                     2 };

// The farmer's house, with a wheat field next to it
const Blueprint FARM{ {
	                      { "PPPPPP LLLLLL", "PPPPPP LffWfL", "PPPPPP LffWfL", "PPPPPP LffWfL", "PPPPPP LffWfL",
	                        "PPPPPP LffWfL", "       LffWfL", "       LffWfL", "       LLLLLL" },
	                      { "LPDPPL ......", "P....P .ww.w.", "P....P .ww.w.", "PT..bP .ww.w.", "PH..BP .ww.w.",
	                        "LPPPPL .ww.w.", "       .ww.w.", "       .ww.w.", "       5....5" },
	                      { "LPUPPL", "P3...P", "G....G", "G....G", "P....P", "LPGGPL" },
	                      { "LPPPPL", "P....P", "P....P", "P....P", "P....P", "LPPPPL" },
	                      { "^^^^^^", "P....P", "P....P", "P....P", "P....P", "vvvvvv" },
	                      { "      ", "^^^^^^", "P....P", "P....P", "vvvvvv", "      " },
	                      { "      ", "      ", "^^^^^^", "vvvvvv", "      ", "      " },
	                  },
	                  2 };

// Nothing flammable in here, because of the lava
const Blueprint BLACKSMITH{
	{
	    { "CCCCCCCCCC", "CCCCCCCCCC", "CCCCCCCCCC", "CCCCCCCCCC", "CCCCCCCCCC", "CCCCCCCCCC", "CCCCCCCCCC" },
	    { "CCDCCC...C", "C....C...N", "C........N", "C....C..C.", "CH...C.C~C", "C....C..C.", "CCCCCCCCCC" },
	    { "CCUCCC...C", "C3...C....", "G.........", "G....C....", "C....C....", "C....C....", "CCGGCCCCCC" },
	    { "CCCCCCCCCC", "C....C...C", "C....C...C", "C....C...C", "C....C...C", "C....C...C", "CCCCCCCCCC" },
	    { "----------", "----------", "----------", "----------", "----------", "----------", "----------" },
	},
	2
};

// Open towards the south, with a campfire in front of it. Fire can reach two blocks far, so it has to stay three
// blocks away from anything flammable. The gravel keeps tall grass from growing next to it
const Blueprint CAMP{ {
	                      { "PPPPPPP  ", "PPPPPPP  ", "PPPPPPP  ", "PPPPPPP  ", "PPPPPPP  ", " ggggg   ", " ggggg   ",
	                        " ggRgg   ", " ggggg   ", " ggggg   " },
	                      { "MMMMMMM.F", "MTSH.bM.F", "M....BM..", "M.....M.F", "MM...MM..", "...s....F", ".........",
	                        ".s...s..F", ".........", "...s....F" },
	                      { "MMMMMMM", "M...3.M", "M.....M", "M.....M", "MM...MM" },
	                      { " MMMMM ", " Mx..M ", " M...M ", " M..xM ", " M...M " },
	                      { "  MMM  ", "  MMM  ", "  MMM  ", "  MMM  ", "  MMM  " },
	                  },
	                  -1 };

// The dock starts at the door of this hut, which is on the south side
const Blueprint FISHING_HUT{ {
	                             { "PPPPPPP", "PPPPPPP", "PPPPPPP", "PPPPPPP", "PPPPPPP" },
	                             { "LPPPPPL", "PH...bP", "PT...BP", "P.....P", "LPPdPPL" },
	                             { "LPGGGPL", "P....3P", "G.....G", "P.....P", "LPPuPPL" },
	                             { "^^^^^^^", "P.....P", "P.....P", "P.....P", "vvvvvvv" },
	                             { "       ", "^^^^^^^", "PPPPPPP", "vvvvvvv", "       " },
	                         },
	                         -1 };

// The roof above a mineshaft. The hole is in the middle, and gets dug afterwards
const Blueprint PITHEAD{ {
	                         { "CCCCCC", "CCCCCC", "CCCCCC", "CCCCCC", "CCCCCC", "CCCCCC" },
	                         { "L....L", "F....F", "F....F", "F....F", "FH..TF", "LFFFFL" },
	                         { "L1..2L", "......", "......", "......", "......", "L....L" },
	                         { "LPPPPL", "P....P", "P....P", "P....P", "P....P", "LPPPPL" },
	                         { "^^^^^^", "PPPPPP", "PPPPPP", "PPPPPP", "PPPPPP", "vvvvvv" },
	                     },
	                     2,
	                     false };

struct LootEntry {
	ItemId id;
	int8_t maxCount;
	int8_t minCount = 1;
};

// An item that only some chests have
struct LootChance {
	ItemId id;
	int32_t chance; // In percent
};

struct LootTable {
	std::span<const LootEntry> guaranteed; // Always in the chest
	std::span<const LootEntry> random;     // 3 to 6 of these
	int32_t ironChance = 0;                // Percentage of chests with a piece of iron gear
	int32_t diamondChance = 0;             // Percentage of chests with something made out of diamond
	std::span<const LootChance> chances = {};
};

const LootTable& GetLootTable(LootType _type) {
	static constexpr LootEntry CAMP_GUARANTEED[] = {
		{ Items::Id::PORKCHOP_COOKED, 3 },
		{ Items::Id::LEATHER, 3 },
	};
	static constexpr LootChance CAMP_CHANCES[] = {
		{ Items::Id::FLINT_AND_STEEL, 90 },
	};
	static constexpr LootEntry CAMP_RANDOM[] = {
		{ Items::Id::BREAD, 2 },         { Items::Id::APPLE, 1 },         { Items::Id::COAL, 4 },
		{ Items::Id::STICK, 6 },         { Items::Id::STRING, 4 },        { Items::Id::ARROW, 8 },
		{ Items::Id::BONE, 3 },          { Items::Id::PICKAXE_STONE, 1 }, { Items::Id::SWORD_STONE, 1 },
		{ Items::Id::IRON, 2 },          { Items::Id::FISHING_ROD, 1 },   { Items::Id::HELMET_LEATHER, 1 },
		{ Items::Id::BOOTS_LEATHER, 1 },
	};
	static constexpr LootEntry FISHING_GUARANTEED[] = {
		{ Items::Id::FISHING_ROD, 3, 2 },
		{ Items::Id::BOAT, 1 },
	};
	static constexpr LootEntry FISHING_RANDOM[] = {
		{ Items::Id::FISH, 3 },   { Items::Id::FISH_COOKED, 3 }, { Items::Id::STRING, 6 },
		{ Items::Id::STICK, 6 },  { Items::Id::BREAD, 2 },       { Items::Id::COAL, 4 },
		{ Items::Id::BUCKET, 1 }, { Items::Id::BOWL, 2 },        { Items::Id::BOOTS_LEATHER, 1 },
	};
	static constexpr LootEntry MINESHAFT_GUARANTEED[] = {
		{ ItemId(BLOCK_TORCH), 16, 4 },
	};
	static constexpr LootChance MINESHAFT_CHANCES[] = {
		{ Items::Id::PICKAXE_WOOD, 90 },
		{ Items::Id::PICKAXE_STONE, 90 },
		{ Items::Id::PICKAXE_IRON, 30 },
		{ Items::Id::PICKAXE_DIAMOND, 5 },
	};
	static constexpr LootEntry FARM_RANDOM[] = {
		{ Items::Id::SEEDS_WHEAT, 8 }, { Items::Id::WHEAT, 6 },  { Items::Id::BREAD, 3 },
		{ Items::Id::HOE_STONE, 1 },   { Items::Id::BUCKET, 1 }, { Items::Id::EGG, 4 },
		{ Items::Id::SUGARCANE, 3 },
	};
	static constexpr LootEntry BLACKSMITH_RANDOM[] = {
		{ Items::Id::IRON, 5 },
		{ Items::Id::COAL, 8 },
		{ Items::Id::GOLD, 2 },
		{ Items::Id::BREAD, 2 },
		{ Items::Id::PICKAXE_IRON, 1 },
		{ Items::Id::SWORD_IRON, 1 },
		{ Items::Id::SHOVEL_IRON, 1 },
		{ Items::Id::HELMET_IRON, 1 },
		{ Items::Id::BOOTS_IRON, 1 },
		{ Items::Id::BUCKET, 1 },
		{ Items::Id::FLINT_AND_STEEL, 1 },
	};
	static constexpr LootTable CAMP_LOOT{ CAMP_GUARANTEED, CAMP_RANDOM, 15, 5, CAMP_CHANCES };
	static constexpr LootTable FISHING_LOOT{ FISHING_GUARANTEED, FISHING_RANDOM, 15, 5 };
	static constexpr LootTable MINESHAFT_LOOT{ MINESHAFT_GUARANTEED, {}, 0, 0, MINESHAFT_CHANCES };
	static constexpr LootTable FARM_LOOT{ {}, FARM_RANDOM };
	static constexpr LootTable BLACKSMITH_LOOT{ {}, BLACKSMITH_RANDOM, 0, 2 };
	switch (_type) {
	case LootType::Fishing:
		return FISHING_LOOT;
	case LootType::Mineshaft:
		return MINESHAFT_LOOT;
	case LootType::Farm:
		return FARM_LOOT;
	case LootType::Blacksmith:
		return BLACKSMITH_LOOT;
	default:
		return CAMP_LOOT;
	}
}

void FillChest(TileEntityChest& _chest, LootType _type, Java::Random& _rand) {
	static constexpr ItemId IRON_GEAR[] = { Items::Id::SWORD_IRON,      Items::Id::SHOVEL_IRON,
		                                    Items::Id::PICKAXE_IRON,    Items::Id::AXE_IRON,
		                                    Items::Id::HOE_IRON,        Items::Id::HELMET_IRON,
		                                    Items::Id::CHESTPLATE_IRON, Items::Id::LEGGINGS_IRON,
		                                    Items::Id::BOOTS_IRON };
	static constexpr ItemId DIAMOND_GEAR[] = { Items::Id::DIAMOND,          Items::Id::SWORD_DIAMOND,
		                                       Items::Id::SHOVEL_DIAMOND,   Items::Id::PICKAXE_DIAMOND,
		                                       Items::Id::AXE_DIAMOND,      Items::Id::HOE_DIAMOND,
		                                       Items::Id::HELMET_DIAMOND,   Items::Id::CHESTPLATE_DIAMOND,
		                                       Items::Id::LEGGINGS_DIAMOND, Items::Id::BOOTS_DIAMOND };

	// Everything gets its own slot, so nothing is ever overwritten. There are far fewer stacks than slots
	auto addStack = [&](ItemId _id, int32_t _count) {
		constexpr int32_t CHEST_SLOTS = 27;
		int32_t slot = _rand.NextInt(CHEST_SLOTS);
		while (_chest.inventory.GetStackInSlot(slot))
			slot = (slot + 1) % CHEST_SLOTS;
		ItemStack stack{ .id = _id, .count = ItemAmount(_count) };
		_chest.inventory.SetInventorySlotContents(slot, &stack);
	};
	auto addEntry = [&](const LootEntry& _entry) {
		const int32_t count = _entry.minCount + _rand.NextInt(_entry.maxCount - _entry.minCount + 1);
		// Food, tools and boats don't stack in Beta
		const int32_t maxStack = Items::GetMaxStack(_entry.id);
		for (int32_t left = count; left > 0; left -= maxStack)
			addStack(_entry.id, std::min(left, maxStack));
	};
	auto addGear = [&](std::span<const ItemId> _gear, int32_t _chance) {
		if (_rand.NextInt(100) < _chance)
			addStack(_gear[size_t(_rand.NextInt(int32_t(_gear.size())))], 1);
	};

	const LootTable& loot = GetLootTable(_type);
	for (const LootEntry& entry : loot.guaranteed)
		addEntry(entry);
	const int32_t stacks = loot.random.empty() ? 0 : 3 + _rand.NextInt(4);
	for (int32_t i = 0; i < stacks; ++i)
		addEntry(loot.random[size_t(_rand.NextInt(int32_t(loot.random.size())))]);
	addGear(IRON_GEAR, loot.ironChance);
	addGear(DIAMOND_GEAR, loot.diamondChance);
	for (const LootChance& entry : loot.chances)
		addGear({ &entry.id, 1 }, entry.chance);
}

void PlaceSymbol(WorldWrapper& _world, Int3 _pos, char _symbol, LootType _loot, Java::Random& _rand) {
	switch (_symbol) {
	case '.':
		return _world.SetBlock(_pos, BLOCK_AIR);
	case 'P':
		return _world.SetBlock(_pos, BLOCK_PLANKS);
	case 'C':
		return _world.SetBlock(_pos, BLOCK_COBBLESTONE);
	case 'L':
		return _world.SetBlock(_pos, BLOCK_LOG);
	case 'G':
		return _world.SetBlock(_pos, BLOCK_GLASS);
	case 'F':
		return _world.SetBlock(_pos, BLOCK_FENCE);
	case 'M':
		return _world.SetBlock(_pos, BLOCK_WOOL);
	case 'T':
		return _world.SetBlock(_pos, BLOCK_CRAFTING_TABLE);
	case 'x':
		return _world.SetBlock(_pos, BLOCK_COBWEB);
	case 's':
		return _world.SetBlock(_pos, BLOCK_SLAB, SLAB_COBBLESTONE);
	case '-':
		return _world.SetBlock(_pos, BLOCK_DOUBLE_SLAB);
	case '~':
		return _world.SetBlock(_pos, BLOCK_LAVA_STILL);
	case 'W':
		return _world.SetBlock(_pos, BLOCK_WATER_STILL);
	case 'f':
		return _world.SetBlock(_pos, BLOCK_FARMLAND, 7);
	case 'w':
		return _world.SetBlock(_pos, BLOCK_CROP_WHEAT, uint8_t(_rand.NextInt(MAX_CROP_SIZE + 1)));
	case '^': // Stairs going up towards the south
		return _world.SetBlock(_pos, BLOCK_STAIRS_WOOD, 2);
	case 'v': // Stairs going up towards the north
		return _world.SetBlock(_pos, BLOCK_STAIRS_WOOD, 3);
	case '1': // Torch to the east of a post
		return _world.SetBlock(_pos, BLOCK_TORCH, 1);
	case '2': // Torch to the west of a post
		return _world.SetBlock(_pos, BLOCK_TORCH, 2);
	case '3': // Torch on the inside of a north wall
		return _world.SetBlock(_pos, BLOCK_TORCH, 3);
	case '5':
		return _world.SetBlock(_pos, BLOCK_TORCH, TORCH_ON_FLOOR);
	case 'D':
		return _world.SetBlock(_pos, BLOCK_DOOR_WOOD, 1);
	case 'U':
		return _world.SetBlock(_pos, BLOCK_DOOR_WOOD, 1 | 8);
	case 'd': // Door on a south wall
		return _world.SetBlock(_pos, BLOCK_DOOR_WOOD, 3);
	case 'u':
		return _world.SetBlock(_pos, BLOCK_DOOR_WOOD, 3 | 8);
	case 'g':
		return _world.SetBlock(_pos, BLOCK_GRAVEL);
	case 'R':
		return _world.SetBlock(_pos, BLOCK_NETHERRACK);
	case 'b': // Foot of a bed, with its head to the south
		return _world.SetBlock(_pos, BLOCK_BED, 0);
	case 'B':
		return _world.SetBlock(_pos, BLOCK_BED, 8);
	case 'N': // Furnace facing west
		_world.SetBlock(_pos, BLOCK_FURNACE, 4);
		return _world.CreateTileEntity(std::make_shared<TileEntityFurnace>(_pos));
	case 'S': { // Furnace facing south, with some coal left in it
		constexpr int32_t FUEL_SLOT = 1;
		constexpr int32_t MAX_COAL = 5;
		_world.SetBlock(_pos, BLOCK_FURNACE, 3);
		auto furnace = std::make_shared<TileEntityFurnace>(_pos);
		ItemStack coal{ .id = Items::Id::COAL, .count = ItemAmount(1 + _rand.NextInt(MAX_COAL)) };
		furnace->inventory.SetInventorySlotContents(FUEL_SLOT, &coal);
		return _world.CreateTileEntity(std::move(furnace));
	}
	case 'H': {
		_world.SetBlock(_pos, BLOCK_CHEST);
		auto chest = std::make_shared<TileEntityChest>(_pos);
		FillChest(*chest, _loot, _rand);
		return _world.CreateTileEntity(std::move(chest));
	}
	default:
		return;
	}
}

bool IsGround(BlockType _block) {
	switch (_block) {
	case BLOCK_GRASS:
	case BLOCK_DIRT:
	case BLOCK_STONE:
	case BLOCK_SAND:
	case BLOCK_SANDSTONE:
	case BLOCK_GRAVEL:
	case BLOCK_CLAY:
		return true;
	default:
		return false;
	}
}

// Returns the Y of the ground, or -1 if it's covered by a liquid or something artificial
int32_t FindGround(WorldWrapper& _world, Int2 _pos) {
	for (int32_t y = CHUNK_HEIGHT - 1; y > 0; --y) {
		const BlockType block = _world.GetBlockId({ _pos.x, y, _pos.z });
		if (IsGround(block))
			return y;
		switch (block) {
		case BLOCK_WATER_FLOWING:
		case BLOCK_WATER_STILL:
		case BLOCK_LAVA_FLOWING:
		case BLOCK_LAVA_STILL:
		case BLOCK_ICE:
		case BLOCK_BRICKS:
			return -1;
		default:
			break;
		}
	}
	return -1;
}

// Raises or lowers the ground of a column to _y, and clears everything above it
void LevelColumn(WorldWrapper& _world, Int2 _pos, int32_t _y, int32_t _clearance) {
	const int32_t ground = FindGround(_world, _pos);
	const BlockType surface = ground >= 0 ? _world.GetBlockId({ _pos.x, ground, _pos.z }) : BLOCK_GRASS;
	for (int32_t y = std::max(ground, _y + _clearance); y > _y; --y) {
		if (_world.GetBlockId({ _pos.x, y, _pos.z }) != BLOCK_AIR)
			_world.SetBlock({ _pos.x, y, _pos.z }, BLOCK_AIR);
	}
	_world.SetBlock({ _pos.x, _y, _pos.z }, surface);
	for (int32_t y = _y - 1; y > 0 && !IsGround(_world.GetBlockId({ _pos.x, y, _pos.z })); --y)
		_world.SetBlock({ _pos.x, y, _pos.z }, BLOCK_DIRT);
}

// Levels the ground for a blueprint and builds it. _pos is the north-west corner of its floor
void Build(WorldWrapper& _world, const Blueprint& _blueprint, Int3 _pos, LootType _loot, Java::Random& _rand) {
	constexpr int32_t MARGIN = 1;
	const int32_t height = int32_t(_blueprint.layers.size());
	const int32_t depth = int32_t(_blueprint.layers[0].size());
	const int32_t width = int32_t(_blueprint.layers[0][0].size());
	for (int32_t x = -MARGIN; x < width + MARGIN; ++x) {
		for (int32_t z = -MARGIN; z < depth + MARGIN; ++z)
			LevelColumn(_world, { _pos.x + x, _pos.z + z }, _pos.y, height);
	}
	for (int32_t y = 0; y < height; ++y) {
		const Layer& layer = _blueprint.layers[size_t(y)];
		for (int32_t z = 0; z < int32_t(layer.size()); ++z) {
			for (int32_t x = 0; x < int32_t(layer[size_t(z)].size()); ++x)
				PlaceSymbol(_world, { _pos.x + x, _pos.y + y, _pos.z + z }, layer[size_t(z)][size_t(x)], _loot, _rand);
		}
	}
	if (_blueprint.doorX < 0 || !_blueprint.hasDoorTorches)
		return;
	// Torches on the outside, to both sides of the door
	for (const int32_t side : { -1, 1 })
		_world.SetBlock({ _pos.x + _blueprint.doorX + side, _pos.y + 2, _pos.z - 1 }, BLOCK_TORCH, 4);
}

// Returns the Y at which the blueprint can be built, if the ground is dry and flat enough
std::optional<int32_t> FindFloor(WorldWrapper& _world, const Blueprint& _blueprint, Int2 _pos, int32_t _maxSlope) {
	const Layer& floor = _blueprint.layers[0];
	std::vector<int32_t> heights;
	for (int32_t z = 0; z < int32_t(floor.size()); ++z) {
		for (int32_t x = 0; x < int32_t(floor[0].size()); ++x) {
			heights.push_back(FindGround(_world, { _pos.x + x, _pos.z + z }));
			if (heights.back() < 0)
				return std::nullopt;
		}
	}
	std::sort(heights.begin(), heights.end());
	if (heights.empty() || heights.back() - heights.front() > _maxSlope)
		return std::nullopt;
	return heights[heights.size() / 2];
}

// Digs a 2x2 hole with a ladder and torches, from _top down to the maximum depth or bedrock
void DigMineshaft(WorldWrapper& _world, Int3 _top) {
	constexpr int32_t WIDTH = 2;
	constexpr int32_t TORCH_INTERVAL = 5;
	const auto isBedrock = [&](int32_t _y) {
		for (int32_t x = 0; x < WIDTH; ++x) {
			for (int32_t z = 0; z < WIDTH; ++z) {
				if (_world.GetBlockId({ _top.x + x, _y, _top.z + z }) == BLOCK_BEDROCK)
					return true;
			}
		}
		return false;
	};
	int32_t bottom = _top.y;
	while (bottom > 1 && _top.y - bottom + 1 < MINESHAFT_MAX_DEPTH && !isBedrock(bottom - 1))
		--bottom;

	// The walls and the floor are lined, because the hole can go through caves, water and lava
	for (int32_t y = bottom - 1; y <= _top.y; ++y) {
		for (int32_t x = -1; x <= WIDTH; ++x) {
			for (int32_t z = -1; z <= WIDTH; ++z) {
				const Int3 pos{ _top.x + x, y, _top.z + z };
				const bool isInside = x >= 0 && x < WIDTH && z >= 0 && z < WIDTH;
				if (isInside && y >= bottom)
					_world.SetBlock(pos, BLOCK_AIR);
				else if (_world.GetBlockId(pos) != BLOCK_BEDROCK)
					_world.SetBlock(pos, BLOCK_COBBLESTONE);
			}
		}
	}
	for (int32_t y = bottom; y <= _top.y; ++y) {
		_world.SetBlock({ _top.x, y, _top.z }, BLOCK_LADDER, 3);
		// On the wall opposite of the ladder
		if ((y - bottom) % TORCH_INTERVAL == 1 && y < _top.y)
			_world.SetBlock({ _top.x + 1, y, _top.z + 1 }, BLOCK_TORCH, 4);
	}
}

void BuildMineshaft(WorldWrapper& _world, Int3 _pos, Java::Random& _rand) {
	constexpr int32_t HOLE_OFFSET = 2;
	Build(_world, PITHEAD, _pos, LootType::Mineshaft, _rand);
	DigMineshaft(_world, { _pos.x + HOLE_OFFSET, _pos.y, _pos.z + HOLE_OFFSET });
}

void PlaceGravel(WorldWrapper& _world, Int2 _pos) {
	const int32_t y = FindGround(_world, _pos);
	if (y < 0)
		return;
	_world.SetBlock({ _pos.x, y, _pos.z }, BLOCK_GRAVEL);
	// Gravel falls, so it can't be left hanging over a cave
	if (!IsGround(_world.GetBlockId({ _pos.x, y - 1, _pos.z })))
		_world.SetBlock({ _pos.x, y - 1, _pos.z }, BLOCK_COBBLESTONE);
	if (_world.GetBlockId({ _pos.x, y + 1, _pos.z }) != BLOCK_AIR)
		_world.SetBlock({ _pos.x, y + 1, _pos.z }, BLOCK_AIR);
}

void PlaceTorch(WorldWrapper& _world, Int2 _pos) {
	const int32_t y = FindGround(_world, _pos);
	if (y >= 0)
		_world.SetBlock({ _pos.x, y + 1, _pos.z }, BLOCK_TORCH, TORCH_ON_FLOOR);
}

void PlaceLamp(WorldWrapper& _world, Int2 _pos) {
	constexpr int32_t POST_HEIGHT = 3;
	const int32_t ground = FindGround(_world, _pos);
	if (ground < 0)
		return;
	for (int32_t y = 1; y <= POST_HEIGHT; ++y)
		_world.SetBlock({ _pos.x, ground + y, _pos.z }, BLOCK_FENCE);
	const int32_t top = ground + POST_HEIGHT + 1;
	_world.SetBlock({ _pos.x, top, _pos.z }, BLOCK_WOOL, WOOL_BLACK);
	_world.SetBlock({ _pos.x + 1, top, _pos.z }, BLOCK_TORCH, 1);
	_world.SetBlock({ _pos.x - 1, top, _pos.z }, BLOCK_TORCH, 2);
	_world.SetBlock({ _pos.x, top, _pos.z + 1 }, BLOCK_TORCH, 3);
	_world.SetBlock({ _pos.x, top, _pos.z - 1 }, BLOCK_TORCH, 4);
}

VillagePlot PickVillagePlot(Java::Random& _rand) {
	struct PlotChance {
		VillagePlot plot;
		int32_t chance; // In percent
	};
	static constexpr PlotChance CHANCES[] = {
		{ VillagePlot::Cabin, 33 },      { VillagePlot::Cottage, 29 }, { VillagePlot::Farm, 14 },
		{ VillagePlot::Blacksmith, 10 }, { VillagePlot::Plaza, 6 },
	};
	int32_t roll = _rand.NextInt(100);
	for (const PlotChance& entry : CHANCES) {
		if (roll < entry.chance)
			return entry.plot;
		roll -= entry.chance;
	}
	return VillagePlot::Empty;
}

int32_t FloorDiv(int32_t _value, int32_t _divisor) {
	return (_value >= 0 ? _value : _value - _divisor + 1) / _divisor;
}
} // namespace

StructureGenerator::StructureGenerator(int64_t _seed, HeightSampler _sampleHeights)
    : seed(_seed), sampleHeights(std::move(_sampleHeights)) {}

Java::Random StructureGenerator::GetRandom(Int2 _pos, int64_t _salt) const {
	// Use unsigned arithmetic to avoid overflow UB
	const uint64_t mixed = uint64_t(int64_t(_pos.x)) * 341873128712ULL + uint64_t(int64_t(_pos.z)) * 132897987541ULL +
	                       uint64_t(seed) + uint64_t(_salt);
	return Java::Random(int64_t(mixed));
}

// ---- Pyramids ----

Int2 StructureGenerator::GetPyramidCenter(Int2 _region) const {
	Java::Random random = GetRandom(_region, SALT_PYRAMID);
	const int32_t x = _region.x * PYRAMID_REGION_SIZE + CHUNK_HEIGHT + random.NextInt(512);
	const int32_t z = _region.z * PYRAMID_REGION_SIZE + CHUNK_HEIGHT + random.NextInt(512);
	return { x, z };
}

bool StructureGenerator::IsNearPyramid(Int2 _pos, int32_t _distance) const {
	const Int2 center = GetPyramidCenter(
	    { FloorDiv(_pos.x, PYRAMID_REGION_SIZE), FloorDiv(_pos.z, PYRAMID_REGION_SIZE) });
	return std::max(std::abs(_pos.x - center.x), std::abs(_pos.z - center.z)) < PYRAMID_HEIGHT + _distance;
}

// The shape comes from Infdev 20100227. Unlike there, the position depends on the world seed
void StructureGenerator::GeneratePyramid(Chunk& _chunk) const {
	const Int2 origin{ _chunk.cpos.x * CHUNK_WIDTH, _chunk.cpos.z * CHUNK_WIDTH };
	if (!IsNearPyramid(origin, CHUNK_WIDTH))
		return;
	const Int2 center = GetPyramidCenter(
	    { FloorDiv(origin.x, PYRAMID_REGION_SIZE), FloorDiv(origin.z, PYRAMID_REGION_SIZE) });
	for (int32_t x = 0; x < CHUNK_WIDTH; ++x) {
		for (int32_t z = 0; z < CHUNK_WIDTH; ++z) {
			const int32_t distance = std::max(std::abs(origin.x + x - center.x), std::abs(origin.z + z - center.z));
			for (int32_t y = PYRAMID_HEIGHT - distance; y > 0; --y) {
				const UInt8_3 pos{ uint8_t(x), uint8_t(y), uint8_t(z) };
				const BlockType block = _chunk.GetBlock(pos);
				if (block == BLOCK_AIR || block == BLOCK_WATER_STILL || block == BLOCK_ICE)
					_chunk.SetBlockRaw(pos, BLOCK_BRICKS);
			}
		}
	}
}

// ---- Villages ----

// Checks every plot at the village's position, and assigns the buildings if there's enough space
bool StructureGenerator::PlanVillage(Village& _village, Java::Random& _rand) {
	auto checkPlot = [&](size_t _index) {
		const Int2 cpos{ _village.origin.x + int32_t(_index) % Village::SIZE,
			             _village.origin.z + int32_t(_index) / Village::SIZE };
		SurfaceHeights heights = sampleHeights(cpos);
		std::sort(heights.begin(), heights.end());
		_village.floorHeights[_index] = heights[heights.size() / 2];
		// Ignore the most extreme columns, those get leveled anyway
		constexpr size_t OUTLIERS = CHUNK_AREA / 16;
		const int32_t lowest = heights[OUTLIERS];
		const int32_t highest = heights[heights.size() - 1 - OUTLIERS];
		const bool isUsable = lowest >= WATER_LEVEL && highest - lowest <= VILLAGE_MAX_SLOPE;
		_village.plots[_index] = isUsable ? VillagePlot::Empty : VillagePlot::None;
		return isUsable;
	};

	// Sampling is slow, so give up on most bad positions after a single plot
	constexpr size_t CENTER_PLOT = size_t(Village::SIZE + 1);
	if (!checkPlot(CENTER_PLOT))
		return false;

	std::vector<size_t> usable;
	for (size_t i = 0; i < _village.plots.size(); ++i) {
		if (i == CENTER_PLOT || checkPlot(i))
			usable.push_back(i);
		// Bail out once there can't be enough plots anymore
		if (usable.size() + (_village.plots.size() - i - 1) < VILLAGE_MIN_PLOTS)
			return false;
	}

	for (const size_t i : usable)
		_village.plots[i] = PickVillagePlot(_rand);
	if (_rand.NextInt(100) < VILLAGE_MINESHAFT_CHANCE)
		_village.plots[usable[size_t(_rand.NextInt(int32_t(usable.size())))]] = VillagePlot::Mineshaft;
	return true;
}

const Village& StructureGenerator::GetVillage(Int2 _region) {
	const auto [it, isNew] = villages.try_emplace(_region);
	Village& village = it->second;
	if (!isNew)
		return village;

	Java::Random random = GetRandom(_region, SALT_VILLAGE);
	constexpr int32_t RANGE = VILLAGE_REGION_SIZE - Village::SIZE;
	for (int32_t attempt = 0; attempt < VILLAGE_ATTEMPTS && !village.exists; ++attempt) {
		village.origin.x = _region.x * VILLAGE_REGION_SIZE + random.NextInt(RANGE);
		village.origin.z = _region.z * VILLAGE_REGION_SIZE + random.NextInt(RANGE);
		const Int2 center{ (village.origin.x + Village::SIZE / 2) * CHUNK_WIDTH,
			               (village.origin.z + Village::SIZE / 2) * CHUNK_WIDTH };
		if (!IsNearPyramid(center, Village::SIZE * CHUNK_WIDTH))
			village.exists = PlanVillage(village, random);
	}
	return village;
}

// Returns the village that this chunk belongs to, or nullptr
const Village* StructureGenerator::FindVillage(Int2 _cpos) {
	const Int2 region{ FloorDiv(_cpos.x, VILLAGE_REGION_SIZE), FloorDiv(_cpos.z, VILLAGE_REGION_SIZE) };
	const Village& village = GetVillage(region);
	if (!village.exists || _cpos.x < village.origin.x || _cpos.z < village.origin.z ||
	    _cpos.x >= village.origin.x + Village::SIZE || _cpos.z >= village.origin.z + Village::SIZE)
		return nullptr;
	return &village;
}

// Whether there are less than VILLAGE_DISTANCE blocks between a chunk and any village
bool StructureGenerator::IsNearVillage(Int2 _cpos) {
	// Blocks between a chunk and a square area of chunks
	const auto isClose = [&](Int2 _origin, int32_t _size) {
		const auto getGap = [&](int32_t _chunk, int32_t _start) {
			return std::max({ 0, _start - _chunk - 1, _chunk - _start - _size }) * CHUNK_WIDTH;
		};
		const int32_t x = getGap(_cpos.x, _origin.x);
		const int32_t z = getGap(_cpos.z, _origin.z);
		return x * x + z * z < VILLAGE_DISTANCE * VILLAGE_DISTANCE;
	};
	const Int2 region{ FloorDiv(_cpos.x, VILLAGE_REGION_SIZE), FloorDiv(_cpos.z, VILLAGE_REGION_SIZE) };
	for (int32_t x = region.x - 1; x <= region.x + 1; ++x) {
		for (int32_t z = region.z - 1; z <= region.z + 1; ++z) {
			// Planning a village is slow, so skip regions that are too far away anyway
			if (!isClose({ x * VILLAGE_REGION_SIZE, z * VILLAGE_REGION_SIZE }, VILLAGE_REGION_SIZE))
				continue;
			const Village& village = GetVillage({ x, z });
			if (village.exists && isClose(village.origin, Village::SIZE))
				return true;
		}
	}
	return false;
}

void StructureGenerator::PopulateVillage(const Village& _village, Int2 _cpos, WorldWrapper& _world) {
	constexpr int32_t ROAD_WIDTH = 2;
	constexpr int32_t ROAD_CLEARANCE = 3;
	constexpr int32_t BUILDING_Z = 5;
	const size_t index = _village.GetPlotIndex(_cpos);
	const VillagePlot plot = _village.plots[index];
	if (plot == VillagePlot::None)
		return;

	const Int2 origin{ _cpos.x * CHUNK_WIDTH, _cpos.z * CHUNK_WIDTH };
	const int32_t floorY = _village.floorHeights[index];
	Java::Random random = GetRandom(_cpos, SALT_PLOT);

	const Blueprint* blueprint = nullptr;
	int32_t buildingX = 5;
	LootType loot = LootType::Farm;
	switch (plot) {
	case VillagePlot::Blacksmith:
		blueprint = &BLACKSMITH;
		buildingX = 4;
		loot = LootType::Blacksmith;
		break;
	case VillagePlot::Farm:
		blueprint = &FARM;
		buildingX = 2;
		break;
	case VillagePlot::Cabin:
		blueprint = &CABIN;
		break;
	case VillagePlot::Cottage:
		blueprint = &COTTAGE;
		break;
	case VillagePlot::Mineshaft:
		blueprint = &PITHEAD;
		break;
	default:
		break;
	}

	if (plot == VillagePlot::Mineshaft) {
		BuildMineshaft(_world, { origin.x + buildingX, floorY, origin.z + BUILDING_Z }, random);
	} else if (blueprint) {
		Build(_world, *blueprint, { origin.x + buildingX, floorY, origin.z + BUILDING_Z }, loot, random);
	}

	// Every plot has a road on its north and west side, which together form a grid
	std::vector<Int3> road;
	for (int32_t along = 0; along < CHUNK_WIDTH; ++along) {
		for (int32_t across = 0; across < ROAD_WIDTH; ++across) {
			road.push_back({ origin.x + along, 0, origin.z + across });
			if (along >= ROAD_WIDTH)
				road.push_back({ origin.x + across, 0, origin.z + along });
		}
	}
	for (Int3& cell : road)
		cell.y = FindGround(_world, { cell.x, cell.z });
	std::erase_if(road, [](const Int3& _cell) { return _cell.y < 0; });

	// Cut into steep slopes, so that there's never a step that's too high to jump
	std::vector<Int3> smoothRoad = road;
	for (Int3& cell : smoothRoad) {
		for (const Int3& other : road)
			cell.y = std::min(cell.y, other.y + std::abs(cell.x - other.x) + std::abs(cell.z - other.z));
		LevelColumn(_world, { cell.x, cell.z }, cell.y, ROAD_CLEARANCE);
		PlaceGravel(_world, { cell.x, cell.z });
	}

	if (blueprint) {
		// Path from the road to the door, which always ends up at the height of the floor
		const int32_t pathX = origin.x + buildingX + blueprint->doorX;
		const int32_t roadY = FindGround(_world, { pathX, origin.z + ROAD_WIDTH - 1 });
		int32_t y = floorY;
		for (int32_t z = origin.z + BUILDING_Z - 1; z >= origin.z + ROAD_WIDTH; --z) {
			if (roadY >= 0 && z < origin.z + BUILDING_Z - 1)
				y += std::clamp(roadY - y, -1, 1);
			LevelColumn(_world, { pathX, z }, y, ROAD_CLEARANCE);
			PlaceGravel(_world, { pathX, z });
		}
	}

	if (plot == VillagePlot::Plaza) {
		for (int32_t x = 4; x <= 12; ++x) {
			for (int32_t z = 4; z <= 12; ++z)
				PlaceGravel(_world, { origin.x + x, origin.z + z });
		}
		PlaceLamp(_world, { origin.x + 8, origin.z + 8 });
		for (const int32_t x : { 4, 12 }) {
			for (const int32_t z : { 4, 12 })
				PlaceTorch(_world, { origin.x + x, origin.z + z });
		}
	}

	PlaceLamp(_world, { origin.x + ROAD_WIDTH, origin.z + ROAD_WIDTH });
	PlaceTorch(_world, { origin.x + 11, origin.z + ROAD_WIDTH });
	// Farms reach up to the road here
	if (plot != VillagePlot::Farm)
		PlaceTorch(_world, { origin.x + ROAD_WIDTH, origin.z + 11 });
}

// ---- Camps ----

// Whether the ground is dry and flat enough, and no village is close
bool StructureGenerator::IsCampSite(Int2 _cpos) {
	const Int2 center{ _cpos.x * CHUNK_WIDTH + CHUNK_WIDTH / 2, _cpos.z * CHUNK_WIDTH + CHUNK_WIDTH / 2 };
	if (IsNearPyramid(center, CHUNK_WIDTH) || IsNearVillage(_cpos))
		return false;
	const SurfaceHeights heights = sampleHeights(_cpos);
	const int32_t width = int32_t(CAMP.layers[0][0].size());
	const int32_t depth = int32_t(CAMP.layers[0].size());
	int32_t lowest = CHUNK_HEIGHT;
	int32_t highest = 0;
	for (int32_t x = CAMP_OFFSET; x < CAMP_OFFSET + width; ++x) {
		for (int32_t z = CAMP_OFFSET; z < CAMP_OFFSET + depth; ++z) {
			const int32_t height = heights[size_t(x * CHUNK_WIDTH + z)];
			lowest = std::min(lowest, height);
			highest = std::max(highest, height);
		}
	}
	return lowest >= WATER_LEVEL - 1 && highest - lowest <= CAMP_MAX_SLOPE;
}

bool StructureGenerator::HasCamp(Int2 _cpos) {
	const Int2 region{ FloorDiv(_cpos.x, CAMP_REGION_SIZE), FloorDiv(_cpos.z, CAMP_REGION_SIZE) };
	const auto [it, isNew] = camps.try_emplace(region);
	std::optional<Int2>& camp = it->second;
	if (isNew) {
		Java::Random random = GetRandom(region, SALT_CAMP);
		constexpr int32_t RANGE = CAMP_REGION_SIZE - CAMP_REGION_MARGIN;
		for (int32_t attempt = 0; attempt < CAMP_ATTEMPTS && !camp; ++attempt) {
			const int32_t x = region.x * CAMP_REGION_SIZE + random.NextInt(RANGE);
			const int32_t z = region.z * CAMP_REGION_SIZE + random.NextInt(RANGE);
			if (IsCampSite({ x, z }))
				camp = Int2{ x, z };
		}
	}
	return camp && camp->x == _cpos.x && camp->z == _cpos.z;
}

void StructureGenerator::PopulateCamp(Int2 _cpos, WorldWrapper& _world) {
	const Int2 origin{ _cpos.x * CHUNK_WIDTH + CAMP_OFFSET, _cpos.z * CHUNK_WIDTH + CAMP_OFFSET };
	// The slope was already checked by IsCampSite. If a cave opened up since then, it gets filled
	const std::optional<int32_t> floorY = FindFloor(_world, CAMP, origin, CHUNK_HEIGHT);
	if (!floorY)
		return;
	Java::Random random = GetRandom(_cpos, SALT_PLOT);
	Build(_world, CAMP, { origin.x, *floorY, origin.z }, LootType::Camp, random);
}

// ---- Mineshafts ----

bool StructureGenerator::HasMineshaft(Int2 _cpos) {
	return GetRandom(_cpos, SALT_MINESHAFT).NextInt(MINESHAFT_RARITY) == 0 && !FindVillage(_cpos) && !HasCamp(_cpos) &&
	       !GetFishery(_cpos);
}

void StructureGenerator::PopulateMineshaft(Int2 _cpos, WorldWrapper& _world) {
	constexpr int32_t OFFSET = 5;
	const Int2 origin{ _cpos.x * CHUNK_WIDTH + OFFSET, _cpos.z * CHUNK_WIDTH + OFFSET };
	const std::optional<int32_t> floorY = FindFloor(_world, PITHEAD, origin, MINESHAFT_MAX_SLOPE);
	if (!floorY)
		return;
	Java::Random random = GetRandom(_cpos, SALT_PLOT);
	BuildMineshaft(_world, { origin.x, *floorY, origin.z }, random);
}

// Whether dungeons have to stay away from this block column, because they'd cut through a mineshaft
bool StructureGenerator::IsNearMineshaft(Int2 _pos, int32_t _margin) {
	for (const int32_t x : { _pos.x - _margin, _pos.x + _margin }) {
		for (const int32_t z : { _pos.z - _margin, _pos.z + _margin }) {
			const Int2 cpos{ x >> 4, z >> 4 };
			if (const Village* village = FindVillage(cpos)) {
				if (village->GetPlot(cpos) == VillagePlot::Mineshaft)
					return true;
			} else if (HasMineshaft(cpos)) {
				return true;
			}
		}
	}
	return false;
}

// ---- Fisherman's rests ----

// Looks for a coast with enough open water to the south of it. Returns the position of the hut, relative to the chunk
std::optional<Int2> StructureGenerator::FindFisherySite(Int2 _cpos) {
	const Int2 center{ _cpos.x * CHUNK_WIDTH + CHUNK_WIDTH / 2, _cpos.z * CHUNK_WIDTH + CHUNK_WIDTH / 2 };
	// The dock can reach into the next chunk
	if (IsNearPyramid(center, CHUNK_WIDTH * 2) || IsNearVillage(_cpos) || IsNearVillage({ _cpos.x, _cpos.z + 1 }))
		return std::nullopt;

	const auto isWet = [](uint8_t _height) {
		return _height < WATER_LEVEL - 1;
	};
	const SurfaceHeights land = sampleHeights(_cpos);
	const auto wetColumns = std::count_if(land.begin(), land.end(), isWet);
	if (wetColumns == 0 || wetColumns == CHUNK_AREA)
		return std::nullopt;

	// A pond isn't enough
	constexpr int32_t MIN_WATER_PERCENTAGE = 80;
	const SurfaceHeights shore = sampleHeights({ _cpos.x, _cpos.z + 1 });
	auto openWater = std::count_if(shore.begin(), shore.end(), isWet);
	if (openWater * 2 < CHUNK_AREA)
		return std::nullopt;
	for (const int32_t x : { -1, 0, 1 }) {
		const SurfaceHeights water = sampleHeights({ _cpos.x + x, _cpos.z + 2 });
		openWater += std::count_if(water.begin(), water.end(), isWet);
	}
	if (openWater * 100 < CHUNK_AREA * 4 * MIN_WATER_PERCENTAGE)
		return std::nullopt;

	const auto getHeight = [&](int32_t _x, int32_t _z) {
		return _z < CHUNK_WIDTH ? land[size_t(_x * CHUNK_WIDTH + _z)]
		                        : shore[size_t(_x * CHUNK_WIDTH + _z - CHUNK_WIDTH)];
	};
	const auto fits = [&](Int2 _hut) {
		constexpr int32_t MAX_GROUND = WATER_LEVEL + 4;
		constexpr int32_t MAX_WET_COLUMNS = 12;
		int32_t wet = 0;
		for (int32_t x = -1; x <= HUT_WIDTH; ++x) {
			for (int32_t z = -1; z <= HUT_DEPTH; ++z) {
				const uint8_t height = getHeight(_hut.x + x, _hut.z + z);
				wet += isWet(height);
				if (height > MAX_GROUND || wet > MAX_WET_COLUMNS)
					return false;
			}
		}
		// The end of the dock, and the space next to it, have to be in the water
		for (int32_t x = 2; x <= HUT_WIDTH; ++x) {
			for (int32_t z = HUT_DEPTH + 3; z < HUT_DEPTH + DOCK_LENGTH; ++z) {
				if (!isWet(getHeight(_hut.x + x, _hut.z + z)))
					return false;
			}
		}
		return true;
	};
	// The hut and its surroundings have to stay within the chunk, only the dock can leave it
	for (int32_t z = 1; z < CHUNK_WIDTH - HUT_DEPTH; ++z) {
		for (int32_t x = 1; x < CHUNK_WIDTH - HUT_WIDTH; ++x) {
			if (fits({ x, z }))
				return Int2{ x, z };
		}
	}
	return std::nullopt;
}

std::optional<Int2> StructureGenerator::GetFishery(Int2 _cpos) {
	const Int2 region{ FloorDiv(_cpos.x, FISHERY_REGION_SIZE), FloorDiv(_cpos.z, FISHERY_REGION_SIZE) };
	const auto [it, isNew] = fisheries.try_emplace(region);
	std::optional<Fishery>& fishery = it->second;
	if (isNew) {
		Java::Random random = GetRandom(region, SALT_FISHERY);
		constexpr int32_t RANGE = FISHERY_REGION_SIZE - FISHERY_REGION_MARGIN;
		for (int32_t attempt = 0; attempt < FISHERY_ATTEMPTS && !fishery; ++attempt) {
			const int32_t x = region.x * FISHERY_REGION_SIZE + random.NextInt(RANGE);
			const int32_t z = region.z * FISHERY_REGION_SIZE + random.NextInt(RANGE);
			if (const std::optional<Int2> hut = FindFisherySite({ x, z }))
				fishery = Fishery{ { x, z }, *hut };
		}
	}
	if (!fishery || fishery->cpos.x != _cpos.x || fishery->cpos.z != _cpos.z)
		return std::nullopt;
	return fishery->hut;
}

void StructureGenerator::PopulateFishery(Int2 _cpos, Int2 _hut, WorldWrapper& _world) {
	constexpr int32_t DECK_Y = WATER_LEVEL; // Right above the water
	constexpr int32_t POST_INTERVAL = 4;
	const Int2 hut{ _cpos.x * CHUNK_WIDTH + _hut.x, _cpos.z * CHUNK_WIDTH + _hut.z };
	const int32_t dockX = hut.x + HUT_WIDTH / 2; // In front of the door
	const int32_t dockZ = hut.z + HUT_DEPTH;
	Java::Random random = GetRandom(_cpos, SALT_PLOT);
	Build(_world, FISHING_HUT, { hut.x, DECK_Y, hut.z }, LootType::Fishing, random);

	for (int32_t z = 0; z < DOCK_LENGTH; ++z) {
		for (int32_t side = -1; side <= 1; ++side) {
			const Int3 deck{ dockX + side, DECK_Y, dockZ + z };
			_world.SetBlock(deck, BLOCK_PLANKS);
			for (int32_t y = 1; y <= 4; ++y)
				_world.SetBlock({ deck.x, deck.y + y, deck.z }, BLOCK_AIR);
			if (side == 0 || z % POST_INTERVAL != POST_INTERVAL - 1)
				continue;
			for (int32_t y = deck.y - 1; y > 0 && !IsGround(_world.GetBlockId({ deck.x, y, deck.z })); --y)
				_world.SetBlock({ deck.x, y, deck.z }, BLOCK_LOG);
			if (z == DOCK_LENGTH - 1) {
				_world.SetBlock({ deck.x, deck.y + 1, deck.z }, BLOCK_FENCE);
				_world.SetBlock({ deck.x, deck.y + 2, deck.z }, BLOCK_TORCH, TORCH_ON_FLOOR);
			}
		}
	}
	// To both sides of the door
	for (const int32_t side : { -1, 1 })
		_world.SetBlock({ dockX + side, DECK_Y + 2, dockZ }, BLOCK_TORCH, 3);
}

void StructureGenerator::Populate(Int2 _cpos, WorldWrapper& _world) {
	if (const Village* village = FindVillage(_cpos))
		PopulateVillage(*village, _cpos, _world);
	else if (const auto hut = GetFishery(_cpos))
		PopulateFishery(_cpos, *hut, _world);
	else if (HasCamp(_cpos))
		PopulateCamp(_cpos, _world);
	else if (HasMineshaft(_cpos))
		PopulateMineshaft(_cpos, _world);
}

bool StructureGenerator::IsReserved(Int2 _pos, int32_t _margin) {
	for (const int32_t x : { _pos.x - _margin, _pos.x + _margin }) {
		for (const int32_t z : { _pos.z - _margin, _pos.z + _margin }) {
			const Int2 cpos{ x >> 4, z >> 4 };
			if (FindVillage(cpos) || HasCamp(cpos) || HasMineshaft(cpos) || GetFishery(cpos) ||
			    GetFishery({ cpos.x, cpos.z - 1 }))
				return true;
		}
	}
	return false;
}
