#pragma once
namespace dl::shaders {
constexpr auto worldVert = R"glsl(#version 330 core
layout(location=0)in vec3 pos;
layout(location=1)in vec3 normal;
layout(location=2)in vec2 tex;
layout(location=3)in vec3 color;
layout(location=4)in float mat;
uniform mat4 model,vp,lightVP;
uniform vec3 tint;
out vec3 P,N,C,S;
out vec2 UV;
flat out int M;
void main(){
    vec4 v=model*vec4(pos,1.);
    gl_Position=vp*v;
    P=v.xyz;N=mat3(model)*normal;
    C=color*tint;UV=tex;M=int(mat+.1);
    S=(lightVP*v).xyz*.5+.5;
}
)glsl";
constexpr auto depthVert = R"glsl(#version 330 core
layout(location=0)in vec3 pos;
uniform mat4 model,vp;
void main(){gl_Position=vp*model*vec4(pos,1.);}
)glsl";
constexpr auto depthFrag = R"glsl(#version 330 core
void main(){}
)glsl";
constexpr auto worldFrag = R"glsl(#version 330 core
in vec3 P,N,C,S;in vec2 UV;flat in int M;
out vec4 color;
uniform vec3 eye,sun,source;
uniform sampler2DArray mats;
uniform sampler2D typeTex,aoMap;
uniform sampler2DShadow depthTex;
uniform float hand,flash,energy,quality,lighting;
uniform vec3 flood[10];
float sat(float f){return clamp(f,0.,1.);}
float visibility(vec3 n){
    if(hand>.5)return 1.;
    vec2 distEdge=abs(S.xy-.5);
    float a=smoothstep(.415,.498,max(distEdge.x,distEdge.y));
    if(a>.999)return 1.;
    vec2 px=1./vec2(textureSize(depthTex,0));
    vec3 t=S-vec3(0,0,max(.000065,.64*px.x*(1.-dot(n,sun))));
    if(quality<.5)return mix(texture(depthTex,t),1.,a);
    vec3 s=vec3(px*.68,0.);
    float v=texture(depthTex,t+s)+texture(depthTex,t-s);
    s.x=-s.x;
    v+=texture(depthTex,t+s)+texture(depthTex,t-s);
    return mix(v*.25,1.,a);
}
void main(){
    vec3 toEye=eye-P;float dist=length(toEye);
    vec3 V=toEye/dist;
    vec3 n=N*inversesqrt(max(dot(N,N),1.e-12));
    vec4 tx=texture(mats,vec3(UV,float(min(M,14))));
    float ao=1.;
    if(P.z<1.6&&hand<.5){
        float plane=texture(aoMap,(P.xy+vec2(40.,5.))/vec2(80.,160.)).r;
        float amount=(1.-smoothstep(.01,1.4,P.z));
        ao=mix(1.,plane,amount*mix(.7,1.,max(n.z,0.)));
    }
    vec3 c;
    if(M==15||M==17){
        c=C*1.7;
    }else{
        float vis=visibility(n);
        vec3 t=abs(n.z)>.7?vec3(1,0,0):(abs(n.y)>.7?vec3(1,0,0):vec3(0,1,0));
        vec3 b=abs(n.z)>.7?vec3(0,1,0):vec3(0,0,1);
        float bump=quality<.5?.08:.32;
        n=normalize(n+bump*(t*(tx.g-.5)+b*(tx.b-.5)));
        float ndl=max(0.,dot(n,sun));
        vec3 H=normalize(V+sun);
        float spec=pow(max(.0,dot(n,H)),M==13?96.:32.)*tx.a;
        float rim=pow(1.-sat(dot(V,n)),4.);
        float hemi=n.z*.5+.5;
        vec3 ambient=mix(vec3(.49,.372,.302),vec3(.58,.697,.78),hemi);
        ambient+=vec3(.072,.05,.035)*max(0.,-n.y);
        vec3 direct=vec3(.81,.637,.44)*(ndl*vis);
        vec3 albedo=C*(tx.r/.66);
        if(M==16)albedo=C;
        vec3 glint=vec3(1.,.82,.55);
        if(lighting<.5){
            ambient=mix(vec3(.42,.29,.23),vec3(.75,.568,.411),hemi);
            direct=vec3(.92,.381,.17)*(ndl*vis);
            glint=vec3(1.,.54,.24);
        }else if(lighting>1.5){
            ambient=mix(vec3(.138,.177,.224),vec3(.235,.346,.49),hemi);
            direct=vec3(.19,.294,.452)*(ndl*vis);
            glint=vec3(.484,.68,.93);
            if(hand<.5){
                // Short ranges keep the warm pools separate from the blue moonlight.
                for(int i=0;i<10;i++){
                    vec3 l=flood[i]-P;
                    float d2=dot(l,l);
                    if(d2>201.)continue;
                    vec3 dir=l*inversesqrt(d2+.001);
                    float nd=max(0.,dot(n,dir));
                    float strength=max(0.,1.-.00498*d2);
                    strength*=strength;
                    vec3 lamp=i<8?vec3(1.46,.888,.444):i==8?vec3(.45,.466,.431):vec3(.24,.68,.832);
                    direct+=lamp*(.15+nd)*strength;
                    direct+=lamp*(tx.a*strength*pow(max(0.,dot(reflect(-dir,n),V)),17.));
                }
            }else ambient+=vec3(.069,.104,.123);
        }
        c=albedo*(ambient+direct)*ao;
        c+=glint*(spec*vis*1.28);
        c+=rim*tx.a*vec3(.31,.39,.47);
        if(M==13||M==18){
            vec3 R=reflect(-V,n);
            c+=mix(vec3(.19,.112,.051),vec3(.32,.46,.51),smoothstep(-.05,.12,R.z))*(rim+.15)*(lighting>1.5?.48:1.);
            c+=pow(max(dot(R,sun),0.),35.)*vec3(1.,.7,.43);
        }
        if(hand>.5){
            vec3 L=normalize(vec3(-.6,-.3,.83));
            float sheen=pow(max(dot(reflect(-V,n),L),0.),8.);
            c+=albedo*(.16+.15*max(0.,n.z))+vec3(.5,.58,.66)*tx.a*sheen*.86;
            c+=vec3(1.,.52,.24)*flash*sat(.65+P.y)*sat(n.y+.68)*.7;
        }else if(energy>.0){
            vec3 l=source-P;
            c+=energy*vec3(1.,.56,.22)*(max(.0,dot(n,normalize(l)))+.13)/(1.+dot(l,l)*.36);
        }
    }
    if(M==16||M==17){
        float a=texture(typeTex,UV).r;
        if(a<.49)discard;
    }
    if(hand<.5){
        float g=max(0.,dot(-V,sun));
        float z=smoothstep(20.,80.,P.z);
        float fog=1.-exp(-max(0.,dist-4.)*(.0068+.0017*z));
        vec3 air=mix(vec3(.885,.755,.618),vec3(1.18,.89,.59),pow(g,4.));
        if(lighting>1.5){
            air=mix(vec3(.119,.197,.289),vec3(.247,.372,.542),pow(g,6.));
            fog=1.-exp(-max(0.,dist-5.)*.011);
            c=mix(c,air,fog)+vec3(.036,.072,.103)*pow(g,15.)*(.19+fog);
        }else if(lighting<.5){
            air=mix(vec3(.86,.535,.316),vec3(1.18,.697,.322),pow(g,4.));
            fog=1.-exp(-max(0.,dist-3.5)*.025);
            c=mix(c,air,fog)+vec3(.372,.16,.044)*pow(g,13.)*(.09+fog);
        }else{
            c=mix(c,air,fog);
            c+=vec3(.33,.193,.085)*pow(g,13.)*(.22+fog);
        }
    }
    color=vec4(c,1.);
}
)glsl";
constexpr auto fullVert = R"glsl(#version 330 core
out vec2 uv;
void main(){
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(uv*2.-1.,0.,1.);
}
)glsl";
constexpr auto skyFrag = R"glsl(#version 330 core
in vec2 uv;
out vec4 color;
uniform vec3 front,side,up,sun;
uniform float time,lighting;
float hash(vec2 p){
    vec3 p3=fract(vec3(p.xyx)*.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
float noise(vec2 p){
    vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
float fbm(vec2 p){
    mat2 r=mat2(1.67,1.25,-1.25,1.67);
    float a=0.;float f=.52;
    for(int i=0;i<6;i++){a+=f*noise(p);p=r*p;f*=.49;}
    return a;
}
void main(){
    vec2 a=uv*2.-1.;
    vec3 d=normalize(front+side*a.x+up*a.y);
    float s=clamp(dot(d,sun),0.,1.),z=max(d.z,0.);
    vec3 horizon=mix(vec3(.94,.811,.687),vec3(1.22,.844,.511),pow(s,3.));
    vec3 zenith=mix(vec3(.224,.433,.544),vec3(.44,.595,.654),pow(s,1.7));
    vec3 sky=mix(horizon,zenith,pow(1.-exp(-z*3.6),1.38));
    vec2 p=d.xy/(z+.075)*vec2(1.9,3.)+vec2(-time*.009,3.4);
    float clouds=fbm(p+fbm(p*2.3)*.5);
    float coverage=smoothstep(.41,.76,clouds)*smoothstep(0.,.22,z)*.78;
    vec3 cloud=mix(vec3(.75,.745,.71),vec3(1.04,.959,.84),smoothstep(.39,.65,clouds));
    sky=mix(sky,cloud,coverage);
    sky+=vec3(1.,.652,.328)*(.57*pow(s,12.)+.62*pow(s,100.)+1.22*pow(s,750.));
    sky+=vec3(1.6,1.3,.94)*smoothstep(.99971,.99981,s);
    if(lighting>1.5){
        vec3 night=mix(vec3(.162,.244,.364),vec3(.013,.044,.109),1.-exp(-z*4.2));
        vec2 starCoord=d.xy/(z+.89)*427.;
        vec2 center=fract(starCoord)-.5;
        float star=hash(floor(starCoord));
        float intensity=smoothstep(.975,1.,star)*(1.-smoothstep(.04,.32,length(center)));
        night+=vec3(.92,.97,1.)*intensity*smoothstep(.13,.58,z);
        sky=mix(night,mix(vec3(.043,.082,.131),vec3(.194,.263,.348),clouds),coverage*.86);
        sky+=vec3(.24,.45,.77)*(.321*pow(s,9.)+.47*pow(s,151.));
        float moon=smoothstep(.99916,.99926,s);
        sky+=vec3(.96,1.01,1.06)*moon*(.92+.24*noise(d.xy*112.));
    }else if(lighting<.5){
        vec3 haze=mix(vec3(.934,.569,.315),vec3(1.14,.694,.296),pow(s,4.));
        sky=mix(haze,vec3(.447,.302,.246),1.-exp(-z*2.8));
        sky=mix(sky,vec3(.96,.671,.42),coverage*.54);
        sky+=vec3(1.,.49,.18)*(.411*pow(s,8.)+.42*pow(s,116.));
        sky+=vec3(1.34,1.07,.674)*smoothstep(.99931,.99949,s);
    }
    color=vec4(sky,1.);
}
)glsl";
constexpr auto postFrag = R"glsl(#version 330 core
in vec2 uv;out vec4 color;
uniform sampler2D scene;
uniform float quality,damage,low,dark,flash,time;
float hash(vec2 p){
    vec3 p3=fract(vec3(p.xyx)*.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
float lum(vec3 v){return dot(v,vec3(.26,.61,.13));}
vec3 aa(vec3 center,vec2 px){
    vec3 a=textureLod(scene,uv-px,0.).rgb,b=textureLod(scene,uv+vec2(px.x,-px.y),0.).rgb;
    vec3 d=textureLod(scene,uv+px,0.).rgb,e=textureLod(scene,uv+vec2(-px.x,px.y),0.).rgb;
    float l1=lum(a),l2=lum(b),l3=lum(d),l4=lum(e),lc=lum(center);
    float lo=min(lc,min(min(l1,l2),min(l3,l4))),hi=max(lc,max(max(l1,l2),max(l3,l4)));
    if(hi-lo<max(.06,.12*hi))return center;
    vec2 v=vec2(l3+l4-l1-l2,l1+l4-l2-l3);
    v=clamp(v/(min(abs(v.x),abs(v.y))+.024*(l1+l2+l3+l4)+.01),-6.,6.)*px;
    vec3 m=.5*(textureLod(scene,uv+v*.1667,0.).rgb+textureLod(scene,uv-v*.1667,0.).rgb);
    vec3 n=m*.5+.25*(textureLod(scene,uv+v*.5,0.).rgb+textureLod(scene,uv-v*.5,0.).rgb);
    return mix(center,lum(n)<lo||lum(n)>hi?m:n,.85);
}
void main(){
    vec2 p=uv-.5,px=1./vec2(textureSize(scene,0));
    vec3 c=textureLod(scene,uv,0.).rgb;
    if(quality>.5)c=aa(c,px);
    if(quality>1.5){
        vec3 b=textureLod(scene,uv,3.6).rgb*.44+textureLod(scene,uv,5.5).rgb*.56;
        c+=.23*max(vec3(0.),b-.73);
    }
    // Filmic shoulder keeps the pale sky and sun distinct.
    vec3 high=max(c-.75,0.);
    c=min(c,vec3(.75))+high/(1.+high*3.12);
    c=mix(vec3(lum(c)),c,1.075);
    c=(c-.37)*1.074+.37;
    c+=vec3(-.016,.004,.015)*(1.-smoothstep(.08,.52,lum(c)));
    float r=dot(p,p);
    c*=1.-r*.383;
    float vignette=smoothstep(.035,.39,r);
    c=mix(c,vec3(.55,.045,.018),damage*(.085+vignette*.62));
    c=mix(c,vec3(lum(c)),low*.58);
    c*=1.-low*vignette*(.4+.18*sin(time*5.));
    c+=vec3(.14,.092,.043)*flash;
    c+=(hash(gl_FragCoord.xy+mod(time*26.,500.))-.5)*.014;
    color=vec4(c*(1.-dark),1.);
}
)glsl";
constexpr auto spriteVert = R"glsl(#version 330 core
layout(location=0)in vec3 pos;
layout(location=1)in vec2 tex;
layout(location=2)in vec4 color;
layout(location=3)in float style;
uniform mat4 vp;
out vec2 uv;out vec4 C;flat out int K;
void main(){gl_Position=vp*vec4(pos,1.);uv=tex;C=color;K=int(style+.1);}
)glsl";
constexpr auto spriteFrag = R"glsl(#version 330 core
in vec2 uv;in vec4 C;flat in int K;out vec4 color;
uniform sampler2DArray mats;
void main(){
    vec2 p=uv*2.-1.;float r=dot(p,p);
    vec4 c=C;
    float f=clamp(1.-r,0.,1.);
    if(K==0){
        float n=texture(mats,vec3(uv,11.)).r;
        c.a*=f*f*smoothstep(.43,.81,n);
    }else if(K==1)c.a*=pow(f,5.);
    else if(K==2)c.a*=smoothstep(.8,1.,f);
    else c.a*=f;
    color=c;
}
)glsl";
} // namespace dl::shaders
