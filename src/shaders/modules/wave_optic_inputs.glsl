#ifndef WAVE_OPTIC_INPUTS
#define WAVE_OPTIC_INPUTS

#ifndef WAVE_OPTIC_SETTINGS_BINDING
	#ifdef COMMON_SETTINGS_BINDING
		#define WAVE_OPTIC_SETTINGS_BINDING 2
	#else
		#define WAVE_OPTIC_SETTINGS_BINDING 1
	#endif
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

#define MAX_HOLOGRAM_POINTS 32

layout(binding = WAVE_OPTIC_SETTINGS_BINDING) uniform Settings
{
	vec4  hologram_pos[MAX_HOLOGRAM_POINTS];
	vec4  point_light_pos;
	vec4  slit_pos;
	float slit_width;
	float slit_height;
	float phase_range;
	int   phase_bins;
	int   phase_samples;
	float wavelength_mean;
	float wavelength_deviation;
	float importance_sampling;
	int   n_hologram_points;
}
settings;

#endif // WAVE_OPTIC_INPUTS
