// Pixel colours in sRGB. The integer portion of UV.x selects the painted part.
float k=floor(UV.x);
float2 st=float2(frac(UV.x),UV.y);
float2 uv=(floor(st*32.)+.5)/32.;
float2 q=floor(Pos.xy/3.+Pos.z/float2(3.,-3.));
float3 h=frac(q.xyx*float3(.1031,.1030,.0973));h+=dot(h,h.yzx+33.33);
float wear=frac((h.x+h.y)*h.z);
float2 e=abs(uv-.5);
float rim=max(e.x,e.y);
float3 c=float3(.17,.13,.16);
if(k==1.) c=float3(.40,.25,.22);
if(k==2.) c=float3(.235,.48,.47);
if(k==3.) c=float3(.83,.526,.264);
if(k==4.) c=float3(.53,.344,.222);
if(k==5.) c=float3(.12,.14,.19);
if(k==7.) c=float3(.26,.21,.22);
if(k==8.) c=float3(1.,.86,.54);
if(k==9.) c=float3(.62,.18,.145);
if(k==10.) c=float3(.7,.57,.415);
float highlight=0.;
if(k==6.) {
 float2 v=uv-.5;
 float r=length(v);
 float spoke=frac(atan2(v.y,v.x)*1.59155+.5);
 c=float3(.12,.094,.12);
 if(r<.39&&abs(spoke-.5)<.098) c=float3(.56,.33,.19);
 if(abs(r-.364)<.026||r<.137) c=float3(.765,.485,.25);
 if(abs(r-.40)<.018) highlight=.19;
}
else if(k==7.)c*=frac(uv.x*8.)<.45?.52:1.3;
else if(k==5.)c+=float3(.142,.16,.22)*(frac(uv.x+.72*uv.y)<.205)*step(.23,uv.y);
else if(k==4.) c*=.76+.1*floor(4.*frac(floor(uv.y*21.)*.593+floor(uv.x*4.)*.057));
else {
 if(rim>.45)c*=.64;
 if(uv.y<.07 || (uv.x<.08&&uv.y<.72))highlight=.18;
 if(k==3.)highlight+=.24*step(.68,1.-abs(uv.x-.31)*5.);
 if((k==2.||k==9.)&&wear<.07+max(0.,uv.y-.72))c=lerp(c,float3(.47,.27,.18),.92);
 if((k==2.||k==1.)&&min(e.x,e.y)>.38&&rim<.445)c=float3(.82,.61,.39);
}
return pow(saturate(c*(.88+floor(wear*4.)*.058)+highlight),2.2);
