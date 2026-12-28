float2 d=(UV-float2(.6641,.19))*float2(2.,1.);
float r=length(d);
return Pigment.rgb*1.07+float3(1.,.78,.41)*(.45*exp(-r*7.)+1.7*exp(-r*25.)+2.1*exp(-r*100.));
