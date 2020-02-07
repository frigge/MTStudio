#ifndef PI
#define PI 3.1415926535
#endif

const int RANDOM_PHASE_BIN        = 0;
const int RANDOM_SLIT             = 1;
const int RANDOM_SLIT_POS_X       = 2;
const int RANDOM_SLIT_POS_Y       = 3;
const int RANDOM_WAVELENGTH_THETA = 4;
const int RANDOM_WAVELENGTH_PHI   = 5;
const int N_RANDOM_DIMENSIONS     = 6;

const int RANDOM_PHASE            = 0;
const int RANDOM_PHASE_PIXEL_X    = 1;
const int RANDOM_PHASE_PIXEL_Y    = 2;
const int RANDOM_PHASE_DIMENSIONS = 3;

#define MAX_PHASE_BINS 32

struct DoubleSlitSettings {
	vec4  point_light_pos;
	vec4  slit_pos;
	float slit_width;
	float slit_height;
	float phase_range;
	int   phase_bins;
	int   phase_samples;
	float wavelength_mean;
	float wavelength_deviation;
	float light_intensity;
	int   s;
	int   wavelength_magnitude;
};

vec3 random_sample_circular_slit(ivec3 seed,
                                 vec4  slit_pos,
                                 vec2  slit_size)
{
	vec3 slit_center = slit_pos.xyz;

	vec2 xi = vec2(haltonFloat(0, seed.x), haltonFloat(1, seed.y));
	float phi      = 2 * PI * xi.x;
	float sinTheta = sqrt(1.f - xi.y);

	return slit_center +
	       vec3((vec2(sinTheta * cos(phi), sinTheta * sin(phi)) - vec2(0.5)) *
	                slit_size,
	            0);
}

dvec3 random_sample_rectangular_slit(ivec3 seed, vec4 slit_pos, vec2 slit_size)
{
	vec3  slit_center = slit_pos.xyz;

	return slit_center +
	       vec3((vec2(haltonFloat(0, seed.x), haltonFloat(1, seed.y)) -
	             vec2(0.5)) *
	            slit_size, 0.f);
}

float random_phase_shift(int seed, float phase_range)
{
	return randFloat(seed) * phase_range;
}

vec2 compute_complex_intensity(in const DoubleSlitSettings settings,
                               float                       wavelength,
                               float                       phase_shift,
                               double                      len)
{
	float wave_mag = pow(10, settings.wavelength_magnitude - 1);
	float inv_wave_mag = 1 / wave_mag;
	double lambda = double(wavelength * inv_wave_mag);
	float phase = float(mod(len, lambda) / lambda);
	phase *= 2. * PI;

	return vec2(cos(phase), sin(phase)) / float(len);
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
