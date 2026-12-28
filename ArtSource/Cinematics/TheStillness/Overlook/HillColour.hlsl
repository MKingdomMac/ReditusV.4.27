float3 p=Loc-float3(9500.,-3200.,1500.);
float3 cell=floor(p/1.7);
float n=frac(52.982*frac(dot(cell,float3(.06711056,.00583715,.012638))));
float m=frac(52.982*frac(dot(floor(cell*.37),float3(.06711056,.00583715,.012638))));
float glow=exp(-pow(abs(p.x-52.+p.y*.4)/460.,2.));
float3 c=pow(max(Tint.rgb,0.),2.2);
float f=.75+.38*n+.23*m;
if(Aux.x<.5){
 float2 st=p.xy-float2(20.,5.);
 float d=length(st/float2(46.,12.));
 f*=.45+.55*smoothstep(.72,1.17,d);
 float root=length((p.xy-float2(-262.,26.))/float2(65.,28.));
 f*=.46+.54*smoothstep(.46,1.05,root);
 f*=1.-.36*smoothstep(80.,310.,p.y);
 f*=.91+.09*floor(1.3+sin(p.x*.023+p.y*.034)+cos(p.x*.097-p.y*.012)*.44);
} else if(Aux.x<1.5){
 f*=.93+.1*sin(floor((p.z+p.x*.154)*.31));
}
c*=f;
return c*.82;
