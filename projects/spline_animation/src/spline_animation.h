#pragma once

struct Keyframe
{
	enum TangentMode
	{
		FREE,
		SYMMETRIC,
		LINE
	};

	uint32_t key;
	uint32_t tangent_start;
	uint32_t tangent_end;
	TangentMode mode{FREE};
};

enum class AnimationDataType
{
	TRANSFORMATION,
	BUFFER
};

struct Animation
{
	void add(float t, float v);
	void remove(size_t idx);
	void insert(glm::vec2 p);
	float eval(float time) const;
	float start() const;
	float end() const;
	float relative_t(float t_abs) const;

	Array<Keyframe>  keyframes;
	Array<glm::vec2> points;
	String           name;

	AnimationDataType type{AnimationDataType::TRANSFORMATION};
	uint32_t          idx{~0u};
	size_t            buffer_offset{0};
};

using AnimationData = Array<Animation>;
