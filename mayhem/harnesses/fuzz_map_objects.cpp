// Map object / terrain files: the first input byte picks which file of a map folder the rest
// of the input is served as (struct/droid/feature in JSON or legacy BJO form, or ttypes.ttp);
// a lazily-loading WzMap::Map then parses it through its public getters.
#include "common_map.h"

static const char *kNames[] = {
	"struct.json", "struct.bjo", "droid.json", "dinit.bjo", "feature.json", "feat.bjo", "ttypes.ttp",
};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	if (size < 1) return -1;
	const char *name = kNames[data[0] % (sizeof(kNames) / sizeof(kNames[0]))];
	auto io = std::make_shared<fuzz::MemIO>();
	io->files[name].assign(data + 1, data + size);
	auto logger = std::make_shared<fuzz::SilentLogger>();
	// No game.js is served, so loadFromPath returns a lazily-loading Map.
	auto m = WzMap::Map::loadFromPath("", WzMap::MapType::SKIRMISH, 10, 0, logger, io);
	if (!m) return 0;
	m->mapStructures();
	m->mapDroids();
	m->mapFeatures();
	m->mapTerrainTypes();
	m->crcSumStructures(0);
	m->crcSumDroids(0);
	m->crcSumFeatures(0);
	WzMap::loadTerrainTypes("ttypes.ttp", *io, logger.get());
	return 0;
}
