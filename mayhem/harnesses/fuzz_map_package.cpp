// Map package (.wz / .zip, as downloaded from game hosts): libzip-backed WzMapZipIO over the
// input bytes, MapPackage::loadPackage (level.json / .lev parsing), then loadMap and every getter.
#include "common_map.h"
#include <wzmaplib/map_package.h>
#include <ZipIOProvider.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	auto bytes = std::unique_ptr<std::vector<uint8_t>>(new std::vector<uint8_t>(data, data + size));
	auto zipIO = WzMapZipIO::openZipArchiveMemory(std::move(bytes));
	if (!zipIO) return 0;
	auto logger = std::make_shared<fuzz::SilentLogger>();
	auto pkg = WzMap::MapPackage::loadPackage("", logger, zipIO);
	if (!pkg) return 0;
	pkg->levelDetails();
	pkg->packageType();
	pkg->baseModificationTypes();
	pkg->isScriptGeneratedMap();
	auto map = pkg->loadMap(12345, logger);
	if (map) fuzz::exerciseMap(*map, logger.get());
	return 0;
}
