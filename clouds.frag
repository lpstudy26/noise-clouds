#version 430 core

// Kann genutzt werden, um Echtzeitberechnung zu steuern
#define USE_TEX

out vec4 fragColor;

uniform float uTime;
uniform vec2 uResolution;

layout(binding = 0) uniform sampler3D uPerlin;
layout(binding = 1) uniform sampler3D uValueTrilinear;
layout(binding = 2) uniform sampler3D uValueTricubic;
layout(binding = 3) uniform sampler3D uWorley;

const vec3 SUN_POSITION = vec3(1.0, 0.7, 1.0);
const vec3 SUN_DIRECTION = normalize(SUN_POSITION);
const float PI = 3.14159265359;

const vec3 gradients[12] =
	vec3[](vec3(1, 1, 0), vec3(-1, 1, 0), vec3(1, -1, 0), vec3(-1, -1, 0),
		   vec3(1, 0, 1), vec3(-1, 0, 1), vec3(1, 0, -1), vec3(-1, 0, -1),
		   vec3(0, 1, 1), vec3(0, -1, 1), vec3(0, 1, -1), vec3(0, -1, -1));

const int perm[512] = int[](
	151, 160, 137, 91, 90, 15, 131, 13, 201, 95, 96, 53, 194, 233, 7, 225, 140,
	36, 103, 30, 69, 142, 8, 99, 37, 240, 21, 10, 23, 190, 6, 148, 247, 120,
	234, 75, 0, 26, 197, 62, 94, 252, 219, 203, 117, 35, 11, 32, 57, 177, 33,
	88, 237, 149, 56, 87, 174, 20, 125, 136, 171, 168, 68, 175, 74, 165, 71,
	134, 139, 48, 27, 166, 77, 146, 158, 231, 83, 111, 229, 122, 60, 211, 133,
	230, 220, 105, 92, 41, 55, 46, 245, 40, 244, 102, 143, 54, 65, 25, 63, 161,
	1, 216, 80, 73, 209, 76, 132, 187, 208, 89, 18, 169, 200, 196, 135, 130,
	116, 188, 159, 86, 164, 100, 109, 198, 173, 186, 3, 64, 52, 217, 226, 250,
	124, 123, 5, 202, 38, 147, 118, 126, 255, 82, 85, 212, 207, 206, 59, 227,
	47, 16, 58, 17, 182, 189, 28, 42, 223, 183, 170, 213, 119, 248, 152, 2, 44,
	154, 163, 70, 221, 153, 101, 155, 167, 43, 172, 9, 129, 22, 39, 253, 19, 98,
	108, 110, 79, 113, 224, 232, 178, 185, 112, 104, 218, 246, 97, 228, 251, 34,
	242, 193, 238, 210, 144, 12, 191, 179, 162, 241, 81, 51, 145, 235, 249, 14,
	239, 107, 49, 192, 214, 31, 181, 199, 106, 157, 184, 84, 204, 176, 115, 121,
	50, 45, 127, 4, 150, 254, 138, 236, 205, 93, 222, 114, 67, 29, 24, 72, 243,
	141, 128, 195, 78, 66, 215, 61, 156, 180, 151, 160, 137, 91, 90, 15, 131,
	13, 201, 95, 96, 53, 194, 233, 7, 225, 140, 36, 103, 30, 69, 142, 8, 99, 37,
	240, 21, 10, 23, 190, 6, 148, 247, 120, 234, 75, 0, 26, 197, 62, 94, 252,
	219, 203, 117, 35, 11, 32, 57, 177, 33, 88, 237, 149, 56, 87, 174, 20, 125,
	136, 171, 168, 68, 175, 74, 165, 71, 134, 139, 48, 27, 166, 77, 146, 158,
	231, 83, 111, 229, 122, 60, 211, 133, 230, 220, 105, 92, 41, 55, 46, 245,
	40, 244, 102, 143, 54, 65, 25, 63, 161, 1, 216, 80, 73, 209, 76, 132, 187,
	208, 89, 18, 169, 200, 196, 135, 130, 116, 188, 159, 86, 164, 100, 109, 198,
	173, 186, 3, 64, 52, 217, 226, 250, 124, 123, 5, 202, 38, 147, 118, 126,
	255, 82, 85, 212, 207, 206, 59, 227, 47, 16, 58, 17, 182, 189, 28, 42, 223,
	183, 170, 213, 119, 248, 152, 2, 44, 154, 163, 70, 221, 153, 101, 155, 167,
	43, 172, 9, 129, 22, 39, 253, 19, 98, 108, 110, 79, 113, 224, 232, 178, 185,
	112, 104, 218, 246, 97, 228, 251, 34, 242, 193, 238, 210, 144, 12, 191, 179,
	162, 241, 81, 51, 145, 235, 249, 14, 239, 107, 49, 192, 214, 31, 181, 199,
	106, 157, 184, 84, 204, 176, 115, 121, 50, 45, 127, 4, 150, 254, 138, 236,
	205, 93, 222, 114, 67, 29, 24, 72, 243, 141, 128, 195, 78, 66, 215, 61, 156,
	180);

float fade(float t) { return t * t * t * (t * (t * 6.0 - 15.0) + 10.0); }

int hash(int x, int y, int z) { return perm[perm[perm[x] + y] + z]; }

float spline(float t, float p0, float p1, float p2, float p3) {
	float t2 = t * t;
	float t3 = t2 * t;

	float q0 = -0.5 * t3 + t2 - 0.5 * t;
	float q1 = 1.5 * t3 - 2.5 * t2 + 1;
	float q2 = -1.5 * t3 + 2 * t2 + 0.5 * t;
	float q3 = 0.5 * t3 - 0.5 * t2;

	return q0 * p0 + q1 * p1 + q2 * p2 + q3 * p3;
}

float perlinNoise(vec3 p) {

#ifdef USE_TEX
	return texture(uPerlin, p).r;
#endif

	int X = int(floor(p.x)) & 255;
	int Y = int(floor(p.y)) & 255;
	int Z = int(floor(p.z)) & 255;

	float x = fract(p.x);
	float y = fract(p.y);
	float z = fract(p.z);

	int gi000 = hash(X, Y, Z) % 12;
	int gi001 = hash(X, Y, Z + 1) % 12;
	int gi010 = hash(X, Y + 1, Z) % 12;
	int gi011 = hash(X, Y + 1, Z + 1) % 12;
	int gi100 = hash(X + 1, Y, Z) % 12;
	int gi101 = hash(X + 1, Y, Z + 1) % 12;
	int gi110 = hash(X + 1, Y + 1, Z) % 12;
	int gi111 = hash(X + 1, Y + 1, Z + 1) % 12;

	vec3 g000 = gradients[gi000];
	vec3 g001 = gradients[gi001];
	vec3 g010 = gradients[gi010];
	vec3 g011 = gradients[gi011];
	vec3 g100 = gradients[gi100];
	vec3 g101 = gradients[gi101];
	vec3 g110 = gradients[gi110];
	vec3 g111 = gradients[gi111];

	vec3 pn = vec3(x, y, z);

	float n000 = dot(g000, pn);
	float n001 = dot(g001, vec3(pn.xy, pn.z - 1.0));
	float n010 = dot(g010, vec3(pn.x, pn.y - 1.0, pn.z));
	float n011 = dot(g011, vec3(pn.x, pn.y - 1.0, pn.z - 1.0));
	float n100 = dot(g100, vec3(pn.x - 1.0, pn.yz));
	float n101 = dot(g101, vec3(pn.x - 1.0, pn.y, pn.z - 1.0));
	float n110 = dot(g110, vec3(pn.x - 1.0, pn.y - 1.0, pn.z));
	float n111 = dot(g111, vec3(pn.xyz - 1.0));

	float u = fade(pn.x);
	float v = fade(pn.y);
	float w = fade(pn.z);

	float nx00 = mix(n000, n100, u);
	float nx01 = mix(n001, n101, u);
	float nx10 = mix(n010, n110, u);
	float nx11 = mix(n011, n111, u);

	float nxy0 = mix(nx00, nx10, v);
	float nxy1 = mix(nx01, nx11, v);

	float res = mix(nxy0, nxy1, w);

	return res;
}

float valueNoiseTrilinear(vec3 p) {

#ifdef USE_TEX
	return texture(uValueTrilinear, p).r;
#endif

	int X = int(floor(p.x)) & 255;
	int Y = int(floor(p.y)) & 255;
	int Z = int(floor(p.z)) & 255;

	float x = fract(p.x);
	float y = fract(p.y);
	float z = fract(p.z);

	int v000 = hash(X, Y, Z);
	float n000 = v000 / 127.5 - 1;

	int v001 = hash(X, Y, Z + 1);
	float n001 = v001 / 127.5 - 1;

	int v010 = hash(X, Y + 1, Z);
	float n010 = v010 / 127.5 - 1;

	int v011 = hash(X, Y + 1, Z + 1);
	float n011 = v011 / 127.5 - 1;

	int v100 = hash(X + 1, Y, Z);
	float n100 = v100 / 127.5 - 1;

	int v101 = hash(X + 1, Y, Z + 1);
	float n101 = v101 / 127.5 - 1;

	int v110 = hash(X + 1, Y + 1, Z);
	float n110 = v110 / 127.5 - 1;

	int v111 = hash(X + 1, Y + 1, Z + 1);
	float n111 = v111 / 127.5 - 1;

	float u = fade(x);
	float v = fade(y);
	float w = fade(z);

	float nx00 = mix(n000, n100, u);
	float nx01 = mix(n001, n101, u);
	float nx10 = mix(n010, n110, u);
	float nx11 = mix(n011, n111, u);

	float nxy0 = mix(nx00, nx10, v);
	float nxy1 = mix(nx01, nx11, v);

	float res = mix(nxy0, nxy1, w);

	return res;
}

float valueNoiseTricubic(vec3 p) {

#ifdef USE_TEX
	return texture(uValueTricubic, p).r;
#endif

	int X = int(floor(p.x)) & 255;
	int Y = int(floor(p.y)) & 255;
	int Z = int(floor(p.z)) & 255;

	float x = fract(p.x);
	float y = fract(p.y);
	float z = fract(p.z);

	float xs[4][4] = float[4][4](float[](0, 0, 0, 0), float[](0, 0, 0, 0),
								 float[](0, 0, 0, 0), float[](0, 0, 0, 0));
	float ys[4] = float[4](0, 0, 0, 0);

	for (int iz = 0; iz < 4; iz++) {
		int zc = (Z + iz - 1) & 255;

		for (int iy = 0; iy < 4; iy++) {
			int yc = (Y + iy - 1) & 255;

			float p0 = hash((X - 1) & 255, yc, zc);
			p0 = p0 / 127.5 - 1;

			float p1 = hash(X, yc, zc);
			p1 = p1 / 127.5 - 1;

			float p2 = hash(X + 1, yc, zc);
			p2 = p2 / 127.5 - 1;

			float p3 = hash(X + 2, yc, zc);
			p3 = p3 / 127.5 - 1;

			xs[iz][iy] = spline(x, p0, p1, p2, p3);
		}
	}

	for (int ix = 0; ix < 4; ix++) {
		ys[ix] = spline(y, xs[ix][0], xs[ix][1], xs[ix][2], xs[ix][3]);
	}

	float res = spline(z, ys[0], ys[1], ys[2], ys[3]);

	return res;
}

float worleyNoise(vec3 p) {

#ifdef USE_TEX
	return texture(uWorley, p).r;
#endif

	int X = int(floor(p.x));
	int Y = int(floor(p.y));
	int Z = int(floor(p.z));

	float md = 1.0 / 0.0;

	for (int iz = -1; iz < 2; iz++) {
		for (int iy = -1; iy < 2; iy++) {
			for (int ix = -1; ix < 2; ix++) {
				int nx = (X + ix);
				int ny = (Y + iy);
				int nz = (Z + iz);

				float h = hash(nx & 255, ny & 255, nz & 255) / 255.0;

				float fpx = nx + h;
				float fpy = ny + h;
				float fpz = nz + h;

				vec3 fp = vec3(fpx, fpy, fpz);

				float d = distance(p, fp);

				if (d < md) {
					md = d;
				}
			}
		}
	}

	return md;
}

float fbmPerlin(vec3 p) {
	const int octaves = 6;
	float value = 0.0;
	float frequency = 2.5;
	float lacunarity = 1.5;
	float hurst = 0.1;

	for (int i = 0; i < octaves; i++) {
		float amp = pow(frequency, -hurst);

		float n = perlinNoise(p);
		value += n * amp;

		frequency *= lacunarity;
		p *= lacunarity;
	}

	return value * 0.5 + 0.5;
}

float fbmValueTrilinear(vec3 p) {
	const int octaves = 6;
	float value = 0.0;
	float frequency = 1.0;
	float lacunarity = 1.5;
	float hurst = 1.0;

	for (int i = 0; i < octaves; i++) {
		float amp = pow(frequency, -hurst);

		float n = valueNoiseTrilinear(p);
		value += n * amp;

		frequency *= lacunarity;
		p *= lacunarity;
	}

	return value * 0.5 + 0.5;
}

float fbmValueTricubic(vec3 p) {
	const int octaves = 6;
	float value = 0.0;
	float frequency = 0.8;
	float lacunarity = 1.5;
	float hurst = 1.0;

	for (int i = 0; i < octaves; i++) {
		float amp = pow(frequency, -hurst);

		float n = valueNoiseTricubic(p);
		value += n * amp;

		frequency *= lacunarity;
		p *= lacunarity;
	}

	return value * 0.5 + 0.5;
}

float fbmWorley(vec3 p) {
	const int octaves = 6;
	float value = 0.0;
	float frequency = 0.1;
	float maxAmp = 0.0;
	float lacunarity = 1.5;
	float hurst = 1.0;

	for (int i = 0; i < octaves; i++) {
		float amp = pow(frequency, -hurst);
		maxAmp += amp;

		float n = worleyNoise(p);
		value += n * amp;

		frequency *= lacunarity;
		p *= lacunarity;
	}

	return value / maxAmp;
}

float sphere(vec3 p, vec3 sceneCenter, float radius) {
	float d = distance(p, sceneCenter) - radius;
	return d;
}

float scene(vec3 p, vec3 sceneCenter) {

	float distance = sphere(p, sceneCenter, 0.4);

	distance = min(distance,
				   sphere(p, vec3(sceneCenter.x + 0.9, sceneCenter.yz), 0.4));

	distance = min(
		distance,
		sphere(p, vec3(sceneCenter.x - 1.0, sceneCenter.y, sceneCenter.z + 2.0),
			   0.8));
	distance =
		min(distance, sphere(p,
							 vec3(sceneCenter.x - 1.5, sceneCenter.y - 1.5,
								  sceneCenter.z + 2.0),
							 1.0));
	distance =
		min(distance, sphere(p,
							 vec3(sceneCenter.x - 1.0, sceneCenter.y + 1.5,
								  sceneCenter.z + 2.0),
							 0.4));

	distance = min(
		distance,
		sphere(p, vec3(sceneCenter.x + 1.0, sceneCenter.y - 1.5, sceneCenter.z),
			   0.7));

	p = p * 0.5 + 1;

	// REM: Animation
	p = p + 0.1 * uTime * normalize(vec3(-1.0, 0.0, 0.0));

	//#define USE_WARPING

#ifdef USE_WARPING
	p = vec3(fbmPerlin(p * 0.03), p.yz);
#endif

	//#define SHOW_SDFS

#ifndef SHOW_SDFS

	float base = fbmWorley(p * 0.2);

	float edgeMask = 1.0 - smoothstep(0.15, 0.4, base);

	float detail = fbmValueTrilinear(p) * edgeMask;

	float noise = base - detail * 1.0;

	return max(0.0, -distance + noise);

#else
	return -distance;
#endif
}

float henyeyGreenstein(float g, float mu) {
	float gg = g * g;
	return (1.0 / (4.0 * PI)) *
		   ((1.0 - gg) / pow(1.0 + gg - 2.0 * g * mu, 1.5));
}

float lightmarch(vec3 p, vec3 sceneCenter) {
	const int lightSteps = 4;
	const float lightStepSize = 0.15;
	const float extinctionCoef = 0.85;

	float transmittance = 0.0;

	for (int j = 0; j < lightSteps; j++) {
		float density = scene(p, sceneCenter);

		if (density < 0.00000000000001) {
			p += SUN_DIRECTION * lightStepSize;
			continue;
		}

		transmittance += density * lightStepSize;

		p += SUN_DIRECTION * lightStepSize;
	}

	return exp(-transmittance * extinctionCoef);
}

vec3 raymarch(vec3 rayOrigin, vec3 rayDirection) {
	const int steps = 64;
	const float stepSize = 0.1;

	vec3 sceneCenter = vec3(0.0, 0.0, 0.0);
	vec3 p = rayOrigin;

	float transmittance = 1.0;

	vec3 cloudColor = vec3(1.0, 1.0, 1.0);
	vec3 lightColor = vec3(0.8, 0.8, 0.8);
	vec3 skyColor = vec3(0.529, 0.808, 0.922);
	vec3 color = vec3(0.0);
	float lightHdr = 8.0;

	float phase = henyeyGreenstein(0.3, dot(rayDirection, SUN_DIRECTION));

	for (int i = 0; i < steps; i++) {
		float density = scene(p, sceneCenter);

		if (density < 0.001) {
			p += rayDirection * stepSize;
			continue;
		}

		float viewTransmittance = exp(-density * stepSize);
		float lightTransmittance = lightmarch(p, sceneCenter);

		float scattering = density * phase;

		vec3 scatter = lightColor * lightHdr * lightTransmittance * scattering;

		color += viewTransmittance * scatter * stepSize;

		transmittance *= viewTransmittance;

		p += rayDirection * stepSize;
	}

	return color + transmittance * skyColor;
}

void main() {
	// UV sind die auf [-1, 1] normalisierten XY-Koordinaten.
	float u = (gl_FragCoord.x / uResolution.x) * 2 - 1.0;
	float v = (gl_FragCoord.y / uResolution.y) * 2 - 1.0;

	vec2 uv = vec2(u, v);

// Wenn nicht definiert, werden nur Noise-Funktionen dargestellt
#define USE_CLOUDS

#ifdef USE_CLOUDS
	vec3 rayOrigin = vec3(uv, -1.0);
	vec3 rayDirection = normalize(vec3(uv, 1.0));

	vec3 color = raymarch(rayOrigin, rayDirection);

	fragColor = vec4(color, 1.0);
#else
	fragColor = vec4(valueNoiseTricubic(vec3(uv * 0.8, 0.1)) * 0.5 + 0.5);
#endif
}
