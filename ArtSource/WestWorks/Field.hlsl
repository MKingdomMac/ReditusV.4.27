// Heremus field. Coordinates are fixed to the world. Derivatives use the
// translated position, before quantizing UVs or choosing projection planes.
float3 N = normalize(Parameters.TangentToWorld[2]);
float3 px = ddx(Parameters.WorldPosition_CamRelative);
float3 py = ddy(Parameters.WorldPosition_CamRelative);
float3 plane = cross(px,py);
float3 face = abs(plane);
float3 a = length(face)>1.e-8 ? face/max(length(face),1.e-8) : abs(N);
float2 axis = float2(cos(Angle * 0.01745329252), sin(Angle * 0.01745329252));
float2 side = float2(-axis.y, axis.x);
float2 uv = float2(dot(P.xy,axis),dot(P.xy,side))/max(GroundCm,1);
float2 dx = float2(dot(px.xy,axis),dot(px.xy,side))/max(GroundCm,1);
float2 dy = float2(dot(py.xy,axis),dot(py.xy,side))/max(GroundCm,1);
float grid = clamp(floor(PixelGrid+.5),8,1024);
float2 q = lerp((floor(uv*grid)+.5)/grid,uv,smoothstep(.72,1.65,max(length(dx),length(dy))*grid));
float3 road = Texture2DSampleGrad(RoadTex,RoadTexSampler,q,dx,dy).rgb;
float3 edge = Texture2DSampleGrad(EdgeTex,EdgeTexSampler,q,dx,dy).rgb;

// At a 45 degree corner the X and Y derivatives can exchange rank between
// adjacent pixel quads. Fade the axis-aligned sample out before that tie.
// The diagonal projection only contributes when BOTH horizontal axes are
// nonzero, so a sign change of the unused diagonal cannot show on straight walls.
float major = max(a.x,a.y);
float ratio = min(a.x,a.y)/max(major,.0001);
float diagonal = smoothstep(.33,.52,ratio);
float wall = smoothstep(.70,1.15,major/max(a.z,.0001));
float2 t0 = a.x>a.y ? float2(0,1) : float2(1,0);
float2 t1 = float2(1,plane.x*plane.y>0 ? -1 : 1)*.70710678;
float invSize = 1/max(WallCm,1.);
float3 wp = float3(P.xy,-P.z)*invSize;
float3 gx = float3(px.xy,-px.z)*invSize;
float3 gy = float3(py.xy,-py.z)*invSize;
float2 u0 = float2(dot(wp.xy,t0),wp.z);
float2 u1 = float2(dot(wp.xy,t1),wp.z);
float2 x0 = float2(dot(gx.xy,t0),gx.z);
float2 y0 = float2(dot(gy.xy,t0),gy.z);
float2 x1 = float2(dot(gx.xy,t1),gx.z);
float2 y1 = float2(dot(gy.xy,t1),gy.z);
float2 q0 = lerp((floor(u0*grid)+.5)/grid,u0,smoothstep(.72,1.65,max(length(x0),length(y0))*grid));
float2 q1 = lerp((floor(u1*grid)+.5)/grid,u1,smoothstep(.72,1.65,max(length(x1),length(y1))*grid));
float2 q2 = lerp((floor(wp.xy*grid)+.5)/grid,wp.xy,smoothstep(.72,1.65,max(length(gx.xy),length(gy.xy))*grid));
float drift = round((sin(wp.z*2.28)*.033 + sin(wp.z*4.71)*.019)*grid)/grid;
q0.x += drift;
q1.x += drift;
float3 r0 = Texture2DSampleGrad(RockTex,RockTexSampler,q0,x0,y0).rgb;
float3 r1 = Texture2DSampleGrad(RockTex,RockTexSampler,q1,x1,y1).rgb;
float3 r2 = Texture2DSampleGrad(RockTex,RockTexSampler,q2,gx.xy,gy.xy).rgb;
float3 rock = lerp(r2,lerp(r0,r1,diagonal),wall);

// The painted shoulder can span long, constant-grade ramps. Use slope only
// as coverage: both coordinates must advance in world units even on a plane.
// Keep the 4:1 shelf as a detail on the core of the soil/rock transition.
float lip = 1.-smoothstep(.63,.92,lerp(a.z,abs(N.z),.6));
float band = .22 * (4.*lip*(1.-lip)) * smoothstep(.6,.78,a.z);
float2 rimUV = float2(dot(P.xy,axis),dot(P.xy,side)*4.)*invSize;
float2 rimDx = float2(dot(gx.xy,axis),dot(gx.xy,side)*4.);
float2 rimDy = float2(dot(gy.xy,axis),dot(gy.xy,side)*4.);
float2 rimGrid = float2(grid,grid*.25);
float2 rim = lerp((floor(rimUV*rimGrid)+.5)/rimGrid,rimUV,
    smoothstep(.72,1.65,max(length(rimDx*rimGrid),length(rimDy*rimGrid))));
// Fade out the non-tiling soil edge of the strip before its wrap.
float rimV = frac(rimUV.y);
band *= smoothstep(0.,.17,min(rimV,1.-rimV));
float3 shelf = Texture2DSampleGrad(TopTex,TopTexSampler,rim,rimDx,rimDy).rgb;
float3 top = lerp(lerp(road,rock,lip),shelf,band);

float2 cell = floor(P.xy/max(ChipCm,1));
float3 hash = frac(float3(cell.xyx)*float3(.1031,.1030,.0973));
hash += dot(hash,hash.yzx+33.33);
float4 variations = frac((hash.xyyz+hash.yzzx)*hash.zyxx)-.5;
float4 paint = saturate(float4(L0+L5,L1+L7,L3+L6+L8,L2+L4));
if(dot(paint,float4(1,1,1,1)) < .001) paint.x=1;
float slope = max(saturate((SlopeZ-a.z)*9+.5),1-smoothstep(.34,.51,a.z))*saturate(AutoCliff);
paint.xyz *= 1-slope;
paint.w = max(paint.w,slope);
float3 Y = float3(.25,.65,.10);
// Local contrast acts as a shallow relief hint in the overlap of two painted layers.
float4 relief = sqrt(saturate(float4(dot(road,Y),dot(top,Y),dot(edge,Y),dot(rock,Y))));
float4 score = paint + saturate(4*paint*(1-paint))*(variations*clamp(Jagged,0,.48)+(relief-.35)*clamp(ReliefBias,0,.5));
float winner = max(max(score.x,score.y),max(score.z,score.w));
float4 weights = float4(score.x==winner,score.y==winner,score.z==winner,score.w==winner);
weights.yzw *= 1-weights.x;
weights.zw *= 1-weights.y;
weights.w *= 1-weights.z;
float3 n0 = UnpackNormalMap(Texture2DSampleGrad(RoadNorm,RoadNormSampler,q,dx,dy)).xyz;
float3 n1 = UnpackNormalMap(Texture2DSampleGrad(TopNorm,TopNormSampler,rim,rimDx,rimDy)).xyz;
float3 n2 = UnpackNormalMap(Texture2DSampleGrad(EdgeNorm,EdgeNormSampler,q,dx,dy)).xyz;
float3 bX = UnpackNormalMap(Texture2DSampleGrad(RockNorm,RockNormSampler,q0,x0,y0)).xyz;
float3 bD = UnpackNormalMap(Texture2DSampleGrad(RockNorm,RockNormSampler,q1,x1,y1)).xyz;
float3 bZ = UnpackNormalMap(Texture2DSampleGrad(RockNorm,RockNormSampler,q2,gx.xy,gy.xy)).xyz;
float3 wDetail = lerp(float3(bZ.xy,0),lerp(float3(t0*bX.x,-bX.y),float3(t1*bD.x,-bD.y),diagonal),wall);
float3 groundN = float3(n0.x*axis+n0.y*side,0);
float3 topN = lerp(lerp(groundN,wDetail,lip),float3(n1.x*axis+n1.y*side,0),band);
float3 bump = groundN*weights.x+topN*weights.y+float3(n2.x*axis+n2.y*side,0)*weights.z+wDetail*weights.w;
FieldNormal = normalize(N + (bump - dot(bump,N)*N)*saturate(BumpAmount));
// Keep the legacy look on the eastern tail of this shared Landscape actor.
RoughOut=saturate(RoughControl);
if(P.x >= WestLimit){
    // Match the original face-based projection across the eastern seam.
    float oldSlope=step(face.z,.85*max(face.x,face.y));
    float2 oldPos=oldSlope>0?float2(face.x>face.y ? P.y : P.x,-P.z):P.xy;
    float2 st=oldPos/200.;
    float blend=max(step(.48,L2+L4+(L3+L6+L8)*.52),oldSlope*(1-step(.7,L1+L7)));
    float3 c0=Texture2DSampleGrad(RoadTex,RoadTexSampler,st,ddx(st),ddy(st)).rgb;
    float3 c1=Texture2DSampleGrad(RockTex,RockTexSampler,st,ddx(st),ddy(st)).rgb;
    float3 b0=UnpackNormalMap(Texture2DSampleGrad(RoadNorm,RoadNormSampler,st,ddx(st),ddy(st))).xyz;
    float3 b1=UnpackNormalMap(Texture2DSampleGrad(RockNorm,RockNormSampler,st,ddx(st),ddy(st))).xyz;
    FieldNormal=normalize(mul(lerp(b0,b1,blend),Parameters.TangentToWorld));
    RoughOut=.84;
    return lerp(c0,c1*1.82,blend);
}
float fade = saturate((P.z-FootZ)/max(RiseCm,1));
float foot = lerp(1-saturate(ShadeFoot),1,fade);
float m0 = floor(2.3+sin(q0.y*4.12+sin(q0.x*2.3))+sin(q0.x*1.42+q0.y*2.04));
float m1 = floor(2.3+sin(q1.y*4.12+sin(q1.x*2.3))+sin(q1.x*1.42+q1.y*2.04));
float mineral = lerp(1.,.9+.04*lerp(m0,m1,diagonal),wall);
return weights.x*road+weights.y*top+weights.z*edge+weights.w*rock*max(CliffGain,0)*foot*min(mineral,1.04);
