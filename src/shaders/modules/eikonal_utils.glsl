vec2 compute_wavefront_size(vec3 bbmin, vec3 bbmax)
{
	float volume_radius = distance(bbmin, bbmax) * 0.5f;
	return vec2(volume_radius) * 2.f;
}
