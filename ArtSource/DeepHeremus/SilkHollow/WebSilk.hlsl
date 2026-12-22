// Signed distance across the thread, then length in centimetres.
float across = Strand.x;
float along = Strand.y;
float phase = Fiber.y;
float wave = sin(along*.123 + phase*37.0);
// The trap updates the position and tension together on capture and rearm.
float tension = saturate(Pull.y);
float glancing = dot(Eye, float3(4.3,1.2,6.7));
float shine = pow(saturate(.5 + .5*cos(glancing + along*.052 + phase*43.0)), 9.0);

// Beads occur on a few filaments, never as a repeating pattern on every ring.
float spacing = 29.0 + phase*41.0;
float dy = (frac(along/spacing + phase*3.0)-.5)*spacing;
float bead = (1.0-smoothstep(.25,1.08,length(float2(across,dy*.84)))) * step(.71,phase);
float radius = Fiber.x * Thickness * (.94 + .09*wave + .13*shine + .65*tension);
float footprint = clamp(fwidth(across),.23,4.6);
// Integrate the thread's width over a screen pixel so thin silk fades cleanly.
float cover = saturate((radius+.5*footprint-abs(across))/footprint);
cover = min(cover,2.0*radius/footprint);
float glint = saturate(Sheen*shine + .8*bead);
SilkAlpha = saturate(max(cover,bead) * (lerp(RestOpacity,.91,tension) + glint*.27 + wave*.025));
float3 pearl = lerp(float3(.27,.325,.39),float3(.68,.78,.85),tension);
return lerp(pearl,float3(.95,.94,.86),glint);
