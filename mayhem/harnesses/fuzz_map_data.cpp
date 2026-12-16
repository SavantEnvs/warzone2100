// game.map binary (map / tile / gateway data, all versions): WzMap::loadMapData, then the same
// data through Map (CRC + 2D preview).
#include "common_map.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	auto io = std::make_shared<fuzz::MemIO>();
	io->files["game.map"].assign(data, data + size);
	fuzz::SilentLogger log;
	auto md = WzMap::loadMapData("game.map", *io, &log);
	if (!md) return 0;
	md->crcSumMapTiles(0);
	auto logger = std::make_shared<fuzz::SilentLogger>();
	auto m = WzMap::Map::loadFromPath("", WzMap::MapType::SKIRMISH, 4, 0, logger, io);
	if (m) fuzz::exerciseMap(*m, logger.get());
	return 0;
}
