#version 460
// R18 GPU test (PORT_GPUTEST=tex): one texture read times the vertex colour, no TEV program.
// Measures the texture reads apart from the TEV program. Not for play.
layout(binding=0) uniform sampler2D map0;
layout(location=0) in vec4 raster;
layout(location=1) in vec4 uv;
layout(location=0) out vec4 pixel;
void main(){ pixel=texture(map0,uv.xy)*raster; }
