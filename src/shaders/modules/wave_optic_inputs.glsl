#ifndef WAVE_OPTIC_INPUTS
#define WAVE_OPTIC_INPUTS
#extension GL_EXT_scalar_block_layout : enable

#ifndef WAVE_OPTIC_INPUTS_BINDING_OFFSET
	#ifdef COMMON_INPUTS_BINDING_OFFSET
		#define WAVE_OPTIC_INPUTS_BINDING_OFFSET 2
	#else
		#define WAVE_OPTIC_INPUTS_BINDING_OFFSET 1
	#endif
#endif

struct SpectralLightSettings
{
	int   phase_bins;
	int   phase_samples;
	int   wave_magnitude;

	float phase_range;
	float wavelength_mean;
	float wavelength_deviation;
};

#define MAX_HOLOGRAM_POINTS 32

layout(std430, binding = WAVE_OPTIC_INPUTS_BINDING_OFFSET) uniform Settings
{
	SpectralLightSettings light;

	vec4  hologram_pos[MAX_HOLOGRAM_POINTS];
	int   n_hologram_points;
	int   aperture_samples;
}
settings;

#endif // WAVE_OPTIC_INPUTS
