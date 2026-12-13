#ifndef GENESISVK_TERRAIN_HEIGHT_H
#define GENESISVK_TERRAIN_HEIGHT_H

#ifdef __cplusplus
#include <cstdint>
#include <glm/common.hpp>
#include <glm/vec2.hpp>

using TerrainFloat2 = glm::vec2;
using TerrainInt2 = glm::ivec2;
using TerrainUInt = std::uint32_t;

#define GENESISVK_TERRAIN_INLINE inline

inline TerrainUInt terrainCellBits(int cell) {
	// Unsigned conversion preserves the 32-bit hash input for negative cells.
	return static_cast<TerrainUInt>(cell);
}

inline float terrainLerp(float a, float b, float t) {
	return a + t * (b - a);
}
#else
typedef float2 TerrainFloat2;
typedef int2 TerrainInt2;
typedef uint TerrainUInt;

#define GENESISVK_TERRAIN_INLINE

TerrainUInt terrainCellBits(int cell) {
	return asuint(cell);
}

float terrainLerp(float a, float b, float t) {
	return lerp(a, b, t);
}
#endif

GENESISVK_TERRAIN_INLINE float terrainGradientDot(TerrainInt2 cell, TerrainFloat2 offset) {
	// Hash the grid corner to select one of eight unit gradients.
	TerrainUInt hash = (terrainCellBits(cell.x) * 0x9e3779b9u) ^ (terrainCellBits(cell.y) * 0x85ebca6bu);
	hash ^= hash >> 16;
	hash *= 0x7feb352du;
	hash ^= hash >> 15;
	hash *= 0x846ca68bu;
	hash ^= hash >> 16;

	float x = (hash & 1u) != 0u ? -offset.x : offset.x;
	float y = (hash & 2u) != 0u ? -offset.y : offset.y;
	if ((hash & 4u) != 0u) {
		return (x + y) * 0.70710678f;
	}
	return (hash & 8u) != 0u ? x : y;
}

GENESISVK_TERRAIN_INLINE float terrainNoise(TerrainFloat2 position) {
	// Unqualified floor uses glm::floor in C++ and the built-in in Slang.
	TerrainInt2 cell = TerrainInt2(floor(position));
	TerrainFloat2 local = position - TerrainFloat2(cell);
	// Quintic weights keep the slope continuous across grid boundaries.
	TerrainFloat2 blend = local * local * local * (local * (local * 6.0f - 15.0f) + 10.0f);

	float bottomLeft = terrainGradientDot(cell, local);
	float bottomRight = terrainGradientDot(cell + TerrainInt2(1, 0), local - TerrainFloat2(1, 0));
	float topLeft = terrainGradientDot(cell + TerrainInt2(0, 1), local - TerrainFloat2(0, 1));
	float topRight = terrainGradientDot(cell + TerrainInt2(1, 1), local - TerrainFloat2(1, 1));
	return terrainLerp(terrainLerp(bottomLeft, bottomRight, blend.x),
		terrainLerp(topLeft, topRight, blend.x), blend.y);
}

GENESISVK_TERRAIN_INLINE float terrainHeight(TerrainFloat2 worldXY) {
	const float featureSize = 128.0f;
	const float heightScale = 24.0f;
	const int octaves = 5;
	TerrainFloat2 samplePosition = worldXY / featureSize;
	float height = 0.0f;
	float amplitude = 1.0f;
	float totalAmplitude = 0.0f;

	for (int octave = 0; octave < octaves; ++octave) {
		height += terrainNoise(samplePosition) * amplitude;
		totalAmplitude += amplitude;
		samplePosition *= 2.0f;
		amplitude *= 0.5f;
	}
	return heightScale * (height / totalAmplitude);
}

#undef GENESISVK_TERRAIN_INLINE
#endif
