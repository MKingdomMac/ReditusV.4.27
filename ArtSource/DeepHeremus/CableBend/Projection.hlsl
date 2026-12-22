// Project onto the rendered sand at every landscape LOD. Along and across in cm.
float best = 1.e12;
float dist = 0.;
[unroll] for (int i=0; i<40; ++i)
{
    float3 a = routePts[i], ab = routePts[i+1]-a;
    float2 localP = WS.xy-a.xy;
    float t = saturate(dot(localP,ab.xy)/dot(ab.xy,ab.xy));
    float2 diff = localP-t*ab.xy;
    float d2 = dot(diff,diff);
    dist = d2 < best ? a.z+ab.z*t : dist;
    best = min(best,d2);
}
if(best > 130000.)return float4(0.,0.,0.,0.);
float2 cell = floor(WS.xy/5.);
float3 p = frac(cell.xyx*float3(.1031,.1030,.0973));
p += dot(p,p.yzx+33.33);
float grain = frac((p.x+p.y)*p.z)-.5;
float s = floor(dist/5.)/120.;
float spread = 1.+.045*sin(4.2*s)+.039*sin(12.1*s);
float x = sqrt(best)/spread + 2.6*grain;
float edge = x + 12.*sin(.038*cell.x+.16*cell.y)+7.*sin(.51*cell.y);
float fade = smoothstep(0.,.87,s)*(1.-smoothstep(17.57,18.20,s));
float op = fade*saturate(.92+grain*.34-smoothstep(145.,278.,edge)+grain*.44*smoothstep(143.,246.,edge));
float rut = abs(x-78.-3.*sin(7.*s));
float cut = (1.-smoothstep(4.,17.,rut))*(.89+.11*cos(8.*s));
float bank = smoothstep(9.,16.,rut)*(1.-smoothstep(16.,23.,rut));
float ripple = sin(47.*s+.006*x+2.*cos(.037*x+5.*s));
float shade = 1.+.13*grain+.035*ripple-.35*cut+.12*bank-.18*smoothstep(124.,265.,edge);
return float4(float3(.838,.631,.362)*shade,op);
