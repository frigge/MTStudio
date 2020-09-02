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

struct SpectralSettings
{
	int   phase_bins;
	int   phase_samples;
	int   wave_magnitude;
};

struct SpectralLight
{
	float phase_range;
	float wavelength_mean; 
	float wavelength_deviation;
};

#endif // WAVE_OPTIC_INPUTS
