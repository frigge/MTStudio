#ifndef WAVE_OPTICS_MODULE
#define WAVE_OPTICS_MODULE
#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif
#include "random.glsl"
#include "shading.glsl"

const int RANDOM_PHASE_BIN        = 0;
const int RANDOM_APERTURE_POS_X   = 1;
const int RANDOM_APERTURE_POS_Y   = 2;
const int RANDOM_WAVELENGTH_THETA = 3;
const int RANDOM_WAVELENGTH_PHI   = 4; 
const int N_RANDOM_DIMENSIONS     = 5;

const int RANDOM_PHASE            = 0;
const int RANDOM_PHASE_PIXEL_X    = 1;
const int RANDOM_PHASE_PIXEL_Y    = 2;
const int RANDOM_PHASE_DIMENSIONS = 3;

struct Aperture
{
	mat4  trans;
	float width;
	float height;
	float importance_sampling;
};

struct SpectralSettings
{
	float phase_range;
	int   phase_bins;
	int   phase_samples;
	int   wave_magnitude;
	int   wave_samples;
};

struct SpectralLight
{
	float wavelength_mean; 
	float wavelength_deviation;
};

vec3 sample_rectangle(vec2 sample_pos, vec2 aperture_size)
{
	return vec3((sample_pos - vec2(0.5)) * aperture_size, 0.f);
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

float sine_lookup[] = {0.0,
                       0.9510565162951535,
                       0.5877852522924732,
                       -0.587785252292473,
                       -0.9510565162951536};

vec2 cx_exp_lookup(float x)
{
	float one_over_2pi = 1.f / (2.f * PI);
	float k_sin = fract(x * one_over_2pi);
	float k_cos = fract((x + PI * 0.5f) * one_over_2pi);

	return vec2(sine_lookup[int(k_cos * 5)], sine_lookup[int(k_sin * 5)]);
}

vec2 cx_mul(vec2 cx_a, vec2 cx_b)
{
	return vec2(cx_a.x * cx_b.x - cx_a.y * cx_b.y, cx_a.x * cx_b.y + cx_b.x * cx_a.y);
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

int compute_phase_bin(uint px_seed, SpectralSettings spectral_settings)
{
	float rand_phase_bin = randFloat(px_seed + RANDOM_PHASE_BIN);
	return int(rand_phase_bin * spectral_settings.phase_bins);
}

vec2 cx_interpolate(vec2 a, vec2 b, float alpha)
{
	float la = length(a);
	float lb = length(b);

	if (la < 0.0001f) return b;
	if (lb < 0.0001f) return a;
	vec2 na = a/la;
	vec2 nb = b/lb;

	vec3 c   = cross(vec3(na, 0), vec3(nb, 0));
	vec2 ref = mix(nb, na, (sign(c.z) + 1) * 0.5f);

	float costheta = acos(dot(na, nb));
	if (isnan(costheta) || isinf(costheta)) return vec2(0);

	vec2 ret = cx_mul(ref, cx_exp(costheta * alpha)) *
	       mix(la, lb, alpha);
	if (any(isnan(ret)) || any(isinf(ret))) return vec2(0);
	return ret;
}

ivec2 clamp_to_size(ivec2 coord, ivec2 size)
{
	return ivec2(max(0, min(coord.x, size.x - 1)), max(0, min(coord.y, size.y - 1)));
}

vec2 cx_texture(sampler2D img, vec2 uv, int mipmap_level)
{
	ivec2 size = ivec2(textureSize(img, mipmap_level));
	ivec2 coord = ivec2(uv * size);
	vec2 alpha = uv * size - vec2(coord);

	vec2 a = cx_interpolate(
	    texelFetch(img, clamp_to_size(coord + ivec2(0, 0), size), mipmap_level)
	        .rg,
	    texelFetch(img, clamp_to_size(coord + ivec2(1, 0), size), mipmap_level)
	        .rg,
	    alpha.x);
	vec2 b = cx_interpolate(
	    texelFetch(img, clamp_to_size(coord + ivec2(0, 1), size), mipmap_level)
	        .rg,
	    texelFetch(img, clamp_to_size(coord + ivec2(1, 1), size), mipmap_level)
	        .rg,
	    alpha.x);
	return cx_interpolate(a, b, alpha.y);
}

void init_spectral_settings(uint             px_seed,
                            ivec2            coord,
                            ivec2            size,
                            vec4             oldCx,
                            SpectralSettings spectral_settings,
                            SpectralLight    spectral_light,
                            inout PointLight light,
                            out int          phase_bin,
                            out float        phase_shift,
                            out float        wavelength)
{
	uint phase_seed = computeSeed(phase_bin + int(oldCx.b), RANDOM_PHASE_DIMENSIONS, size);
	phase_shift = randFloat(phase_seed + RANDOM_PHASE) * spectral_settings.phase_range;

	mod(phase_shift, spectral_settings.phase_range);

	// float rand = randFloat(px_seed + RANDOM_WAVELENGTH_THETA) *
	//              settings.light.wavelength_deviation;
	if (spectral_settings.phase_samples == 0) phase_seed = px_seed;
	vec2 gauss2d = randNormal(ivec2(phase_seed + RANDOM_WAVELENGTH_THETA,
	                                phase_seed + RANDOM_WAVELENGTH_PHI)) *
	               spectral_light.wavelength_deviation;
	float rand = gauss2d.x;

	wavelength = spectral_light.wavelength_mean + rand;
	light.color = vec4(
	    wavelength_to_rgb_old(wavelength * 1000.f, length(light.color)), 1);
}

float apply_complex_sample(vec2 newValue, inout vec4 cx)
{
	newValue = (cx.rg * cx.a + newValue.rg) / (cx.a + 1.f);
	cx = vec4(newValue, cx.b, cx.a + 1.f);

	// bool bin_finished = settings.light.phase_samples == 0;
	// if (!bin_finished &&
	// 	(int(oldCx.a + 1) % settings.light.phase_samples) == 0) {
	// 	bin_finished = true;
	// 	imageStore(WAVEFRONT_ACCUMULATION_BUFFER,
	// 				coord,
	// 				vec4(vec2(0), oldCx.b + 1, 0));
	// }
	return dot(newValue, newValue);
}

//the naive method without any factors
vec2 compute_complex_intensity(float lambda, float phase_shift, vec3 n, vec3 l)
{
	float len = length(l);
	float phase = len / lambda;
	phase *= 2. * PI;
	phase += phase_shift;

	return cx_exp(phase) * dot(n, l / len);
	// return cx_exp_lookup(phase);
}

dvec2 d_compute_complex_intensity(double lambda, double phase_shift, dvec3 n, dvec3 l)
{
	double len = length(l);
	double phase = len / lambda;
	phase *= 2. * PI;
	phase += phase_shift;

	return cx_exp(float(mod(phase, 2. * PI))) * dot(n, l / len);
	// return cx_exp_lookup(phase);
}

dvec2 free_space_propagation(dvec3 light_holo, double lambda)
{
	double l1 = length(light_holo);
	return cx_exp(float(mod(l1 * 2 * PI /lambda, 2. * PI))) / l1;
}

dvec2 obj_wavefront_fk(dvec3 obj_light, dvec3 obj_holo, dvec3 normal, double lambda)
{
	// this assumes that there is no backfacing wrt. to the normal
	// (3.19) in Muffoletto https://core.ac.uk/download/pdf/217395775.pdf
	// positive sign because of faceforward obj_holo
	double l1 = length(obj_light);
	double l2 = length(obj_holo);

	return cx_exp(float(mod((l1 + l2) * 2 * PI / lambda, 2. * PI))) * 
	       0.5 * (dot(normal, normalize(obj_light)) + 
		   		  dot(normal, normalize(obj_holo))) /
	       (l1 * l2);
}

dvec2 obj_wavefront_rs1(dvec3 obj_light, dvec3 obj_holo, dvec3 normal, double lambda)
{
	// this assumes that there is no backfacing wrt. to the normal
	// Intro to fourier optics
	double l1 = length(obj_light);
	double l2 = length(obj_holo);

	return cx_exp(float(mod((l1 + l2) * 2 * PI / lambda, 2. * PI))) *
	       dot(normal, normalize(obj_light)) / 
		   (l1 * l2);
}

dvec2 obj_wavefront_rs2(dvec3 obj_light, dvec3 obj_holo, dvec3 normal, double lambda)
{
	// this assumes that there is no backfacing wrt. to the normal
	// Intro to fourier optics
	// positive sign because of faceforward obj_holo
	double l1 = length(obj_light);
	double l2 = length(obj_holo);

	return cx_exp(float(mod((l1 + l2) * 2 * PI / lambda, 2. * PI))) *
	       dot(normal, normalize(obj_holo)) / 
		   (l1 * l2);
}

#endif // WAVE_OPTICS_MODULE
