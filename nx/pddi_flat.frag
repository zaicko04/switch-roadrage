#version 460
// R18 GPU test (PORT_GPUTEST=flat): the vertex colour only. Measures what the frame costs without
// the TEV program and texture reads (vertex work, rasterisation, blending). Not for play.
layout(location=0) in vec4 raster;
layout(location=0) out vec4 pixel;
void main(){ pixel=raster; }
