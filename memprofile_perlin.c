#include <stdint.h>
#include <stdlib.h>

#include "noiselib.h"

int main(int argc, char **argv) {
	int numRuns = atoi(argv[1]);

	uint32_t texWidth = 128;
	uint32_t texHeight = 128;
	uint32_t texDepth = 128;

	uint32_t tilingPeriod = 8;

	for (int i = 0; i < numRuns; i++) {
		runPerlin3d(texWidth, texHeight, texDepth, tilingPeriod);
	}

	return EXIT_SUCCESS;
}
