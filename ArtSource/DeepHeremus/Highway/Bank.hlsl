// Keep the incoming dunes intact at the south seam, then wear them down underfoot.
float2 p=floor(Pos.xy/5.)*5.;
float d=abs(p.x-11556.+89.*sin((p.y+29400.)*.003)+22.*sin(p.y*.011)+9.*sin(p.y*.035));
float2 g=floor(p/float2(12.,8.));
float3 h=frac(g.xyx*float3(.1031,.103,.0973));h+=dot(h,h.yzx+33.33);
float grit=frac((h.x+h.y)*h.z);
float width=166.+53.*saturate((p.y+28875.)/3250.)+15.*sin(p.y*.017)+16.*sin(p.y*.005);
float w=(1.-smoothstep(width-66.,width+60.,d+33.*(grit-.5)))*smoothstep(-28930.,-28650.,p.y)*(1.-smoothstep(-26040.,-25160.,p.y+d*.65));
float3 sand=float3(.305,.211,.095)*(.955+.026*floor(grit*4.)+.018*sin(p.y*.019+p.x*.006));
float wash=(1.-smoothstep(1098.,1130.,Pos.z))*(1.-smoothstep(-28700.,-27800.,p.y));
return lerp(BaseSand.rgb,sand,w)*lerp(float3(1,1,1),float3(.57,.63,.66),wash);
