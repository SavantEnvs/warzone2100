// VP9 bitstream helpers used on frames of WebM videos: superframe index split, keyframe and
// colour-config header parsing on each frame.
#include "lib/sequence/vp9_bitstream.h"
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	std::vector<WZVideoFrameSpan> frames;
	wzVp9SplitSuperframe(data, size, frames);
	for (auto &f : frames) {
		wzVp9FrameIsKeyframe(f.data, f.len);
		WZVp9ColorConfig cfg;
		wzVp9ReadColorConfig(f.data, f.len, cfg);
	}
	WZVp9ColorConfig cfg;
	wzVp9FrameIsKeyframe(data, size);
	wzVp9ReadColorConfig(data, size, cfg);
	return 0;
}
