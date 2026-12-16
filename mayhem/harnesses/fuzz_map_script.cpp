// Script-generated maps: a map folder whose game.js is the input. Map::loadFromPath runs it on
// the bundled quickjs-wz interpreter and converts the script's output into map data.
#include "common_map.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	auto io = std::make_shared<fuzz::MemIO>();
	io->files["game.js"].assign(data, data + size);
	auto logger = std::make_shared<fuzz::SilentLogger>();
	auto m = WzMap::Map::loadFromPath("", WzMap::MapType::SKIRMISH, 4, 12345, logger, io);
	if (m) fuzz::exerciseMap(*m, logger.get());
	return 0;
}
