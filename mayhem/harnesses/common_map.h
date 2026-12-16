// Walk everything a loaded Map exposes, the way the game does after loading one.
#pragma once
#include "mem_io.h"
#include <wzmaplib/map_preview.h>
#include <wzmaplib/map_terrain_types.h>

namespace fuzz {
inline void exerciseMap(WzMap::Map &m, WzMap::LoggingProtocol *log) {
	auto data = m.mapData();
	m.mapStructures();
	m.mapDroids();
	m.mapFeatures();
	m.mapTerrainTypes();
	uint32_t crc = 0;
	crc = m.crcSumMapTiles(crc);
	crc = m.crcSumStructures(crc);
	crc = m.crcSumDroids(crc);
	crc = m.crcSumFeatures(crc);
	if (data) {
		WzMap::MapPreviewColorScheme scheme;
		scheme.tilesetColors = WzMap::TilesetColorScheme::TilesetArizona();
		scheme.hqColor = {255, 0, 255, 255};
		scheme.oilResourceColor = {255, 255, 0, 255};
		scheme.oilBarrelColor = {128, 192, 0, 255};
		scheme.playerColorProvider = std::unique_ptr<WzMap::MapPlayerColorProvider>(new WzMap::MapPlayerColorProvider());
		WzMap::generate2DMapPreview(m, scheme, WzMap::MapStatsConfiguration(), log);
	}
}
} // namespace fuzz
