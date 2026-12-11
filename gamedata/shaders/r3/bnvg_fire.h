#ifndef BNVG_FIRE_H
#define BNVG_FIRE_H
// BetterBeefsNVG: fire leaves its heat in $user$heat (second target when drawing particles),
// in the G channel, so the night vision thermal fusion can highlight it. With thermal off, nothing is written.

uniform float4 shader_param_7;

struct bnvg_fire_out
{
	float4 color : SV_Target0;
	float4 heat  : SV_Target1;
};

bool bnvg_fire_on()
{
	return fmod(round(frac(shader_param_7.w) * 10000.0), 25.0) > 12.5;	// see night_vision.h
}

// Only bright, warm things: smoke, dust and electricity do not count
float bnvg_fire_heat(float3 c)
{
	float glow = dot(c, float3(0.50, 0.42, 0.08));	// the center of the flame, hotter than the edges
	return smoothstep(0.12, 0.90, glow) * smoothstep(0.06, 0.22, c.r - c.b);
}

#endif
