if(Aux.x>1){
 float life=.5+.5*sin(Seconds*.86+Aux.y*1.7);
 return float3(1.,.76,.24)*smoothstep(.43,.88,life)*1.8*(1.-smoothstep(.13,.58,length(UV-.5)));
}
float x=UV.x;float y=UV.y;
float f=pow(abs(sin(3.14159*x)),2.)*smoothstep(.0,.22,y)*(1.-smoothstep(.62,1.,y));
f*=.86+.135*sin(Seconds*.66+Aux.y*.12)+.07*sin(x*19.+Seconds*.3);
return float3(1.,.785,.39)*(1.36*f*Aux.x);
