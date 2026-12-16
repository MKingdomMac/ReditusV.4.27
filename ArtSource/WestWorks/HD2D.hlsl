// Post-tonemap colour. Work in viewport space so split views and scaled editor windows sample their own pixels.
float3 src = SceneRGB.rgb;
#if POST_PROCESS_MATERIAL && !SCENE_TEXTURES_DISABLED && FEATURE_LEVEL >= FEATURE_LEVEL_SM5
float2 uv = GetViewportUV(Parameters);
float2 dx = GetSceneTextureViewSize(14).zw;
float2 ex = float2(dx.x,0);
float2 ey = float2(0,dx.y);
float3 n = SceneTextureLookup(ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv-ey,14),14),14,false).rgb;
float3 s = SceneTextureLookup(ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv+ey,14),14),14,false).rgb;
float3 w = SceneTextureLookup(ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv-ex,14),14),14,false).rgb;
float3 e = SceneTextureLookup(ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv+ex,14),14),14,false).rgb;
float3 mn = min(src,min(min(n,s),min(e,w)));
float3 mx = max(src,max(max(n,s),max(e,w)));
float3 luma = float3(0.2126,0.7152,0.0722);
// Local range clamp protects ink outlines. Avoid ringing across high contrast silhouettes.
float rangeY = dot(mx-mn,luma);
float3 detail = src - 0.25*(n+s+w+e);
float3 c = clamp(src + detail*saturate(Crispness)*(1-smoothstep(.16,.52,rangeY)),mn,mx);
float y = dot(c,luma);
float mid = saturate(4*y*(1-y));
float warmth = saturate((c.r-c.b)*1.45)*mid;
float cool = (1-smoothstep(0.08,.62,y))*smoothstep(.0,.14,y);
float highlights = smoothstep(.54,.92,y)*(1-smoothstep(.92,1.0,y));
c = lerp(c, y.xxx, saturate(TameOrange)*warmth*.48);
c += float3(-.094,.024,.088)*warmth*saturate(TameOrange);
c += float3(-.017,.018,.057)*cool*saturate(ShadowBlue);
c += float3(.03,.012,-.016)*highlights*saturate(AmberLight);
c += (y-.46)*mid*clamp(Contrast,-.4,.4);
// Quantize luminance only. Individual colour channels and fine outlines remain continuous.
float y2 = dot(c,luma);
float steps = max(8,floor(Steps+.5));
c += (floor(y2*steps+.5)/steps-y2)*saturate(Posterize)*mid*(1-smoothstep(.2,.5,rangeY));
float2 edge = (uv-.5)*2;
c *= 1-saturate(Falloff)*smoothstep(.35,1.92,dot(edge,edge));
return lerp(src,saturate(c),saturate(Strength));
#else
return src;
#endif
