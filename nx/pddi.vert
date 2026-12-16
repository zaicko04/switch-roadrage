#version 460
layout(location=0) in vec3 pos;
layout(location=1) in vec4 rgba;
layout(location=2) in vec2 uv0;
layout(location=3) in vec2 uv1;
layout(location=4) in vec3 nrm;
layout(std140,binding=0) uniform Params { vec4 q[32]; };
// R10: GX lighting of COLOR0 / ALPHA0 (nx/draw.h, NxLights).
layout(std140,binding=1) uniform Lights { vec4 l[50]; };
layout(location=0) out vec4 raster;
layout(location=1) out vec4 uv;
layout(location=2) out float eyeZ; // R10: fog

// attn * diffuse for light i (GX_DF_CLAMP), as the Vita backend's LightTerm().
float term(float fn,int i,vec3 p,vec3 n){
    vec3 lp=l[10+5*i].xyz, ld=l[11+5*i].xyz, la=l[12+5*i].xyz, lk=l[13+5*i].xyz;
    if(fn==0.){                       // GX_AF_SPEC
        vec3 L=normalize(lp);
        float a=dot(n,L)>=0.?max(0.,dot(n,ld)):0.;
        vec3 aa=vec3(1.,a,a*a);
        return max(0.,dot(la,aa))/dot(lk,aa);
    }else if(fn==1.){                 // GX_AF_SPOT
        vec3 L=lp-p;
        float d2=dot(L,L), d=sqrt(d2);
        L/=d;
        float a=max(0.,dot(L,ld));
        float r=max(0.,la.x+la.y*a+la.z*a*a)/dot(lk,vec3(1.,d,d2));
        return r*max(0.,dot(L,n));
    }
    return max(0.,dot(normalize(lp-p),n)); // GX_AF_NONE
}
// Channel c (0 COLOR0, 1 ALPHA0).
vec4 lit(int c,vec4 regMat,vec3 p,vec3 n){
    vec4 cfg=l[c];
    vec4 mat=cfg.z!=0.?rgba:regMat;
    if(cfg.x==0.) return mat;
    vec4 acc=cfg.y!=0.?rgba:l[6+c];
    for(int i=0;i<8;i++){
        if(l[2+2*c+(i>>2)][i&3]!=0.) acc+=term(cfg.w,i,p,n)*l[14+5*i];
    }
    return mat*clamp(acc,0.,1.);
}
void main(){
    vec4 P=vec4(pos,1);
    vec4 eye=vec4(dot(q[0],P),dot(q[1],P),dot(q[2],P),1);
    vec4 clip=vec4(dot(q[3],eye),dot(q[4],eye),dot(q[5],eye),dot(q[6],eye));
    clip.z+=clip.w;
    gl_Position=clip;
    eyeZ=-eye.z;
    vec4 a=vec4(q[11].x==0?uv0:uv1,0,1);
    vec4 b=vec4(q[11].y==0?uv0:uv1,0,1);
    uv=vec4(dot(q[7],a),dot(q[8],a),dot(q[9],b),dot(q[10],b));
    if(l[0].x==0. && l[1].x==0.){
        // unlit: as before R10 (register or vertex material)
        raster=vec4(q[30].x==0.?q[29].rgb:rgba.rgb,q[30].y==0.?q[29].a:rgba.a);
    }else{
        vec3 n=normalize(vec3(dot(q[0].xyz,nrm),dot(q[1].xyz,nrm),dot(q[2].xyz,nrm))+1e-12);
        raster=vec4(lit(0,l[8],eye.xyz,n).rgb,lit(1,l[9],eye.xyz,n).a);
    }
}
