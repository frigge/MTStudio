#ifndef WAVE_OPTICS_MODULE
#define WAVE_OPTICS_MODULE
#ifndef PI
#define PI 3.1415926535
#endif
#include "random.glsl"

const int RANDOM_PHASE_BIN        = 0;
const int RANDOM_APERTURE_POS_X   = 1;
const int RANDOM_APERTURE_POS_Y   = 2;
const int RANDOM_WAVELENGTH_THETA = 3;
const int RANDOM_WAVELENGTH_PHI   = 4; const int N_RANDOM_DIMENSIONS     = 5;

const int RANDOM_PHASE            = 0;
const int RANDOM_PHASE_PIXEL_X    = 1;
const int RANDOM_PHASE_PIXEL_Y    = 2;
const int RANDOM_PHASE_DIMENSIONS = 3;

// vec3 random_sample_circular_slit(ivec3 seed,
//                                  vec4  slit_pos,
//                                  vec2  slit_size)
// {
// 	vec3 slit_center = slit_pos.xyz;

// 	vec2 xi = vec2(haltonFloat(0, seed.x), haltonFloat(1, seed.y));
// 	float phi      = 2 * PI * xi.x;
// 	float sinTheta = sqrt(1.f - xi.y);

// 	return slit_center +
// 	       vec3((vec2(sinTheta * cos(phi), sinTheta * sin(phi)) - vec2(0.5)) *
// 	                slit_size,
// 	            0);
// }

struct Aperture
{
	vec4  right;
	vec4  up;
	vec4  normal;
	vec4  pos;
	float width;
	float height;
	float importance_sampling;
};

dvec3 random_sample_rectangular_slit(vec2 sample_pos, vec2 slit_size)
{
	return vec3((sample_pos - vec2(0.5)) * slit_size, 0.f);
}

float random_phase_shift(int seed, float phase_range)
{
	return randFloat(seed) * phase_range;
}

float surface_phase_shift(float lambda, float hdotv, float hdotl)
{
	float k = 2.f * PI / lambda;
	return hdotv * hdotl * k; 
}

vec2 cx_exp(float x)
{
	return vec2(cos(x), sin(x));
}

float sine_lookup[] = {
0.0,
 0.06279051952931337,
 0.12533323356430426,
 0.1873813145857246,
 0.2486898871648548,
 0.3090169943749474,
 0.3681245526846779,
 0.42577929156507266,
 0.4817536741017153,
 0.5358267949789967,
 0.5877852522924731,
 0.6374239897486896,
 0.6845471059286886,
 0.7289686274214116,
 0.7705132427757893,
 0.8090169943749473,
 0.8443279255020151,
 0.8763066800438637,
 0.9048270524660196,
 0.9297764858882513,
 0.9510565162951535,
 0.9685831611286311,
 0.9822872507286886,
 0.9921147013144778,
 0.9980267284282716,
 1.0,
 0.9980267284282716,
 0.9921147013144779,
 0.9822872507286887,
 0.9685831611286311,
 0.9510565162951536,
 0.9297764858882515,
 0.9048270524660195,
 0.8763066800438635,
 0.844327925502015,
 0.8090169943749475,
 0.7705132427757893,
 0.7289686274214114,
 0.6845471059286888,
 0.6374239897486899,
 0.5877852522924732,
 0.535826794978997,
 0.4817536741017152,
 0.4257792915650729,
 0.36812455268467814,
 0.3090169943749475,
 0.24868988716485524,
 0.18738131458572457,
 0.12533323356430454,
 0.06279051952931358,
 1.2246467991473532e-16,
 -0.06279051952931335,
 -0.12533323356430429,
 -0.18738131458572477,
 -0.24868988716485457,
 -0.3090169943749473,
 -0.3681245526846779,
 -0.42577929156507227,
 -0.4817536741017154,
 -0.5358267949789964,
 -0.5877852522924727,
 -0.6374239897486896,
 -0.6845471059286884,
 -0.7289686274214116,
 -0.7705132427757894,
 -0.8090169943749473,
 -0.8443279255020153,
 -0.8763066800438636,
 -0.9048270524660198,
 -0.9297764858882515,
 -0.9510565162951535,
 -0.9685831611286312,
 -0.9822872507286887,
 -0.9921147013144778,
 -0.9980267284282716,
 -1.0,
 -0.9980267284282716,
 -0.9921147013144779,
 -0.9822872507286887,
 -0.9685831611286311,
 -0.9510565162951536,
 -0.9297764858882516,
 -0.9048270524660199,
 -0.8763066800438634,
 -0.844327925502015,
 -0.8090169943749476,
 -0.7705132427757896,
 -0.7289686274214121,
 -0.684547105928689,
 -0.6374239897486896,
 -0.5877852522924734,
 -0.5358267949789971,
 -0.4817536741017161,
 -0.425779291565073,
 -0.36812455268467786,
 -0.3090169943749476,
 -0.24868988716485535,
 -0.18738131458572468,
 -0.12533323356430465,
 -0.06279051952931326
};

vec2 cx_exp_lookup(float x)
{
	float k_sin = fract(x / (2.f * PI));
	float k_cos = fract((x + PI * 0.5f) / (2.f * PI));

	return vec2(sine_lookup[int(k_cos * 100)], sine_lookup[int(k_sin * 100)]);
}

vec2 cx_mul(vec2 cx_a, vec2 cx_b)
{
	// return vec2(cx_a.x - cx_a.y*cx_b.y, cx_a.x*cx_b.y + cx_a.y);
	return vec2(cx_a.x * cx_b.x - cx_a.y * cx_b.y, cx_a.x * cx_b.y + cx_b.x * cx_a.y);
}

vec2 compute_complex_intensity(float lambda, float phase_shift, float len)
{
	float phase = len / lambda;
	phase *= 2. * PI;
	phase += phase_shift;

	return cx_exp(phase);
}

float sinc(float x)
{
	float value = sin(x) / x;
	if (isnan(value)) return 1.f;
	return value;
}

// http://scienceworld.wolfram.com/physics/FraunhoferDiffractionRectangularAperture.html
float compute_rectangular_aperture_interference(vec3 dir, vec3 n, vec2 slit_size, float lambda)
{
	float a = slit_size.x * 0.5f;
	float b = slit_size.y * 0.5f;
	float k = 2.f * PI / lambda;
	float theta = acos(dot(normalize(vec3(dir.x, 0, dir.z)), n));
	float phi   = acos(dot(normalize(vec3(0, dir.y, dir.z)), n));
	float sinc_value1 = sinc(theta * k * a);
	float sinc_value2 = sinc(phi * k * b);
	return 16 * a * a * b * b * sinc_value1 * sinc_value1 * sinc_value2 * sinc_value2;
}

float compute_frauenhofer_diffraction(vec3 dir, vec3 n, vec2 slit_size, float lambda)
{
	return compute_rectangular_aperture_interference(dir, n, slit_size, lambda);
}

float gaussian(float x, float alpha, float mu, float sigma1, float sigma2)
{
  float squareRoot = (x - mu)/(x < mu ? sigma1 : sigma2);
  return alpha * exp( -(squareRoot * squareRoot)/2 );
}

vec3 xyzFromWavelength(float wavelength)
{
	vec3 xyz;
	xyz[0] = gaussian(wavelength, 1.056, 5998, 379, 310) +
	         gaussian(wavelength, 0.362, 4420, 160, 267) +
	         gaussian(wavelength, -0.065, 5011, 204, 262);

	xyz[1] = gaussian(wavelength, 0.821, 5688, 469, 405) +
	         gaussian(wavelength, 0.286, 5309, 163, 311);

	xyz[2] = gaussian(wavelength, 1.217, 4370, 118, 360) +
	         gaussian(wavelength, 0.681, 4590, 260, 138);
	return xyz;
}

vec3 wavelength_to_rgb(float wavelength, float intensity)
{
    mat3 conversion = mat3(vec3(0.41847, -0.091169, 0.00092090),
                           vec3(-0.15866, 0.25243, -0.0025498),
                           vec3(-0.082835, 0.015708, 0.17860));
	return (conversion * xyzFromWavelength(wavelength)) * intensity;
}

vec3 hsv2rgb(vec3 c)
{
  vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
  vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
  return c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}

float wavelength_to_hue(float wavelength)
{
	return (650.f - wavelength) / (650.f - 475.f);
}

vec3 wavelength_to_rgb_old(float wavelength, float intensity)
{
	return hsv2rgb(vec3(wavelength_to_hue(wavelength), 1.f, intensity));
}

#ifdef WAVEFRONT_ACCUMULATION_BUFFER
PointLight init_spectral_settings(uint  px_seed,
                                  ivec2 coord,
                                  ivec2 size,
                                  out vec4  oldCx,
                                  out int   phase_bin,
                                  out float phase_shift,
                                  out float wavelength)
{
	float rand_phase_bin = randFloat(px_seed + RANDOM_PHASE_BIN);
	phase_bin   = int(rand_phase_bin * settings.light.phase_bins);

	oldCx = vec4(0);
	if (commonState.s > 0)
		oldCx = imageLoad(WAVEFRONT_ACCUMULATION_BUFFER, coord);

	uint phase_seed = computeSeed(phase_bin + int(oldCx.b), RANDOM_PHASE_DIMENSIONS, size);
	phase_shift = randFloat(phase_seed + RANDOM_PHASE) * spectral_lights[0].phase_range;

	mod(phase_shift, spectral_lights[0].phase_range);

	// float rand = randFloat(px_seed + RANDOM_WAVELENGTH_THETA) *
	//              settings.light.wavelength_deviation;
	if (settings.light.phase_samples == 0) phase_seed = px_seed;
	vec2 gauss2d = randNormal(ivec2(phase_seed + RANDOM_WAVELENGTH_THETA,
	                                phase_seed + RANDOM_WAVELENGTH_PHI)) *
	               spectral_lights[0].wavelength_deviation;
	float rand = gauss2d.x;

	PointLight point_light;
	point_light.pos  = lights[0].pos;
	wavelength       = spectral_lights[0].wavelength_mean + rand;
	point_light.color =
	    vec4(wavelength_to_rgb_old(wavelength * 1000.f, length(lights[0].color)), 1);

	return point_light;
}

float accumulate_and_apply_complex_sample(ivec2 coord, vec2 new, vec4 oldCx, int phase_bin)
{
	new = (oldCx.rg * oldCx.a + new.rg) / (oldCx.a + 1.f);
	imageStore(WAVEFRONT_ACCUMULATION_BUFFER,
				coord,
				vec4(new, oldCx.b, oldCx.a + 1.f));

	// bool bin_finished = settings.light.phase_samples == 0;
	// if (!bin_finished &&
	// 	(int(oldCx.a + 1) % settings.light.phase_samples) == 0) {
	// 	bin_finished = true;
	// 	imageStore(WAVEFRONT_ACCUMULATION_BUFFER,
	// 				coord,
	// 				vec4(vec2(0), oldCx.b + 1, 0));
	// }
	return dot(new, new);
}

#endif // WAVEFRONT_ACCUMULATION_BUFFER
#endif // WAVE_OPTICS_MODULE
