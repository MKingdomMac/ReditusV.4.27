// Two-lane deck. UV.y measures distance along the pass, UV.x spans the width.
// On the old viaduct use the original color atlas to preserve the fractured edges.
struct Pave {
 float rand(float2 cell) {
    float3 p = frac(cell.xyx*float3(.1031,.1030,.0973));
    p+=dot(p,p.yzx+33.33);
    return frac((p.x+p.y)*p.z);
 }
};
Pave f;
float3 raw=Surf.rgb;
float x=Pos.x;
float across=(UV.x-.125)/.1235;
float s=UV.y*5100;
float lum=dot(raw,float3(.28,.59,.13));
if(Old>.5){
 float mid=x<11700?10973:(x<13250?12508:14005);
 float center=(mid>13500?-18272:(mid>11700?-18271:-18270))-(mid>13500?0:.0514)*(x-mid);
 s=9377-x;
 across=(Pos.y-center)/204;
 if(abs(across)>.975||Pos.z<1735||Pos.z>1792) return floor(raw*48+.52)/48;
} else if(UV.x>.2496){
 return raw*float3(.95,1.09,1.14);
}
// Quantize in road space. Clumps of grit, tar repairs, dark expansion cracks.
float2 g=floor(float2(across*66,s/4.4));
float grit=f.rand(g);
float patch=f.rand(floor(g/float2(9,14)));
float chip=f.rand(floor(g/float2(3,2)));
float ridge=f.rand(floor(g/float2(23,25)));
float tone=floor(2.5+.95*(ridge-.5)+.75*(patch-.5)+.75*(chip-.5)+.52*(grit-.5));
float3 shade=lerp(float3(.044,.039,.049),float3(.168,.140,.135),tone/4.);
float centerDistance=abs(g.x+.5);
float wear=abs(centerDistance-29.);
shade*=1.-.092*(1.-smoothstep(3.,13.,wear));
float stripe=step(centerDistance,1.24)*step(frac((s+35.)/128.),.59);
stripe=max(stripe,step(0.0,1.1-abs(centerDistance-56.)));
float3 paint=float3(.64,.517,.33);
shade=lerp(shade,paint*(.78+.32*grit),stripe*step(.178,chip*.55+grit*.45));
float cell=floor((g.y+g.x*.34)/66.);
float crack=abs(frac((g.y+g.x*.34)/66.)*66.-20.-floor(3.*sin(g.x*.21+cell*4.)+5.*sin(g.x*.092+cell)-1.9*chip));
if(crack<1.05 && abs(g.x-105*(f.rand(float2(cell,9))-.5))<22.+patch*14.)shade=crack<.55?float3(.019,.014,.022):shade*1.37;
float bank=smoothstep(.73,.99,abs(across)+.09*(patch-.6)+.06*(chip-.5)+.09*ridge);
if(grit<.037)shade*=.65;
if(grit>.976)shade*=1.5;
shade=lerp(shade,float3(.39,.228,.104)*(.71+.49*chip),bank*.82);
if(Old>.5){
 shade=lerp(shade,raw,.29);
 if(lum<.042)shade*=.28+.69*saturate(lum/.042);
}
else {
 // Riveted straps over the cracks at both ends of each patch.
 float seam=min(min(abs(x-10456.),abs(x-9460.)),min(min(abs(x-11506.),abs(x-11950.)),min(abs(x-13015.),abs(x-13451.))));
 if(seam<23.){
  shade=lerp(float3(.065,.033,.03),float3(.21,.113,.059),.35+patch*.44+grit*.21);
  if(seam>19.)shade*=seam<21.?1.95:.21;
  if(abs(seam-13.)<3.6 && abs(frac(g.x/9.)-.5)<.13)shade=seam<13.?float3(.57,.365,.179):float3(.021,.019,.026);
 }
}
return shade;
