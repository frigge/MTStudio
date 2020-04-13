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

vec2 cx_mul(vec2 cx_a, vec2 cx_b)
{
	return vec2(cx_a.x - cx_a.y*cx_b.y, cx_a.x*cx_b.y + cx_a.y);
}

vec2 compute_complex_intensity(float wavelength, float phase_shift, double len)
{
	float wave_mag = pow(10, 5);
	float inv_wave_mag = 1 / wave_mag;
	double lambda = double(wavelength * inv_wave_mag);
	float phase = float(mod(len, lambda) / lambda);
	phase *= 2. * PI;
	phase += phase_shift;

	return cx_exp(phase);
	// return cx.yx * vec2(1, -1) / (float(len) * float(lambda) * -1.f);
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

#ifdef WAVEFRONT_ACCUMULATION_BUFFER
DoublePointLight init_spectral_settings(uint      px_seed,
                                        ivec2     coord,
                                        ivec2     size,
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
	phase_shift = randFloat(phase_seed + RANDOM_PHASE) * settings.light.phase_range;

	mod(phase_shift, settings.light.phase_range);

	// float rand = randFloat(px_seed + RANDOM_WAVELENGTH_THETA) *
	//              settings.light.wavelength_deviation;
	if (settings.light.phase_samples == 0) phase_seed = px_seed;
	vec2 gauss2d = randNormal(ivec2(phase_seed + RANDOM_WAVELENGTH_THETA,
	                                phase_seed + RANDOM_WAVELENGTH_PHI)) *
	               settings.light.wavelength_deviation;
	float rand = gauss2d.x;

	DoublePointLight point_light;
	point_light.pos  = lights[0].pos.xyz;
	wavelength       = settings.light.wavelength_mean + rand;
	point_light.color =
	    wavelength_to_rgb(wavelength * 1000.f, length(lights[0].color));

	return point_light;
}

float accumulate_and_apply_complex_sample(ivec2 coord, vec2 new, vec4 oldCx, int phase_bin)
{
	new = (oldCx.rg * oldCx.a + new.rg) / (oldCx.a + 1.f);
	imageStore(WAVEFRONT_ACCUMULATION_BUFFER,
				coord,
				vec4(new, oldCx.b, oldCx.a + 1.f));

	bool bin_finished = settings.light.phase_samples == 0;
	if (!bin_finished &&
		(int(oldCx.a + 1) % settings.light.phase_samples) == 0) {
		bin_finished = true;
		imageStore(WAVEFRONT_ACCUMULATION_BUFFER,
					coord,
					vec4(vec2(0), oldCx.b + 1, 0));
	}
	return dot(new, new);
}
#endif // WAVEFRONT_ACCUMULATION_BUFFER
#endif // WAVE_OPTICS_MODULE
