#ifndef MICROFACET
#define MICROFACET

#ifndef MICROFACET_BINDING_SET
#define MICROFACET_BINDING_SET 0
#endif

layout(set = MICROFACET_BINDING_SET, binding = 0) uniform sampler2D normalMapTx;

#endif
