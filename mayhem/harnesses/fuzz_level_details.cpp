// Map level descriptions: the first input byte picks the classic .lev syntax (map_levparse) or
// the newer level.json; WzMap::loadLevelDetails parses the rest of the input.
#include "mem_io.h"
#include <wzmaplib/map_package.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	if (size < 1) return -1;
	const char *name = (data[0] & 1) ? "level.json" : "map.xplayers.lev";
	fuzz::MemIO io;
	io.files[name].assign(data + 1, data + size);
	fuzz::SilentLogger log;
	std::string prior;
	auto d = WzMap::loadLevelDetails(name, io, &log, &prior);
	if (d) d->gamFilePath();
	return 0;
}
