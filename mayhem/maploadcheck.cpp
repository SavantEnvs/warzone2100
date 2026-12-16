// Known-answer check for wzmaplib: load each map folder named on the command line through the
// public API (StdIOProvider) and print its dimensions, object counts and CRCs; test.sh diffs the
// output against maploadcheck.golden.
#include <wzmaplib/map.h>
#include <wzmaplib/map_io.h>
#include <cstdio>

int main(int argc, char **argv) {
	int rc = 0;
	for (int i = 1; i < argc; i++) {
		auto m = WzMap::Map::loadFromPath(argv[i], WzMap::MapType::SKIRMISH, 10, 12345);
		auto d = m ? m->mapData() : nullptr;
		if (!d) { std::printf("%s: LOAD FAILED\n", argv[i]); rc = 1; continue; }
		auto s = m->mapStructures(); auto dr = m->mapDroids(); auto f = m->mapFeatures();
		const char *name = argv[i];
		for (const char *p = argv[i]; *p; p++) if (*p == '/' && p[1]) name = p + 1;
		std::printf("%s %ux%u tiles=%zu structs=%zu droids=%zu features=%zu crc=%08x\n", name,
			d->width, d->height, d->mMapTiles.size(), s ? s->size() : 0, dr ? dr->size() : 0, f ? f->size() : 0,
			m->crcSumFeatures(m->crcSumDroids(m->crcSumStructures(m->crcSumMapTiles(0)))));
	}
	return rc;
}
