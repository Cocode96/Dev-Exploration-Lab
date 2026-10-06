cbuffer Constants : register(b0) {
    row_major float4x4 world;
    row_major float4x4 currentVP;
    row_major float4x4 previousWorld;
    row_major float4x4 previousVP;
    float4 parameters;
    float4 eye;
    float4 display;
    float4 jitter;
};
Texture2D colorMap : register(t0);
Texture2D motionMap : register(t1);
Texture2D historyMap : register(t2);
SamplerState linearClamp : register(s0);
struct Input {float3 position:POSITION; float3 previous:POSITION1; float3 normal:NORMAL; float2 uv:TEXCOORD;};
struct Interpolated {float4 position:SV_Position; float4 current:TEXCOORD0; float4 previous:TEXCOORD1; float3 normal:NORMAL; float2 uv:TEXCOORD2; float3 worldPosition:TEXCOORD3;};
Interpolated VSMain(Input v) {
    Interpolated o;
    float4 p=mul(float4(v.position,1),world);
    o.position=o.current=mul(p,currentVP);
    o.previous=mul(mul(float4(v.previous,1),previousWorld),previousVP);
    o.normal=normalize(mul(float4(v.normal,0),world).xyz);
    if(v.uv.x < -3) o.position.z=o.position.w*.999999;
    o.uv=v.uv; o.worldPosition=p.xyz;
    return o;
}
struct GBuffer {float4 color:SV_Target0; float4 motion:SV_Target1;};
float3 sky_color(float3 direction) {
    float h=saturate(normalize(direction).y);
    float3 color=lerp(float3(.67,.77,.81),float3(.22,.44,.70),pow(h,.55));
    float sun=pow(saturate(dot(normalize(direction),normalize(float3(-.4,.65,-.5)))),180);
    return color + float3(.6,.48,.25)*sun;
}
GBuffer PSMain(Interpolated v) {
    GBuffer o;
    float3 color=colorMap.Sample(linearClamp,v.uv).rgb;
    bool sky=v.uv.x < -3;
    bool mountain=v.uv.x < -1 && !sky;
    if (sky) color=sky_color(v.worldPosition-eye.xyz);
    else if (mountain) {
        float height=v.worldPosition.y;
        color=lerp(float3(.19,.34,.23),float3(.43,.46,.43),saturate((height-6)/14));
        color=lerp(color,float3(.76,.80,.78),saturate((height-22)/5));
    }
    else if (v.worldPosition.y < -0.03) {
        float2 p=v.worldPosition.xz;
        bool road=abs(p.x)<5.6 || abs(abs(p.x)-24)<2.4 || abs(abs(p.y)-9)<2.4 || abs(abs(p.y)-27)<2.4;
        color=road ? float3(.30,.34,.38) : float3(.29,.48,.26);
        if (road && abs(p.x)<.08 && frac(p.y*.16)<.5) color=float3(.85,.8,.57);
        if (!road && (abs(frac(p.x*.4)-.5)>.48 || abs(frac(p.y*.4)-.5)>.48)) color*=.96;
    }
    float light=.48+.52*saturate(dot(normalize(v.normal),normalize(float3(-.4,.8,-.3))));
    float distance=length(v.worldPosition-eye.xyz);
    float fog=1-exp(-max(0,distance-25)*.008);
    o.color=float4(sky ? color : lerp(color*light,sky_color(v.worldPosition-eye.xyz),fog),1);
    float2 currentUV=v.current.xy/v.current.w*float2(.5,-.5)+.5;
    float2 previousUV=v.previous.xy/v.previous.w*float2(.5,-.5)+.5;
    o.motion=float4(previousUV-currentUV,sky ? 1000:v.previous.w,sky ? 1000:v.current.w);
    return o;
}
struct Fullscreen {float4 position:SV_Position; float2 uv:TEXCOORD;};
Fullscreen FullscreenVS(uint id:SV_VertexID) {
    Fullscreen o; o.uv=float2((id<<1)&2,id&2); o.position=float4(o.uv*float2(2,-2)+float2(-1,1),0,1); return o;
}
float4 PostPS(Fullscreen v):SV_Target {
    if(display.x==5) return float4(historyMap.SampleLevel(linearClamp,v.uv,0).rgb,1);
    float3 current=colorMap.SampleLevel(linearClamp,v.uv,0).rgb;
    int2 texel=min(int2(v.uv*display.yz),int2(display.yz)-1);
    float4 motion=motionMap.Load(int3(texel,0));
    float2 previousUV=v.uv+(parameters.y>.5 ? motion.xy:0);
    float4 history=historyMap.SampleLevel(linearClamp,previousUV,0);
    bool bounds=all(previousUV>=0) && all(previousUV<=1);
    bool depth=motion.z>0 && abs(history.a-motion.z)<max(.12,motion.z*.015);
    bool valid=parameters.w<.5 && bounds && (parameters.z<.5 || depth);
    int mode=(int)display.x;
    if(mode==1) {float d=saturate(motion.w/60);return float4(d,d,d,1);}
    if(mode==2) {
        // Separate sample-grid movement from surface movement only in the visualization.
        float2 diagnosticMotion=motion.xy-(jitter.z>.5 ? float2(0,0):jitter.xy);
        float2 pixels=motion.w>0 ? diagnosticMotion*float2(640,360):float2(0,0);
        float magnitude=length(pixels);
        if(magnitude<.001) return float4(.5,.5,.5,1);
        float angle=atan2(-pixels.y,pixels.x)/6.2831853;
        float3 hue=saturate(abs(frac(angle+float3(0,2.0/3,1.0/3))*6-3)-1);
        float strength=saturate(magnitude/display.w);
        return float4(lerp(float3(.5,.5,.5),hue,strength),1);
    }
    if(mode==3) return valid ? float4(current*.45,1) : float4(1,.16,.07,1);
    if(mode==4) return float4(current,1);
    return float4(lerp(current,history.rgb,valid ? parameters.x:0),motion.w);
}
