#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "noiselib.h"

int main(int argc, char **argv) {
	int numRuns = atoi(argv[1]);

	uint32_t texWidth = 128;
	uint32_t texHeight = 128;
	uint32_t texDepth = 128;

	uint32_t tilingPeriod = 8;

	uint64_t averageMs =
		runWithAvgMsMeasure(runValue3dTrilinear, texWidth, texHeight, texDepth,
							tilingPeriod, numRuns);

	printf("Average time for value noise with trilinear interpolation [%d x %d "
		   "x %d]: %ld ms\n",
		   texWidth, texHeight, texDepth, averageMs);

	return EXIT_SUCCESS;
}
