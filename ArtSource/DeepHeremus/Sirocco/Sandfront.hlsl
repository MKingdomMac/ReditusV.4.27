// Backlit, wind-sheared dust. Each bow of the front has its own clock and
// lift. Low sheets race along the dunes while billows climb above the core.
float2 uv = float2(Raw.x, 1.0-Raw.y);
float2 grain = float2(352.,208.);
uv = lerp(uv, (floor(uv*grain)+.5)/grain, saturate(PixelMix));
float seed = frac(dot(Anchor.xy,float2(.000183,.000313)));
float phase = 6.283185*seed;
float t = Seconds*Wind*(.54+.32*seed);
float gust = sin(.31*t+phase)*.58+sin(.174*t+phase*4.)*.42;
float h = uv.y;
float x = uv.x-.5;
float2 p = float2(uv.x,h)*float2(1.24,.86)+float2(seed,seed*7.1);
// Vary the shear spatially only in a bounded displacement. Multiplying
// a height gradient by absolute game time eventually stripes every cloud.
float2 d = float2(.017,.022);
p.x -= .079*h*h+.028*sin(h*5.+phase-.24*t);
float spire = 1.-smoothstep(4950.,5980.,Anchor.z);
p.y += spire*(.22*x+.035*sin(19.*x+8.*h+.7*t));
float3 a = Texture2DSample(Flow,FlowSampler,p*.62-t*d*.47).rgb;
float2 bend = (a.rb-.5)*.133;
float2 q = p + bend - d*t;
float3 billows = Texture2DSample(Flow,FlowSampler,q).rgb;
float3 whorls = Texture2DSample(Flow,FlowSampler,p*2.06+bend*1.2+billows.rb*.045-t*float2(.049,.029)).rgb;
float3 fleck = Texture2DSample(Flow,FlowSampler,p*4.8-t*float2(.091,.066)+.13*whorls.rb).rgb;
float2 streakUV = float2(p.x*.86,p.y*3.6-.34*x)+bend*.72-t*float2(.042,.024);
float3 streaks = Texture2DSample(Flow,FlowSampler,streakUV).rgb;
float turbulent = dot(float4(a.r,billows.g,whorls.g,fleck.r)-.5,float4(.24,.29,.112,.057));
float drift = .038*sin(t*.19+phase)+.025*gust;
float axis = x-drift-.135*(h-.37)-.033*sin(7.*h+phase+.25*t);
float high = h-.038*gust;

float dome = .73+.08*cos(phase*1.7)-high-2.34*abs(axis+.035)*abs(axis+.035);
float ridge = .54+.11*sin(13.*x+phase*3.+.31*t) - high - .9*x*x;
float column = .25+.045*sin(phase+5.*h)+.16*max(0.,.47-h)-abs(axis);
float core = min(max(dome,ridge),column*1.45);
float fan = .43-h-.39*abs(x+.02)+.056*sin(12.*x+phase+.56*t);
float veil = fan+(streaks.b-.48)*.24+.43*turbulent;
float throat = abs(axis+.036*sin(h*7.+phase+t*.24)+.053*(whorls.b-.5));
float rise = smoothstep(.25,.80,h);
float funnel = min((.064+.142*rise-throat)*1.9,.79-high) + turbulent*.55+.056*(streaks.r-.5);
float base = .435-high-.62*abs(x)+turbulent*.52;
float heel = smoothstep(.16,.36,h);
float surge = .075*sin(.66*t+16.*x+phase)+.092*(streaks.g-.5);
funnel += (1.-heel)*.08+.072*(streaks.b-.5);
float mass = lerp(max(core+turbulent,veil),max(funnel,base),spire);
float outflow = (.6*streaks.g+.4*streaks.r-.5)*.18;
float skirt = .34-h-.15*abs(x)+outflow+surge*.52;
float wedge = (1.-smoothstep(.02,.33,abs(axis)))*smoothstep(-.02,.2,h)*(1.-smoothstep(.29,.52,h));
float rim = 1.-smoothstep(-.04,.105,mass);
float density = .26*smoothstep(-.135,.09,mass)+.68*smoothstep(-.029,.095,mass);
density = max(density, .76*smoothstep(-.13,.064,skirt));
float edge = (1.-smoothstep(.325,.495,abs(x)))*(1.-smoothstep(.82,.995,h))*smoothstep(.0,.17,h);
// The bowed mesh starts 21 m below zero. Vary its base by altitude so
// the fronts meet the dunes even where their heights differ by 100 m.
float z = h*(2.*(Anchor.z+2100.))-2100.;
float ground = smoothstep(-650.,2850.,z + 4500.*(turbulent+surge));
edge *= lerp(.71,1.,ground);
float lobe = dot(float3(billows.g,whorls.g,fleck.r)-.5,float3(.43,.17,.07));
float shade = .23+.43*h+.39*rim+1.42*lobe+.34*(a.b-.5)+.18*(streaks.r-.5)-.27*axis;
shade += .19*wedge*(streaks.g-.5)+.08*sin(phase*8.);
shade = lerp(shade,floor(shade*16.+.5)/16.,.42);
float3 umber = float3(.115,.034,.011);
float3 ochre = float3(.82,.276,.056);
float3 light = float3(2.6,1.53,.63);
float3 dust = lerp(umber,ochre,saturate(shade));
dust = lerp(dust,light,smoothstep(.65,1.12,shade));
dust = lerp(float3(1.45,.58,.089),dust,.38+.56*ground);

// Backlight the sun-facing folds of each front. Project the afternoon sun
// onto the curved bank, and sample the same density slightly upwind.
float2 outward = normalize(Anchor.xy - float2(-1000., -24300.));
float2 toSun = float2(-.30,-.954);
float side = dot(float2(-outward.y,outward.x),toSun);
float backlit = saturate(dot(outward,toSun));
float2 towardSun = float2(.037*side, .026);
float3 occluder = Texture2DSample(Flow,FlowSampler,q+towardSun).rgb;
float facing = saturate((billows.g - occluder.g)*2.9 + .15);
float thin = saturate(1. - 3.3*mass);
float scatter = (facing*.55 + .28*thin + .17*rim) * (.39+.61*backlit)
                *smoothstep(.24,.65,h)*smoothstep(.04,.52,density);
float3 haze = dust + Scattering*float3(1.62,.92,.29)*scatter;
// Match the moving billow coordinates. Lightning and opacity are independent.
float3 windN = UnpackNormalMap(Texture2DSample(DH_SandFlowNormal,DH_SandFlowNormalSampler,q)).xyz;
float3 result = Sunlight*haze*(1.0+clamp(ReliefGain,0.,2.)*dot(windN.xy,float2(-.29,.16)));
float opacity = saturate(density*edge*Thickness*(.89+.11*ground));

// Stagger discharges along the horizon. Timing and position are constant
// per front and per event. A new fork is generated after each quiet interval.
float angle = atan2(outward.x,-outward.y);
float stagger = frac((angle+1.5707963)*.701);
float interval = clamp(StormInterval,12.,180.);
float cycle = Seconds/interval - stagger;
float eventIndex = floor(cycle);
float4 rnd = frac((eventIndex+19.3)*float4(.7548777,.5698403,.329317,.43829)
                + seed*float4(13.17,8.14,17.8,9.27));
float age = frac(cycle)*interval - (.3 + rnd.x*.083*interval);
float2 footprint = max(float2(.001,.001),fwidth(Raw.xy));
[branch] if (Lightning > 0. && age > 0. && age < 1.19)
{
    // One diffuse charge, a fast return stroke, then a cooling afterglow.
    float charge = smoothstep(.0,.22,age)*(1.-smoothstep(.22,.64,age));
    float stroke = smoothstep(.17,.213,age)*(1.-smoothstep(.275,.52,age));
    float tail = smoothstep(.18,.32,age)*(1.-smoothstep(.30,1.19,age));
    float strength = (.78+.35*rnd.w)*min(3.,Lightning);
    float2 local = float2(Raw.x-.5,1.-Raw.y);
    float mid = .48+.098*rnd.z+.025*gust;
    float cx = drift+.135*(mid-.37)+.033*sin(7.*mid+phase+.25*t)
             + (rnd.y-.5)*lerp(.229,.036,spire);
    float2 rel = local - float2(cx,mid);
    float direction = (rnd.z>.5)?1.:-1.;
    float depth = saturate(.76+(billows.g-.5)*.80+(whorls.g-.5)*.43);
    float2 glowUV = (rel+.042*(a.rb-.5))*float2(lerp(6.9,6.,spire),4.2);
    float glow = exp2(-dot(glowUV,glowUV)*1.94);
    float2 pocketUV = (glowUV+float2(-.68*direction,.38));
    float pocket = exp2(-dot(pocketUV,pocketUV)*5.);
    float inside = smoothstep(.03,.42,density)*smoothstep(.14,.39,h);
    float sheet = (glow+.56*pocket)*depth*inside;
    float power = (.49*charge+.89*stroke+.37*tail)*sheet;
    result += strength*power*float3(2.68,1.57,.89);

    // All branches inherit the parent path at the point they split.
    // Linear interpolation between hashes leaves sharp, stable bends.
    [branch] if (stroke > .0001)
    {
        float span = .332+.094*rnd.y;
        float s = .52 - rel.y/span;
        float4 f = s*float4(4.,11.,26.,59.)+rnd.w*72.;
        float4 seg = floor(f);
        float4 k = float4(.1031,.1313,.1573,.1717);
        float4 lo = frac(seg*k);
        float4 hi = frac((seg+1.)*k);
        lo = frac(lo*(lo+32.37)*17.13);
        hi = frac(hi*(hi+32.37)*17.13);
        float4 offsets = lerp(lo,hi,frac(f))-.5;
        float4 gradient = (hi-lo)*float4(4.,11.,26.,59.);
        float jag = dot(offsets,float4(.071,.039,.020,.009));
        float slope = direction*(.059+.106*rnd.x);
        float arc = (s-.5)*slope+jag;
        float u = rel.x;
        float forkA = arc - direction*max(0.,s-.32)*(.25+.13*rnd.w)
                    + saturate((s-.32)*17.)*dot(offsets.yz,float2(-.054,.013));
        float forkB = arc + direction*max(0.,s-.53)*.305
                    - saturate((s-.53)*24.)*.044*offsets.y;
        // Cover the horizontal excursion in one pixel row on slanted
        // segments. The caps keep very distant threads from blooming.
        float dx = slope+dot(gradient,float4(.071,.039,.020,.009));
        float3 slopes = float3(dx, dx-direction*(.25+.13*rnd.w)+dot(gradient.yz,float2(-.054,.013)),
                              dx+direction*.305-.044*gradient.y);
        float3 widths = min(.009, .00138 + footprint.x*.57 +
                             min(.0051,abs(slopes)*(.53*footprint.y/span)));
        float reach = saturate((age-.17)*18.);
        float mainMask = smoothstep(0.,.12,s)*(1.-smoothstep(.76,1.,s));
        mainMask *= 1.-smoothstep(reach,reach+.04,s);
        float da = abs(u-arc);
        float db = abs(u-forkA);
        float dc = abs(u-forkB);
        float forkMask = smoothstep(.31,.345,s)*(1.-smoothstep(.48,.695,s));
        float forkMask2 = smoothstep(.52,.56,s)*(1.-smoothstep(.655,.82,s));
        float filament = max(1.-smoothstep(.24,1.29,da/widths.x),
                         max(.81*forkMask*(1.-smoothstep(.08,1.17,db/widths.y)),
                             .66*forkMask2*(1.-smoothstep(.08,1.13,dc/widths.z))));
        float corona = exp2(-da*89.)+.57*forkMask*exp2(-db*112.)+.38*forkMask2*exp2(-dc*118.);
        float discharge = inside*stroke*strength*mainMask*lerp(.49,1.,depth);
        result += discharge*(float3(2.1,1.67,1.8)*corona + float3(12.,13.9,17.)*filament);
    }
}
return float4(result,opacity);
