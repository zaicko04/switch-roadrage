#version 460
layout(location=0) in vec3 pos;
layout(location=1) in vec4 rgba;
layout(location=2) in vec2 uv0;
layout(location=3) in vec2 uv1;
layout(std140,binding=0) uniform Params { vec4 q[32]; };
layout(location=0) out vec4 raster;
layout(location=1) out vec4 uv;
void main(){
    vec4 p=vec4(pos,1);
    vec4 eye=vec4(dot(q[0],p),dot(q[1],p),dot(q[2],p),1);
    vec4 clip=vec4(dot(q[3],eye),dot(q[4],eye),dot(q[5],eye),dot(q[6],eye));
    clip.z+=clip.w;
    gl_Position=clip;
    vec4 a=vec4(q[11].x==0?uv0:uv1,0,1);
    vec4 b=vec4(q[11].y==0?uv0:uv1,0,1);
    uv=vec4(dot(q[7],a),dot(q[8],a),dot(q[9],b),dot(q[10],b));
    raster=vec4(q[30].x==0.?q[29].rgb:rgba.rgb,q[30].y==0.?q[29].a:rgba.a);
}
