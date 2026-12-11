#ifndef BNVG_FIRE_H
#define BNVG_FIRE_H
// BetterBeefsNVG: el fuego deja su calor en $user$heat (segundo destino al dibujar particulas),
// en el canal G, para que lo marque la fusion termica de la vision nocturna. Con la termica apagada no escribe nada.

uniform float4 shader_param_7;

struct bnvg_fire_out
{
	float4 color : SV_Target0;
	float4 heat  : SV_Target1;
};

bool bnvg_fire_on()
{
	return fmod(round(frac(shader_param_7.w) * 10000.0), 25.0) > 12.5;	// ver night_vision.h
}

// Solo lo brillante y calido: el humo, el polvo y la electricidad no cuentan
float bnvg_fire_heat(float3 c)
{
	float glow = dot(c, float3(0.50, 0.42, 0.08));	// el centro de la llama, mas caliente que los bordes
	return smoothstep(0.12, 0.90, glow) * smoothstep(0.06, 0.22, c.r - c.b);
}

#endif
