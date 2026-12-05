#pragma once

#include <stdint.h>

// Stellt einen Punkt oder Vektor in einem dreidimensionalen Raum dar.
typedef struct {
	double x;
	double y;
	double z;
} vec3_t;

/**
 * @summary Definiert eine Noise-Funktion für einen Punkt [x,y,z].
 * @param p Der Punkt, für den der Noise-Wert ermittelt werden soll.
 * @param tilingPeriod Modulo für nahtlose Übergänge als Tile.
 */
typedef double (*noisefunc)(vec3_t p, uint32_t tilingPeriod);

/**
 * @summary Driver-Funktion für einen Noise-Algorithmus.
 * @param width Breite der Textur.
 * @param height Höhe der Textur.
 * @param depth Tiefe der Textur.
 * @param tilingPeriod Modulo für nahtlose Übergänge.
 */
typedef void (*noisedriver)(uint32_t width, uint32_t height, uint32_t depth,
							uint32_t tilingPeriod);

/**
 * @summary Abstandsfunktion zur Berechnung der Entfernung zweier Punkte.
 * @param a Erster Punkt.
 * @param b Zweiter Punkt.
 */
double dist(vec3_t a, vec3_t b);

/**
 * @summary Führt Vektorenaddition mit zwei gegebenen Vektoren durch.
 * @param a Erster Vektor.
 * @param b Zweiter Vektor.
 */
vec3_t vec3Add(vec3_t a, vec3_t b);

/**
 * @summary Vektorensubtraktion.
 * @param a Erster Vektor.
 * @param b Zweiter Vektor.
 */
vec3_t vec3Sub(vec3_t a, vec3_t b);

/**
 * @summary Skalarmultiplikation eines Vektors mit einem Skalar.
 * @param a Der Basisvektor.
 * @param s Der Skalar.
 */
vec3_t vec3MultSc(vec3_t a, double s);

/**
 * @summary Führt eine lineare Interpolation zwischen den Werten zweier Vektoren
 * anhand einer Schrittweite durch.
 * @param a Erster Vektor.
 * @param b Zweiter Vektor.
 * @param t Schrittweite.
 */
vec3_t vec3Lerp(vec3_t a, vec3_t b, double t);

/**
 * @summary Clamping-Funktion für double.
 * @param a Der zu begrenzende Wert.
 * @param b Untere Grenze.
 * @param c Obere Grenze.
 */
double clampd(double a, double b, double c);

/**
 * @summary Simple smoothstep-Funktion.
 * @param a Start.
 * @param b Ende.
 * @param t Schritt.
 */
double smoothstep(double a, double b, double t);

/**
 * @summary Normalisiert die Bestandteile des gegebenen Vektors coord anhand von
 * max auf [0,1].
 * @param coord Der Koordinatenvektor.
 * @param max Die maximalen Werte für den Koordinatenvektor.
 */
vec3_t normcoord(vec3_t coord, vec3_t max);

/**
 * @summary Führt den gegebenen Noise-Algorithmus für ein Bild mit gegebener
 * Dimension eine bestimmte Anzahl aus.
 * @param nd Noise-Driver.
 * @param width Breite der Textur.
 * @param height Höhe der Textur.
 * @param depth Tiefe der Textur.
 * @param tilingPeriod Modulo für nahtlose Übergänge.
 * @param numRuns Anzahl der Erstellungsläufe.
 */
uint64_t runWithAvgMsMeasure(noisedriver nd, uint32_t width, uint32_t height,
							 uint32_t depth, uint32_t tilingPeriod,
							 uint32_t numRuns);

/**
 * @summary Perlin-Noise-Funktion im dreidimensionalen Raum.
 * @param p Der Punkt, für den der Noise-Wert ermittelt werden soll.
 * @param tilingPeriod Modulo für nahtlose Übergänge als Tile.
 */
double perlin3d(vec3_t p, uint32_t tilingPeriod);

/**
 * @summary Driver-Funktion für Perlin-Noise.
 * @param width Breite der Textur.
 * @param height Höhe der Textur.
 * @param depth Tiefe der Textur.
 * @param tilingPeriod Modulo für nahtlose Übergänge.
 */
void runPerlin3d(uint32_t width, uint32_t height, uint32_t depth,
				 uint32_t tilingPeriod);

/**
 * @summary Value-Noise-Funktion im dreidimensionalen Raum mit trilinearer
 *Interpolation zur Glättung.
 * @param p Der Punkt, für den der Noise-Wert ermittelt werden soll.
 * @param tilingPeriod Modulo für nahtlose Übergänge als Tile.
 */
double value3d_trilinear(vec3_t p, uint32_t tilingPeriod);

/**
 * @summary Driver-Funktion für Value-Noise mit trilinearer Interpolation.
 * @param width Breite der Textur.
 * @param height Höhe der Textur.
 * @param depth Tiefe der Textur.
 * @param tilingPeriod Modulo für nahtlose Übergänge.
 */
void runValue3dTrilinear(uint32_t width, uint32_t height, uint32_t depth,
						 uint32_t tilingPeriod);

/**
 * @summary Value-Noise-Funktion im dreidimensionalen Raum mit trikubischer
 * Interpolation zur Glättung
 * @param p Der Punkt, für den der Noise-Wert ermittelt werden soll.
 * @param tilingPeriod Modulo für nahtlose Übergänge als Tile.
 */
double value3d_tricubic(vec3_t p, uint32_t tilingPeriod);

/**
 * @summary Driver-Funktion für Value-Noise mit trikubischer Interpolation.
 * @param width Breite der Textur.
 * @param height Höhe der Textur.
 * @param depth Tiefe der Textur.
 * @param tilingPeriod Modulo für nahtlose Übergänge.
 */
void runValue3dTricubic(uint32_t width, uint32_t height, uint32_t depth,
						uint32_t tilingPeriod);

/**
 * @summary Worley-Noise-Funktion im dreidimensionalen Raum.
 * @param p Der Punkt, für den der Noise-Wert ermittelt werden soll.
 * @param tilingPeriod Modulo für nahtlose Übergänge als Tile.
 */
double worley3d(vec3_t p, uint32_t tilingPeriod);

/**
 * @summary Driver-Funktion für Worley-Noise.
 * @param width Breite der Textur.
 * @param height Höhe der Textur.
 * @param depth Tiefe der Textur.
 * @param scale Enthält die Skalierungswerte für den Algorithmus.
 */
void runWorley3d(uint32_t width, uint32_t height, uint32_t depth,
				 uint32_t tilingPeriod);

/**
 * @summary Führt fractional brownian motion (fBm) auf die Eingabekoordinaten
 * mithilfe der Noise-Funktion f und einer gegebenen Anzahl an Oktaven durch.
 * @param p Der Punkt, für den berechnet werden soll.
 * @param octaves Anzahl der zu verwendenden Oktaven.
 * @param lacunarity Beschreibt den Abstand, mit dem sich Frequenz und Amplitude
 * verändern.
 * @param frequency Die Frequenz der Bewegung.
 * @param h Der Hurst-Parameter, der die Weichheit der Fraktale bestimmt.
 * @param f Die zu verwendende Noise-Funktion.
 * @param tilingPeriod Modulo für nahtlose Übergänge als Tile.
 */
double fbm(vec3_t p, double octaves, double lacunarity, double frequency,
		   double h, noisefunc f, uint32_t tilingPeriod);

/**
 * @summary Führt domain warping mithilfe von fBm durch. Dabei werden die
 * Bestandteile der Eingabekoordinate [x, y] zunächst mit der Funktion f im fBm
 * verzerrt. Die Ausgabe der Funktion stellt die Anwendung von fBm auf die
 * verzerrten Eingabekoordinaten dar.
 * @param p Der Punkt, für den berechnet werden soll.
 * @param octaves Anzahl der zu verwendenden Oktaven.
 * @param lacunarity Beschreibt den Abstand, mit dem sich Frequenz und Amplitude
 * verändern.
 * @param frequency Die Frequenz der Bewegung.
 * @param h Der Hurst-Parameter, der die Weichheit der Fraktale bestimmt.
 * @param f Die zu verwendende Noise-Funktion.
 * @param tilingPeriod Modulo für nahtlose Übergänge als Tile.
 */
double warp(vec3_t p, double octaves, double lacunarity, double frequency,
			double h, noisefunc f, uint32_t tilingPeriod);
