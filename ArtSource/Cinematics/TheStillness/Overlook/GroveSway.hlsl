float x=Seconds*1.36+Loc.x*.009+Loc.y*.01;
float a=(sin(x)+.45*sin(x*2.26+Aux.y))*.72;
return float3(a*Aux.x,0.,a*Aux.x*.12);
