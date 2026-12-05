#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#include "noiselib.h"

// Standard Permutationstabelle, die Perlin in seiner Implementierung verwendet.
// Kann ebenfalls für andere Noise-Algorithmen als Generator für
// Pseudozufälligkeit benutzt werden.
static uint32_t perm[512] = {
	151, 160, 137, 91,	90,	 15,  131, 13,	201, 95,  96,  53,	194, 233, 7,
	225, 140, 36,  103, 30,	 69,  142, 8,	99,	 37,  240, 21,	10,	 23,  190,
	6,	 148, 247, 120, 234, 75,  0,   26,	197, 62,  94,  252, 219, 203, 117,
	35,	 11,  32,  57,	177, 33,  88,  237, 149, 56,  87,  174, 20,	 125, 136,
	171, 168, 68,  175, 74,	 165, 71,  134, 139, 48,  27,  166, 77,	 146, 158,
	231, 83,  111, 229, 122, 60,  211, 133, 230, 220, 105, 92,	41,	 55,  46,
	245, 40,  244, 102, 143, 54,  65,  25,	63,	 161, 1,   216, 80,	 73,  209,
	76,	 132, 187, 208, 89,	 18,  169, 200, 196, 135, 130, 116, 188, 159, 86,
	164, 100, 109, 198, 173, 186, 3,   64,	52,	 217, 226, 250, 124, 123, 5,
	202, 38,  147, 118, 126, 255, 82,  85,	212, 207, 206, 59,	227, 47,  16,
	58,	 17,  182, 189, 28,	 42,  223, 183, 170, 213, 119, 248, 152, 2,	  44,
	154, 163, 70,  221, 153, 101, 155, 167, 43,	 172, 9,   129, 22,	 39,  253,
	19,	 98,  108, 110, 79,	 113, 224, 232, 178, 185, 112, 104, 218, 246, 97,
	228, 251, 34,  242, 193, 238, 210, 144, 12,	 191, 179, 162, 241, 81,  51,
	145, 235, 249, 14,	239, 107, 49,  192, 214, 31,  181, 199, 106, 157, 184,
	84,	 204, 176, 115, 121, 50,  45,  127, 4,	 150, 254, 138, 236, 205, 93,
	222, 114, 67,  29,	24,	 72,  243, 141, 128, 195, 78,  66,	215, 61,  156,
	180, 151, 160, 137, 91,	 90,  15,  131, 13,	 201, 95,  96,	53,	 194, 233,
	7,	 225, 140, 36,	103, 30,  69,  142, 8,	 99,  37,  240, 21,	 10,  23,
	190, 6,	  148, 247, 120, 234, 75,  0,	26,	 197, 62,  94,	252, 219, 203,
	117, 35,  11,  32,	57,	 177, 33,  88,	237, 149, 56,  87,	174, 20,  125,
	136, 171, 168, 68,	175, 74,  165, 71,	134, 139, 48,  27,	166, 77,  146,
	158, 231, 83,  111, 229, 122, 60,  211, 133, 230, 220, 105, 92,	 41,  55,
	46,	 245, 40,  244, 102, 143, 54,  65,	25,	 63,  161, 1,	216, 80,  73,
	209, 76,  132, 187, 208, 89,  18,  169, 200, 196, 135, 130, 116, 188, 159,
	86,	 164, 100, 109, 198, 173, 186, 3,	64,	 52,  217, 226, 250, 124, 123,
	5,	 202, 38,  147, 118, 126, 255, 82,	85,	 212, 207, 206, 59,	 227, 47,
	16,	 58,  17,  182, 189, 28,  42,  223, 183, 170, 213, 119, 248, 152, 2,
	44,	 154, 163, 70,	221, 153, 101, 155, 167, 43,  172, 9,	129, 22,  39,
	253, 19,  98,  108, 110, 79,  113, 224, 232, 178, 185, 112, 104, 218, 246,
	97,	 228, 251, 34,	242, 193, 238, 210, 144, 12,  191, 179, 162, 241, 81,
	51,	 145, 235, 249, 14,	 239, 107, 49,	192, 214, 31,  181, 199, 106, 157,
	184, 84,  204, 176, 115, 121, 50,  45,	127, 4,	  150, 254, 138, 236, 205,
	93,	 222, 114, 67,	29,	 24,  72,  243, 141, 128, 195, 78,	66,	 215, 61,
	156, 180};

// Array mit Gradienten für Perlin-Noise.
static vec3_t grad3d[] = {{1, 1, 0}, {-1, 1, 0}, {1, -1, 0}, {-1, -1, 0},
						  {1, 0, 1}, {-1, 0, 1}, {1, 0, -1}, {-1, 0, -1},
						  {0, 1, 1}, {0, -1, 1}, {0, 1, -1}, {0, -1, -1}};

// Fade-Funktion für weichere Übergänge bei Perlin-Noise.
static double fade(double t) { return t * t * t * (t * (t * 6 - 15) + 10); }

// Lineare Interpolation.
static double lerp(double t, double a, double b) { return a + t * (b - a); }

// Vereinfachtes Skalarprodukt zweier Vektoren.
static double dot(vec3_t a, vec3_t b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Catmull-Rom spline als trikubische Interpolationsfunktion.
static double spline(double t, double p0, double p1, double p2, double p3) {
	double t2 = t * t;
	double t3 = t2 * t;

	double q0 = -0.5 * t3 + t2 - 0.5 * t;
	double q1 = 1.5 * t3 - 2.5 * t2 + 1;
	double q2 = -1.5 * t3 + 2 * t2 + 0.5 * t;
	double q3 = 0.5 * t3 - 0.5 * t2;

	return q0 * p0 + q1 * p1 + q2 * p2 + q3 * p3;
}

static uint64_t getdiffms(struct timespec *start, struct timespec *end) {
	return (end->tv_sec * 1000 + end->tv_nsec / 1000000) -
		   (start->tv_sec * 1000 + start->tv_nsec / 1000000);
}

static uint32_t hash(uint32_t X, uint32_t Y, uint32_t Z) {
	return perm[perm[perm[X] + Y] + Z];
}

static int32_t hashi(int32_t X, int32_t Y, int32_t Z) {
	return perm[perm[perm[X] + Y] + Z];
}

// Abstandsfunktion zweier Punkte [x, y, z] und [xx, yy, zz] im
// dreidimensionalen Raum.
double dist(vec3_t a, vec3_t b) {
	double xs = powf(b.x - a.x, 2);
	double ys = powf(b.y - a.y, 2);
	double zs = powf(b.z - a.z, 2);

	return sqrtf(xs + ys + zs);
}

vec3_t vec3Add(vec3_t a, vec3_t b) {
	vec3_t r = {
		a.x + b.x,
		a.y + b.y,
		a.z + b.z,
	};
	return r;
}

vec3_t vec3Sub(vec3_t a, vec3_t b) {
	vec3_t r = {
		a.x - b.x,
		a.y - b.y,
		a.z - b.z,
	};
	return r;
}

vec3_t vec3MultSc(vec3_t a, double s) {
	return (vec3_t){a.x * s, a.y * s, a.z * s};
}

vec3_t vec3Lerp(vec3_t a, vec3_t b, double t) {
	return (vec3_t){lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t)};
}

double clampd(double value, double min, double max) {
	return value < min ? min : value > max ? max : value;
}

double smoothstep(double a, double b, double t) {
	double s = (t - a) / (b - a);
	s = clampd(s, 0, 1.0);
	return s * s * (3.0 - 2.0 * s);
}

vec3_t normcoord(vec3_t coord, vec3_t max) {
	double x = coord.x / max.x;
	double y = coord.y / max.y;
	double z = coord.z / max.z;

	return (vec3_t){x, y, z};
}

uint64_t runWithAvgMsMeasure(noisedriver nd, uint32_t width, uint32_t height,
							 uint32_t depth, uint32_t tilingPeriod,
							 uint32_t numRuns) {
	uint64_t elapsedMs = 0;
	struct timespec start;
	struct timespec end;

	for (uint32_t i = 0; i < numRuns; i++) {
		clock_gettime(CLOCK_MONOTONIC, &start);

		nd(width, height, depth, tilingPeriod);

		clock_gettime(CLOCK_MONOTONIC, &end);

		elapsedMs += getdiffms(&start, &end);
	}

	return elapsedMs / numRuns;
}

/*
Diese Implementierung ist stark beeinflusst von Ken Perlins
Referenzimplementierung zu seiner Arbeit "An Image Synthesizer" und Stephan
Gustavsons Implementierung aus "Simplex noise demystified".
*/
double perlin3d(vec3_t p, uint32_t tilingPeriod) {
	uint32_t X = (uint32_t)floorf(p.x) & 255;
	uint32_t Y = (uint32_t)floorf(p.y) & 255;
	uint32_t Z = (uint32_t)floorf(p.z) & 255;

	p.x -= floorf(p.x);
	p.y -= floorf(p.y);
	p.z -= floorf(p.z);

	uint32_t gi000 =
		hash(X % tilingPeriod, Y % tilingPeriod, Z % tilingPeriod) % 12;
	uint32_t gi001 =
		hash(X % tilingPeriod, Y % tilingPeriod, (Z + 1) % tilingPeriod) % 12;
	uint32_t gi010 =
		hash(X % tilingPeriod, (Y + 1) % tilingPeriod, Z % tilingPeriod) % 12;
	uint32_t gi011 =
		hash(X % tilingPeriod, (Y + 1) % tilingPeriod, (Z + 1) % tilingPeriod) %
		12;
	uint32_t gi100 =
		hash((X + 1) % tilingPeriod, Y % tilingPeriod, Z % tilingPeriod) % 12;
	uint32_t gi101 =
		hash((X + 1) % tilingPeriod, Y % tilingPeriod, (Z + 1) % tilingPeriod) %
		12;
	uint32_t gi110 =
		hash((X + 1) % tilingPeriod, (Y + 1) % tilingPeriod, Z % tilingPeriod) %
		12;
	uint32_t gi111 = hash((X + 1) % tilingPeriod, (Y + 1) % tilingPeriod,
						  (Z + 1) % tilingPeriod) %
					 12;

	vec3_t g000 = grad3d[gi000];
	vec3_t g001 = grad3d[gi001];
	vec3_t g010 = grad3d[gi010];
	vec3_t g011 = grad3d[gi011];
	vec3_t g100 = grad3d[gi100];
	vec3_t g101 = grad3d[gi101];
	vec3_t g110 = grad3d[gi110];
	vec3_t g111 = grad3d[gi111];

	double n000 = dot(g000, (vec3_t){p.x, p.y, p.z});
	double n001 = dot(g001, (vec3_t){p.x, p.y, p.z - 1});
	double n010 = dot(g010, (vec3_t){p.x, p.y - 1, p.z});
	double n011 = dot(g011, (vec3_t){p.x, p.y - 1, p.z - 1});
	double n100 = dot(g100, (vec3_t){p.x - 1, p.y, p.z});
	double n101 = dot(g101, (vec3_t){p.x - 1, p.y, p.z - 1});
	double n110 = dot(g110, (vec3_t){p.x - 1, p.y - 1, p.z});
	double n111 = dot(g111, (vec3_t){p.x - 1, p.y - 1, p.z - 1});

	double u = fade(p.x);
	double v = fade(p.y);
	double w = fade(p.z);

	double nx00 = lerp(u, n000, n100);
	double nx01 = lerp(u, n001, n101);
	double nx10 = lerp(u, n010, n110);
	double nx11 = lerp(u, n011, n111);

	double nxy0 = lerp(v, nx00, nx10);
	double nxy1 = lerp(v, nx01, nx11);

	double res = lerp(w, nxy0, nxy1);

	return res;
}

void runPerlin3d(uint32_t width, uint32_t height, uint32_t depth,
				 uint32_t tilingPeriod) {
	for (uint32_t z = 0; z < depth; z++) {
		for (uint32_t y = 0; y < height; y++) {
			for (uint32_t x = 0; x < width; x++) {
				vec3_t p = {((float)x / (float)width) * tilingPeriod,
							((float)y / (float)height) * tilingPeriod,
							((float)z / (float)depth) * tilingPeriod};
				perlin3d(p, tilingPeriod);
			}
		}
	}
}

double value3d_trilinear(vec3_t p, uint32_t tilingPeriod) {
	uint32_t X = (uint32_t)floor(p.x) & 255;
	uint32_t Y = (uint32_t)floor(p.y) & 255;
	uint32_t Z = (uint32_t)floor(p.z) & 255;

	p.x -= floor(p.x);
	p.y -= floor(p.y);
	p.z -= floor(p.z);

	uint32_t v000 = hash(X % tilingPeriod, Y % tilingPeriod, Z % tilingPeriod);
	double n000 = v000 / 127.5 - 1;

	uint32_t v001 =
		hash(X % tilingPeriod, Y % tilingPeriod, (Z + 1) % tilingPeriod);
	double n001 = v001 / 127.5 - 1;

	uint32_t v010 =
		hash(X % tilingPeriod, (Y + 1) % tilingPeriod, Z % tilingPeriod);
	double n010 = v010 / 127.5 - 1;

	uint32_t v011 =
		hash(X % tilingPeriod, (Y + 1) % tilingPeriod, (Z + 1) % tilingPeriod);
	double n011 = v011 / 127.5 - 1;

	uint32_t v100 =
		hash((X + 1) % tilingPeriod, Y % tilingPeriod, Z % tilingPeriod);
	double n100 = v100 / 127.5 - 1;

	uint32_t v101 =
		hash((X + 1) % tilingPeriod, Y % tilingPeriod, (Z + 1) % tilingPeriod);
	double n101 = v101 / 127.5 - 1;

	uint32_t v110 =
		hash((X + 1) % tilingPeriod, (Y + 1) % tilingPeriod, Z % tilingPeriod);
	double n110 = v110 / 127.5 - 1;

	uint32_t v111 = hash((X + 1) % tilingPeriod, (Y + 1) % tilingPeriod,
						 (Z + 1) % tilingPeriod);
	double n111 = v111 / 127.5 - 1;

	double u = fade(p.x);
	double v = fade(p.y);
	double w = fade(p.z);

	double nx00 = lerp(u, n000, n100);
	double nx01 = lerp(u, n001, n101);
	double nx10 = lerp(u, n010, n110);
	double nx11 = lerp(u, n011, n111);

	double nxy0 = lerp(v, nx00, nx10);
	double nxy1 = lerp(v, nx01, nx11);

	double res = lerp(w, nxy0, nxy1);

	return res;
}

void runValue3dTrilinear(uint32_t width, uint32_t height, uint32_t depth,
						 uint32_t tilingPeriod) {
	for (uint32_t z = 0; z < depth; z++) {
		for (uint32_t y = 0; y < height; y++) {
			for (uint32_t x = 0; x < width; x++) {
				vec3_t p = {((float)x / (float)width) * tilingPeriod,
							((float)y / (float)height) * tilingPeriod,
							((float)z / (float)depth) * tilingPeriod};
				value3d_trilinear(p, tilingPeriod);
			}
		}
	}
}

double value3d_tricubic(vec3_t p, uint32_t tilingPeriod) {
	uint32_t X = (uint32_t)floor(p.x) & 255;
	uint32_t Y = (uint32_t)floor(p.y) & 255;
	uint32_t Z = (uint32_t)floor(p.z) & 255;

	p.x -= floor(p.x);
	p.y -= floor(p.y);
	p.z -= floor(p.z);

	double xs[4][4] = {0};
	double ys[4] = {0};

	for (uint32_t iz = 0; iz < 4; iz++) {
		uint32_t zc = ((Z + iz - 1) % tilingPeriod) & 255;

		for (uint32_t iy = 0; iy < 4; iy++) {
			uint32_t yc = ((Y + iy - 1) % tilingPeriod) & 255;

			double p0 = hash(((X - 1) % tilingPeriod) & 255, yc, zc);
			p0 = p0 / 127.5 - 1;

			double p1 = hash(X % tilingPeriod, yc, zc);
			p1 = p1 / 127.5 - 1;

			double p2 = hash((X + 1) % tilingPeriod, yc, zc);
			p2 = p2 / 127.5 - 1;

			double p3 = hash((X + 2) % tilingPeriod, yc, zc);
			p3 = p3 / 127.5 - 1;

			xs[iz][iy] = spline(p.x, p0, p1, p2, p3);
		}
	}

	for (uint32_t ix = 0; ix < 4; ix++) {
		ys[ix] = spline(p.y, xs[ix][0], xs[ix][1], xs[ix][2], xs[ix][3]);
	}

	double res = spline(p.z, ys[0], ys[1], ys[2], ys[3]);

	return res;
}

void runValue3dTricubic(uint32_t width, uint32_t height, uint32_t depth,
						uint32_t tilingPeriod) {
	for (uint32_t z = 0; z < depth; z++) {
		for (uint32_t y = 0; y < height; y++) {
			for (uint32_t x = 0; x < width; x++) {
				vec3_t p = {((float)x / (float)width) * tilingPeriod,
							((float)y / (float)height) * tilingPeriod,
							((float)z / (float)depth) * tilingPeriod};
				value3d_tricubic(p, tilingPeriod);
			}
		}
	}
}

double worley3d(vec3_t p, uint32_t tilingPeriod) {
	int32_t X = (int32_t)floorf(p.x) & 255;
	int32_t Y = (int32_t)floorf(p.y) & 255;
	int32_t Z = (int32_t)floorf(p.z) & 255;

	double md = DBL_MAX;

	for (int32_t iz = -1; iz < 2; iz++) {
		for (int32_t iy = -1; iy < 2; iy++) {
			for (int32_t ix = -1; ix < 2; ix++) {
				int32_t nx = (X + ix) % tilingPeriod;
				int32_t ny = (Y + iy) % tilingPeriod;
				int32_t nz = (Z + iz) % tilingPeriod;

				double hx = hashi(nx, ny, nz) / 255.0;
				double hy = hashi(nx, ny, nz) / 255.0;
				double hz = hashi(nx, ny, nz) / 255.0;

				double fpx = nx + hx;
				double fpy = ny + hy;
				double fpz = nz + hz;

				double dx = fabsf(fpx - p.x);
				dx = fminf(dx, tilingPeriod - dx);

				double dy = fabsf(fpy - p.y);
				dy = fminf(dy, tilingPeriod - dy);

				double dz = fabsf(fpz - p.z);
				dz = fminf(dz, tilingPeriod - dz);

				double d = dx * dx + dy * dy + dz * dz;

				if (d < md) {
					md = d;
				}
			}
		}
	}

	return sqrtf(md);
}

void runWorley3d(uint32_t width, uint32_t height, uint32_t depth,
				 uint32_t tilingPeriod) {
	for (uint32_t z = 0; z < depth; z++) {
		for (uint32_t y = 0; y < height; y++) {
			for (uint32_t x = 0; x < width; x++) {
				vec3_t p = {((float)x / (float)width) * tilingPeriod,
							((float)y / (float)height) * tilingPeriod,
							((float)z / (float)depth) * tilingPeriod};
				value3d_tricubic(p, tilingPeriod);
			}
		}
	}
}

double fbm(vec3_t p, double octaves, double lacunarity, double frequency,
		   double h, noisefunc f, uint32_t tilingPeriod) {

	double value = 0;

	for (int i = 0; i < octaves; i++) {
		double amplitude = powf(frequency, -h);
		value += f(p, tilingPeriod) * amplitude;

		frequency *= lacunarity;
		p.x *= lacunarity;
		p.y *= lacunarity;
	}

	return value;
}

double warp(vec3_t p, double octaves, double lacunarity, double frequency,
			double h, noisefunc f, uint32_t tilingPeriod) {

	double wx = fbm(p, octaves, lacunarity, frequency, h, f, tilingPeriod);
	double wy = fbm(vec3Add(p, (vec3_t){wx, 8, 16}), octaves, lacunarity,
					frequency, h, f, tilingPeriod);

	return fbm(vec3Add(p, (vec3_t){wx, wy, 32}), octaves, lacunarity, frequency,
			   h, f, tilingPeriod);
}
