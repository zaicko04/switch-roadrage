#version 460
layout(std140,binding=0) uniform Params { vec4 q[32]; };
layout(binding=0) uniform sampler2D map0;
layout(binding=1) uniform sampler2D map1;
layout(location=0) in vec4 raster;
layout(location=1) in vec4 uv;
layout(location=2) in float eyeZ; // R10: fog
layout(location=0) out vec4 pixel;
vec4 reg(int i,vec4 p,vec4 t,vec4 r){
    if(i==0)return p;
    if(i<4)return q[12+i];
    if(i==4)return t;
    if(i==5)return r;
    return vec4(i==6?1:0);
}
vec4 arg(int c,int a,vec4 p,vec4 t,vec4 r){
    vec4 v=reg(c/2,p,t,r);
    vec3 rgb=(c%2==0)?v.rgb:v.aaa;
    if(c>=12)rgb=vec3(c==15?0.:c==13?.5:1.);
    return vec4(rgb,reg(a,p,t,r).a);
}
float scale(float s){return s==3?.5:s==2?4.:s+1.;}
vec4 op(float mode,float s,vec4 a,vec4 b,vec4 c,vec4 d){
    if(mode<=1.)return (d+(mode==0.?1.:-1.)*mix(a,b,c))*scale(s);
    return d+c*(mode==15.?1.-step(.002,abs(a-b)):step(b+.002,a));
}
void main(){
    vec4 p=q[12];
    for(int i=0;i<int(q[11].z);++i){
        int j=16+4*i;
        vec4 cfg=q[j], settings=q[j+3];
        vec2 xy=cfg.y==1.?uv.zw:uv.xy;
        vec4 t=cfg.x==0.?texture(map0,xy):cfg.x==1.?texture(map1,xy):vec4(1);
        vec4 r=cfg.z==4.?raster:vec4(0);
        ivec4 x=ivec4(q[j+1]), y=ivec4(q[j+2]);
        vec4 a=arg(x.x,y.x,p,t,r),b=arg(x.y,y.y,p,t,r);
        vec4 c=arg(x.z,y.z,p,t,r),d=arg(x.w,y.w,p,t,r);
        p=clamp(vec4(op(settings.x,settings.y,a,b,c,d).rgb,
                     op(settings.z,settings.w,a,b,c,d).a),0.,1.);
    }
    int f=int(q[28].x);
    float a=round(p.a*255.), b=q[28].y;
    if(f==0||(f==1&&a>=b)||(f==2&&a!=b)||(f==3&&a>b)||(f==4&&a<=b)||
       (f==5&&a==b)||(f==6&&a<b)) discard;
    if(q[31].w!=0.){ // R10: GX linear fog on eye depth, as the Vita backend (after the alpha test)
        float k=clamp((eyeZ-q[30].z)/max(q[30].w-q[30].z,1e-4),0.,1.);
        p.rgb=mix(p.rgb,q[31].rgb,k);
    }
    pixel=p;
}
