// Eight 16:9 backgrounds. Room centres are spaced at 4096 cm in stage space.
float id = clamp(floor(Pos.x / 4096 + 0.5),0,7);
float2 uv = float2((Pos.x-id*4096)/2176 + 0.5,(Pos.y*0.5-Pos.z*0.8660254)/1224+0.72);
float2 grid = round(float2(16,9)*clamp(round(PixelRows/9),16,44));
float2 snapUV = (floor(saturate(uv)*grid)+0.5)/grid;
// Atlas A = bar, recovery, late roof, exterior. Atlas B = shops, bunks, early roof, study.
float cell = id<0.5?0:(id<4.5?id-1:(id<5.5?1:(id<6.5?3:2)));
float2 panel = float2(fmod(cell,2),floor(cell/2));
float2 dims = float2(1672,941);
float2 at = 0.5*panel + (3.5+(0.5*dims-7)*snapUV)/dims;
float2 stepUV = float2(0.23,0.23)*0.5/grid;
float3 c=0;
[unroll] for(int k=0;k<4;k++){
 float2 pt=at+float2(k%2?stepUV.x:-stepUV.x,k<2?stepUV.y:-stepUV.y);
 if(id<0.5)c+=Texture2DSampleLevel(Tavern,TavernSampler,snapUV+2.0*(pt-at),0).rgb;
 else if(id>4.5) c+=Texture2DSampleLevel(Inn,InnSampler,pt,0).rgb;
 else c+=Texture2DSampleLevel(Ward,WardSampler,pt,0).rgb;
}
c*=0.25;
float3 ink=sqrt(max(0,c));
float l=dot(ink,float3(0.28,0.56,0.16));
float3 tones = saturate(ink + (round(23*l)/23-l)*0.76 + float3(0.012,0.018,0.034)*(1.0-smoothstep(0.04,0.44,l)));
tones=round(tones*31)/31;
c=lerp(c,tones*tones,saturate(PaletteMix));
float2 edge=(uv-0.5)*float2(1.6,1.8);
c *= 1.12-0.47*smoothstep(0.36,1.42,dot(edge,edge));
// Local wall lamps and falloff keep the foreground path readable.
float4 lights = float4(.30,.55,.78,.1);
float4 heights = float4(.18,.17,.18,.19);
float4 intensity = float4(0,0,0,0);
if(id==0){lights=float4(.436,.546,.119,.90); heights=float4(.114,.114,.29,.111);intensity=float4(.76,.72,.72,.62);}
if(id==1){intensity=float4(.56,.61,.57,.05);}
if(id==2){lights.xy=float2(.281,.814);heights.xy=float2(.30,.30);intensity.xy=float2(.82,.8);}
if(id==3||id==7){lights.x=.15;heights.x=.34;intensity.x=.60;}
if(id==4){lights.x=.46;heights.x=.36;intensity.x=.83;}
if(id==5){lights.x=.422;heights.x=.35;intensity.x=1.0;}
if(id==6){lights.xy=float2(.42,.54);heights.xy=float2(.59,.59);intensity.xy=float2(.76,.74);}
float4 ox=(uv.x-lights)*10;
float4 oy=(uv.y-heights)*5.625;
// Padded normal pages follow the room index, pixel snap and local lamps.
float2 nUV=at*float2(1671./2048.,941./1024.);
float3 roomN;
if(id<.5) roomN=UnpackNormalMap(Texture2DSampleLevel(VehereTavernNormal,VehereTavernNormalSampler,snapUV*float2(1672./2048.,941./1024.),0)).xyz;
else if(id>4.5) roomN=UnpackNormalMap(Texture2DSampleLevel(VehereBNormal,VehereBNormalSampler,at*float2(1672./2048.,941./1024.),0)).xyz;
else roomN=UnpackNormalMap(Texture2DSampleLevel(VehereANormal,VehereANormalSampler,nUV,0)).xyz;
float4 lamps = intensity*exp2(-3.2*(ox*ox+oy*oy));
float glow=dot(lamps,float4(1,1,1,1));
float2 incoming=float2(-.22,-.28)-float2(dot(lamps,ox),dot(lamps,oy));
c*=1.+clamp(ReliefGain,0.,2.)*dot(roomN.xy,incoming);
c = c*(.86+glow*1.38)+glow*float3(.119,.051,.007);
float2 shadow=float2((Pos.x-Footprint.x)/84,(Pos.y*.5-Pos.z*.8660254-Footprint.y*.5+Footprint.z*.8660254)/20);
c *= 1.0-.67*exp2(-1.85*dot(shadow,shadow));
if(id==0){
 float2 dl=(uv-float2(.114,.786))*float2(12,6.75);
 float2 dr=(uv-float2(.902,.787))*float2(12,6.75);
 float candle=exp2(-3.2*dot(dl,dl))+exp2(-3.2*dot(dr,dr));
 c+=float3(.19,.075,.012)*candle;
}
return c;
