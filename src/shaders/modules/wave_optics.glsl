#ifndef PI
#define PI 3.1415926535
#endif

vec3 random_sample_circular_slit(ivec3 seed,
                                 float slit_dist,
                                 vec4  slit_pos,
                                 vec2  slit_size,
                                 int   n_slits)
{
	float half_dist = slit_dist * 0.5f;
	float total_width = slit_size.x * n_slits + slit_dist * (n_slits - 1);

	uint slitIdx     = randInt(seed.z, 0, n_slits);
	vec3 slit_center = vec3((slit_size.x - total_width) * 0.5f, 0, 0) + slit_pos.xyz;
	slit_center.x += slitIdx * (slit_size.x + slit_dist);

	vec2 xi = vec2(haltonFloat(0, seed.x), haltonFloat(1, seed.y));
	// vec2 xi = vec2(randFloat(seed.x), randFloat(seed.y));
	float phi      = 2 * PI * xi.x;
	float sinTheta = sqrt(1.f - xi.y);

	return slit_center +
	       vec3((vec2(sinTheta * cos(phi), sinTheta * sin(phi)) - vec2(0.5)) *
	                slit_size,
	            0);
}

vec3 random_sample_rectangular_slit(
    ivec3 seed, float slit_dist, vec4 slit_pos, vec2 slit_size, int n_slits)
{
	float half_dist = slit_dist * 0.5f;
	float total_width = slit_size.x * n_slits + slit_dist * (n_slits - 1);

	uint  slitIdx     = randInt(seed.z, 0, n_slits);
	vec3  slit_center = vec3((slit_size.x - total_width) * 0.5f, 0, 0) + slit_pos.xyz;
	slit_center.x += slitIdx * (slit_size.x + slit_dist);

	return slit_center +
	       vec3((vec2(haltonFloat(0, seed.x), haltonFloat(1, seed.y)) - vec2(0.5)) *
	           slit_size, 0);
}

float random_phase_shift(int seed, float phase_range)
{
	return randFloat(seed) * phase_range;
}

const int APERTURE_TYPE_RECTANGLE = 0;
const int APERTURE_TYPE_ELIPSE    = 1;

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
	float dist;
	float slit_width;
	float slit_height;
	int   n_slits;
	float phase_range;
	int   phase_bins;
	int   phase_samples;
	float wavelength_mean;
	float wavelength_deviation;
	float light_intensity;
	int   s;
	int   wavelength_magnitude;
	int   aperture_type;
};

vec2 compute_complex_intensity(in const DoubleSlitSettings settings,
                               ivec3                       slit_seed,
                               vec3                        n,
                               float                       wavelength,
                               vec2                        slit_size,
                               float                       phase_shift,
                               PointLight                  point_light,
                               vec3                        hitp)
{
	Light l1 = standard_light(point_light, hitp);
	vec3  slit_p;

	float wave_mag = pow(10, settings.wavelength_magnitude - 1);
	float inv_wave_mag = 1 / wave_mag;
	float lambda = wavelength * inv_wave_mag;
	float k = 2.f * PI / lambda;
	switch (settings.aperture_type) {
	case APERTURE_TYPE_RECTANGLE:
		slit_p = random_sample_rectangular_slit(
		    slit_seed,
		    settings.dist,
		    settings.slit_pos,
		    slit_size,
		    settings.n_slits);
		break;
	case APERTURE_TYPE_ELIPSE:
		slit_p = random_sample_circular_slit(
		    slit_seed,
		    settings.dist,
		    settings.slit_pos,
		    slit_size,
		    settings.n_slits);
		break;
	default: break;
	}

	Light l2  = standard_light(PointLight(slit_p, point_light.color), hitp);
	if (l2.dir.w < 0.1f) return vec2(0);
	float len = distance(slit_p, point_light.pos);
	len += l2.dir.w;

	float dphase = k * len;
	dphase += phase_shift;

	float phase = float(mod(dphase, 2 * PI));
	vec2  amplitude = vec2(cos(phase), sin(phase));
	float inclination =
	    // 0.5f * (1 + dot(normalize(slit_p - point_light.pos), l2.dir.xyz));
	    0.5f * (1 + dot(normalize(hitp - slit_p), n));
	amplitude *= inclination;
	amplitude *= 1.f / (l1.dir.w * l2.dir.w);
	// amplitude *= vec2(1, -1 / lambda);

	vec2 cx = vec2(0);
	// cx = amplitude;
	cx = lambert(l2, n) * amplitude;
	return cx;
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
