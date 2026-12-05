#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "noiselib.h"

static bool shouldReloadShaders = false;
static bool shouldHalt = false;

static void callback_error(int error, const char *descr) {
	fprintf(stderr, "GLFW error [%d]: %s\n", error, descr);
}

static void callback_key(GLFWwindow *window, int key, int scancode, int action,
						 int mods) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, GLFW_TRUE);
		return;
	}

	if (key == GLFW_KEY_R && action == GLFW_PRESS) {
		shouldReloadShaders = true;
		shouldHalt = false;
		return;
	}
}

static char *readFileContent(const char *filePath) {
	if (!filePath) {
		return NULL;
	}

	FILE *f = fopen(filePath, "r");

	fseek(f, 0, SEEK_END);
	size_t length = ftell(f);
	fseek(f, 0, SEEK_SET);

	char *content = calloc(length + 1, sizeof(char));

	fread(content, sizeof(char), length, f);

	return content;
}

static GLchar *getShaderCompilationErrors(GLuint shader) {
	GLint compiled;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

	if (compiled) {
		return NULL;
	}

	GLint l = 0;
	glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &l);

	if (l <= 0) {
		return NULL;
	}

	GLchar *message = calloc(l, sizeof(GLchar));
	glGetShaderInfoLog(shader, l, &l, message);

	return message;
}

static GLchar *getProgramLinkerErrors(GLuint program) {
	GLint linked;
	glGetProgramiv(program, GL_LINK_STATUS, &linked);

	if (linked) {
		return NULL;
	}

	GLint l = 0;
	glGetProgramiv(program, GL_INFO_LOG_LENGTH, &l);

	if (l <= 0) {
		return NULL;
	}

	GLchar *message = calloc(l, sizeof(GLchar));
	glGetProgramInfoLog(program, l, &l, message);

	return message;
}

int main(int argc, char **argv) {

	if (argc != 4) {
		fprintf(stderr, "Es müssen ein Vertex-, Fragmentshader und die Anzahl "
						"der zu rendernden Bilder angegeben werden\n");
		return EXIT_FAILURE;
	}

	if (!glfwInit()) {
		fprintf(stderr, "Fehler GLFW-Initialisierung - Abbruch");
		return EXIT_FAILURE;
	}

	glfwSetErrorCallback(callback_error);

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow *window = glfwCreateWindow(
		1024, 1024, "Noise-Algorithmen und Verfahren für prozedurale Wolken",
		NULL, NULL);

	if (!window) {
		fprintf(stderr, "Fehler GLFW-Fenster-Erstellung - Abbruch");
		goto err_terminate;
	}

	glfwSetKeyCallback(window, callback_key);

	glfwMakeContextCurrent(window);

	// 0 = Kein VSync, 1 = VSync
	glfwSwapInterval(0);

	GLenum error;
	if ((error = glewInit()) != GLEW_OK) {
		fprintf(stderr, "GLEW Fehler: %s - Abbruch\n",
				glewGetErrorString(error));
		goto err_terminate;
	}

jump_reload:

	char *vertexShaderPath = argv[1];
	const char *vertexShaderSource = readFileContent(vertexShaderPath);
	const GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
	glCompileShader(vertexShader);

	GLchar *err = getShaderCompilationErrors(vertexShader);
	if (err) {
		fprintf(stderr, "Fehler beim Kompilieren des Shaders [%s]\n%s",
				vertexShaderPath, err);
	}

	free((char *)vertexShaderSource);

	char *fragShaderPath = argv[2];
	const char *fragShaderSource = readFileContent(fragShaderPath);
	const GLuint fragShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragShader, 1, &fragShaderSource, NULL);
	glCompileShader(fragShader);

	err = getShaderCompilationErrors(fragShader);
	if (err) {
		fprintf(stderr, "Fehler beim Kompilieren des Shaders [%s]\n%s",
				fragShaderPath, err);
		shouldHalt = true;
	}

	free((char *)fragShaderSource);

	const GLuint program = glCreateProgram();
	glAttachShader(program, vertexShader);
	glAttachShader(program, fragShader);
	glLinkProgram(program);

	err = getProgramLinkerErrors(program);
	if (err) {
		fprintf(stderr, "Fehler beim Linken des Programms [%d]\n%s", program,
				err);
		shouldHalt = true;
	}

	GLint uniformTime = glGetUniformLocation(program, "uTime");
	GLint uniformResolution = glGetUniformLocation(program, "uResolution");

	uint32_t texWidth = 128;
	uint32_t texHeight = 128;
	uint32_t texDepth = 128;

	uint32_t tilingPeriod = 8;

	printf("Generating Perlin Noise [%d x %d x %d]\n", texWidth, texHeight,
		   texDepth);
	float *perlinNoise = calloc(texWidth * texHeight * texDepth, sizeof(float));
	for (uint32_t z = 0; z < texDepth; z++) {
		for (uint32_t y = 0; y < texHeight; y++) {
			for (uint32_t x = 0; x < texWidth; x++) {
				vec3_t p = {((float)x / (float)texWidth) * tilingPeriod,
							((float)y / (float)texHeight) * tilingPeriod,
							((float)z / (float)texDepth) * tilingPeriod};
				float noise = perlin3d(p, tilingPeriod);
				perlinNoise[x + y * texWidth + z * texWidth * texHeight] =
					noise;
			}
		}
	}

	printf(
		"Generating Value Noise with trilinear interpolation [%d x %d x %d]\n",
		texWidth, texHeight, texDepth);
	float *valueNoiseTrilinear =
		calloc(texWidth * texHeight * texDepth, sizeof(float));
	for (uint32_t z = 0; z < texDepth; z++) {
		for (uint32_t y = 0; y < texHeight; y++) {
			for (uint32_t x = 0; x < texWidth; x++) {
				vec3_t p = {((float)x / (float)texWidth) * tilingPeriod,
							((float)y / (float)texHeight) * tilingPeriod,
							((float)z / (float)texDepth) * tilingPeriod};

				float noise = value3d_trilinear(p, tilingPeriod);

				valueNoiseTrilinear[x + y * texWidth +
									z * texWidth * texHeight] = noise;
			}
		}
	}

	printf(
		"Generating Value Noise with tricubic interpolation [%d x %d x %d]\n",
		texWidth, texHeight, texDepth);
	float *valueNoiseTricubic =
		calloc(texWidth * texHeight * texDepth, sizeof(float));
	for (uint32_t z = 0; z < texDepth; z++) {
		for (uint32_t y = 0; y < texHeight; y++) {
			for (uint32_t x = 0; x < texWidth; x++) {
				vec3_t p = {((float)x / (float)texWidth) * tilingPeriod,
							((float)y / (float)texHeight) * tilingPeriod,
							((float)z / (float)texDepth) * tilingPeriod};

				float noise = value3d_tricubic(p, tilingPeriod);

				valueNoiseTricubic[x + y * texWidth +
								   z * texWidth * texHeight] = noise;
			}
		}
	}

	printf("Generating Worley Noise [%d x %d x %d]\n", texWidth, texHeight,
		   texDepth);
	float *worleyNoise = calloc(texWidth * texHeight * texDepth, sizeof(float));
	for (uint32_t z = 0; z < texDepth; z++) {
		for (uint32_t y = 0; y < texHeight; y++) {
			for (uint32_t x = 0; x < texWidth; x++) {
				vec3_t p = {((float)x / (float)texWidth) * tilingPeriod,
							((float)y / (float)texHeight) * tilingPeriod,
							((float)z / (float)texDepth) * tilingPeriod};

				float noise = 1.0 - worley3d(p, tilingPeriod);

				worleyNoise[x + y * texWidth + z * texWidth * texHeight] =
					noise;
			}
		}
	}

	GLuint perlinTexture;
	GLuint valueTrilinearTexture;
	GLuint valueTricubicTexture;
	GLuint worleyTexture;

	glGenTextures(1, &perlinTexture);
	glGenTextures(1, &valueTrilinearTexture);
	glGenTextures(1, &valueTricubicTexture);
	glGenTextures(1, &worleyTexture);

	glBindTexture(GL_TEXTURE_3D, perlinTexture);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F, texWidth, texHeight, texDepth, 0,
				 GL_RED, GL_FLOAT, perlinNoise);

	glBindTexture(GL_TEXTURE_3D, valueTrilinearTexture);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F, texWidth, texHeight, texDepth, 0,
				 GL_RED, GL_FLOAT, valueNoiseTrilinear);

	glBindTexture(GL_TEXTURE_3D, valueTricubicTexture);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F, texWidth, texHeight, texDepth, 0,
				 GL_RED, GL_FLOAT, valueNoiseTricubic);

	glBindTexture(GL_TEXTURE_3D, worleyTexture);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F, texWidth, texHeight, texDepth, 0,
				 GL_RED, GL_FLOAT, worleyNoise);

	glBindTexture(GL_TEXTURE_3D, 0);

	free(perlinNoise);
	free(valueNoiseTrilinear);

	glUseProgram(program);

	GLuint vao;
	glGenVertexArrays(1, &vao);

	int numRender = atoi(argv[3]);
	int rendered = 0;
	double cumulatedMsRender = 0;

	while (!glfwWindowShouldClose(window)) {

		if (numRender > -1 && (rendered >= numRender)) {
			printf("Rendered %d times. Average ms per render: %lf\n", rendered,
				   (double)cumulatedMsRender / (double)rendered);
			break;
		}

		if (!glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
			glfwWaitEvents();
			continue;
		}

		if (shouldHalt) {
			glfwWaitEvents();
			continue;
		}

		if (shouldReloadShaders) {
			shouldReloadShaders = false;
			shouldHalt = false;
			goto jump_reload;
		}

		int width;
		int height;
		glfwGetFramebufferSize(window, &width, &height);
		glViewport(0, 0, width, height);

		glUniform2f(uniformResolution, width, height);
		glUniform1f(uniformTime, glfwGetTime());

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_3D, perlinTexture);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_3D, valueTrilinearTexture);

		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_3D, valueTricubicTexture);

		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_3D, worleyTexture);

		glBindVertexArray(vao);

		GLuint fpsQuery;
		glGenQueries(1, &fpsQuery);

		glBeginQuery(GL_TIME_ELAPSED, fpsQuery);

		glDrawArrays(GL_TRIANGLES, 0, 3);
		glfwSwapBuffers(window);

		glEndQuery(GL_TIME_ELAPSED);

		GLuint64 nanoSeconds;
		glGetQueryObjectui64v(fpsQuery, GL_QUERY_RESULT, &nanoSeconds);

		cumulatedMsRender += (double)nanoSeconds / 1000000.0;
		rendered++;

		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();

	return EXIT_SUCCESS;

err_terminate:
	glfwTerminate();

	return EXIT_FAILURE;
}
