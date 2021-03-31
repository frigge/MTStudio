#ifndef CDF_IMAGES
#define CDF_IMAGES

#ifndef CDF_IMAGES_BINDING_SET
#define CDF_IMAGES_BINDING_SET 0
#endif

layout(set = CDF_IMAGES_BINDING_SET, binding = 0) uniform sampler2D pdf;
layout(set = CDF_IMAGES_BINDING_SET, binding = 1) uniform sampler2D cdf;

#endif
