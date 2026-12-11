#include "common.h"
uniform float4 shader_param_8;
uniform float4 shader_param_7;

// FASE 4: mapa de calor del motor (lo escribe cada modelo vivo en el G-buffer)
Texture2D s_heat;

//      BEEF'S SHADER BASED NIGHT VISION EFFECT       //
//                                                    //
// BEEF          - Original shader design             //
// LVutner       - Core architecture & mentorship     //
// Sky4Ace       - Blur function basis                //
// Meltac        - Advice & inspiration               //
// Mattias       - CRT effect (ShaderToy)             //
// xwize         - Luma sharpen (ShaderToy)           //
// indiesunpraiser - Panoramic GPNVG-18, tonemap,     //
//                   bloom, halo, distance falloff,   //
//                   per-gen pipeline params          //
//                                                    //
// Free to distribute and adapt with credit.          //

// USER SETTINGS (PER GENERATION)
#define sky_brightness_factor float(1.0f)

// GEN 1 — Vintage phosphor (noisy, CRT, full NVG character)
#define gen_1_crt_effect_factor      float(0.05)
#define gen_1_nvg_noise_factor       float(0.075)
#define gen_1_scintillation_constant float(0.999f)
#define gen_1_luma_sharpen_factor    float(0.0f)
#define gen_1_bloom_strength         float(1.0f)    // 0=none, 1=full
#define gen_1_contrast               float(1.3f)    // 1.0=off, 1.5=punchy, 2.0=harsh
#define gen_1_mid_lift               float(0.15f)   // 0=off, 0.2=strong
#define gen_1_dist_att_strength      float(1.0f)    // 0=crystal clear, 1=full falloff
#define gen_1_halo_intensity         float(0.6f)    // 0=off, 1=bright halos around lights
#define gen_1_image_blur             float(0.0f)    // 0=sharp, 1=full half-res blur

// GEN 2 — Modern military (cleaner, slight CRT)
#define gen_2_crt_effect_factor      float(0.07)
#define gen_2_nvg_noise_factor       float(0.05)
#define gen_2_scintillation_constant float(0.9991f)
#define gen_2_luma_sharpen_factor    float(0.25f)
#define gen_2_bloom_strength         float(1.0f)
#define gen_2_contrast               float(1.3f)
#define gen_2_mid_lift               float(0.15f)
#define gen_2_dist_att_strength      float(1.0f)
#define gen_2_halo_intensity         float(0.6f)
#define gen_2_image_blur             float(0.0f)

// GEN 3 — Digital panoramic (crystal clear, minimal processing)
#define gen_3_crt_effect_factor      float(0.0)
#define gen_3_nvg_noise_factor       float(0.0)
#define gen_3_scintillation_constant float(1.0f)
#define gen_3_luma_sharpen_factor    float(0.5f)
#define gen_3_bloom_strength         float(0.4f)
#define gen_3_contrast               float(1.0f)
#define gen_3_mid_lift               float(0.0f)
#define gen_3_dist_att_strength      float(0.0f)
#define gen_3_halo_intensity         float(0.0f)
#define gen_3_image_blur             float(0.0f)

// FALLBACK COLORS (used when MCM color is not set)
#define gen_1_saturation_color float3(0.0, 0.75, 0.0)
#define gen_2_saturation_color float3(0.35, 0.65, 0.5)
#define gen_3_saturation_color float3(0.55, 0.75, 0.75)

// INTERNAL CONSTANTS
#define BNVG_IR_GAIN float(11.0)	// potencia del iluminador infrarrojo
// Parte decimal de shader_param_7: 1er digito = ajuste original, digitos 2-3 = efectos de lente (0..99)
#define bnvg_digit1(v)  float(floor(round(frac(v) * 1000.0) / 100.0 + 0.001))
#define bnvg_digit23(v) float(fmod(round(frac(v) * 1000.0), 100.0) / 99.0)
// Parte decimal de shader_param_7.w, 4 digitos: near_blur (0..20) * 275 + iluminador IR (0..10) * 25 + fusion termica (0..24)
#define bnvg_w4 float(round(frac(shader_param_7.w) * 10000.0))
#define bnvg_near_blur   float(floor(bnvg_w4 / 275.0 + 0.0001) / 20.0)
#define bnvg_ir_level    float(floor(fmod(bnvg_w4, 275.0) / 25.0 + 0.001) / 10.0)
#define bnvg_thermal     int(fmod(bnvg_w4, 25.0) + 0.5)	// estilo*4 + color + 1, y 12 mas si se marca el fuego
#define tube_radius float(bnvg_digit1(shader_param_7.y) / 10.0)

#define single_tube_centered    float2(0.5f,  -0.5f + (floor(shader_param_7.x) / 100))
#define single_tube_offset_left float2(0.25f, -0.5f + (floor(shader_param_7.x) / 100))
#define single_tube_offset_right float2(0.75f,-0.5f + (floor(shader_param_7.x) / 100))
#define dual_tube_offset_1      float2(0.25f, -0.5f + (floor(shader_param_7.x) / 100))
#define dual_tube_offset_2      float2(0.75f, -0.5f + (floor(shader_param_7.x) / 100))
#define quad_tube_offset_1      float2(0.05f, -0.5f + (floor(shader_param_7.x) / 100))
#define quad_tube_offset_2      float2(0.3f,  -0.5f + (floor(shader_param_7.x) / 100))
#define quad_tube_offset_3      float2(0.7f,  -0.5f + (floor(shader_param_7.x) / 100))
#define quad_tube_offset_4      float2(0.95f, -0.5f + (floor(shader_param_7.x) / 100))

#define luma_conversion_coeff float3(0.299, 0.587, 0.114)
#define farthest_depth float(25.0f)

// SHADER_PARAM PACKING REFERENCE (all components must stay in [-100, 100])
// shader_param_8:
//   .x  floor = generation (1-3)        frac*10 = num_tubes (1,1.1,1.2,2,4,4.1)
//   .y  floor/10 = gain (0.1-3.0)       frac = washout_thresh (digit 0-9 → 0.05-0.50)
//   .z  floor/100 = vignette (0.0-1.0)  frac = glitch_power (0.0-0.9)
//   .w  floor/10 = gain_offset (0.5-3)  frac*10 = mode (0-9)
//
// shader_param_7:
//   .x  floor = flip_down (1-99)        digito 1 = bloom (0-9 -> 0.0-1.0)        digitos 2-3 = desgaste (00-99)
//   .y  floor = color_hi (0-92)         digito 1 = tube_radius (0-9)             digitos 2-3 = vaho (00-99)
//   .z  floor = color_lo (0-99)         digito 1 = near_blur_range (1-9 meters)  digitos 2-3 = gotas (00-99)
//   .w  floor = halo*10+imgblur (0-99)  4 digitos = near_blur (0-20) * 275 + IR (0-10) * 25 + termica (0-24)
//        halo: floor(w_floor/10)/9       imgblur: (w_floor%10)/9
//   Color: P = color_hi*100 + color_lo, r=floor(P/441)/20, g=floor(P%441/21)/20, b=(P%21)/20

// GPNVG-18 PANORAMIC GEOMETRY
#define pano_cy (-0.5f + (floor(shader_param_7.x) / 100))
#define pano_rx 0.4
#define pano_ry 0.5
#define pano_radii float2(pano_rx, pano_ry)

// Tube center X-coordinates (adjust for panoramic FOV)
#define tube_far_left_x    -0.25
#define tube_center_left_x  0.30
#define tube_center_right_x 0.70
#define tube_far_right_x    1.25

// Auto-derived geometry
#define pano_seam_left  ((tube_far_left_x + tube_center_left_x) / 2.0)
#define pano_seam_right ((tube_center_right_x + tube_far_right_x) / 2.0)
#define pano_side_rect_outer_l -2.0
#define pano_side_rect_outer_r  3.0

// PER-GENERATION PARAMETER STRUCT

struct NVGParams
{
	float crt_factor;
	float noise_factor;
	float scintillation;
	float sharpen_factor;
	float3 saturation;
	float gamma_adjust;
	float bloom_strength;
	float contrast;
	float mid_lift;
	float dist_att_strength;
	float halo_intensity;
	float image_blur;
	float fixed_pattern;	// "chicken wire" hexagonal del haz de fibra optica (0 = nada)
};
float get_flip_down_scale()
{
	float lua_param_flip_down = floor(shader_param_7.x);
	return clamp(5 - (lua_param_flip_down / 20.0f), 1.0f, 5.0f);
}

float ellipse_dist(float2 pos, float2 center, float2 radii)
{
	float2 d = (pos - center) / radii;
	return dot(d, d);
}

// Stadium distance field: clamp x to [capL, capR], then ellipse distance to nearest cap point.
// One call replaces rect+cap pairs — the clamp handles the straight section implicitly.
float stadium_dist(float2 tc, float capL, float capR, float cy, float2 radii)
{
	float nearest_x = clamp(tc.x, capL, capR);
	return ellipse_dist(tc, float2(nearest_x, cy), radii);
}

// Unpack RGB from floor(y)*100 + floor(z) → P, then base-21 decode (0..20 each → /20)
float3 unpack_nvg_color()
{
	float hi = floor(shader_param_7.y);   // 0..92
	float lo = floor(shader_param_7.z);   // 0..99
	float P  = hi * 100.0 + lo;           // 0..9260
	float r  = floor(P / 441.0);
	float g  = floor(fmod(P, 441.0) / 21.0);
	float b  = fmod(P, 21.0);
	return float3(r / 20.0, g / 20.0, b / 20.0);
}

// GPNVG-18 panoramic mask (3 stadiums via stadium_dist)
float compute_pano_mask(float2 tc)
{
	float in_center = step(stadium_dist(tc, tube_center_left_x, tube_center_right_x, pano_cy, pano_radii), 1.0);
	float in_left   = step(stadium_dist(tc, pano_side_rect_outer_l, tube_far_left_x, pano_cy, pano_radii), 1.0);
	float in_right  = step(stadium_dist(tc, tube_far_right_x, pano_side_rect_outer_r, pano_cy, pano_radii), 1.0);
	return max(in_center, max(in_left, in_right));
}

// Seam profile: center side fades, side tube dips and recovers
float compute_seam_profile(float dx, float fade_width, float dip_width)
{
	float center_grad = saturate(-dx / fade_width);
	float t = max(dx, 0.0) / dip_width;
	float side_dip = 1.0 - 0.5 * t * exp(1.0 - t);
	return (dx >= 0.0) ? side_dip : center_grad;
}

// GPNVG-18 panoramic vignette (3 stadium smoothsteps + seams)
float calc_pano_vignette(float2 tc, float vignette_amount)
{
	float soft = max(vignette_amount * 1.5, 0.08);

	float vig_center = smoothstep(1.0, 1.0 - soft,
		stadium_dist(tc, tube_center_left_x, tube_center_right_x, pano_cy, pano_radii));
	float vig_left = smoothstep(1.0, 1.0 - soft,
		stadium_dist(tc, pano_side_rect_outer_l, tube_far_left_x, pano_cy, pano_radii));
	float vig_right = smoothstep(1.0, 1.0 - soft,
		stadium_dist(tc, tube_far_right_x, pano_side_rect_outer_r, pano_cy, pano_radii));

	// Screen-blend the three stadium vignettes
	float vig = 1.0 - (1.0 - vig_center) * (1.0 - vig_left) * (1.0 - vig_right);

	// Sin barras de costura rectas: dejaban una linea vertical en mitad del tubo central.
	// El solape curvo entre tubos lo dibuja bnvg_pano_side().
	return vig;
}
// Lens mask — branchless tube selection (Credit: LVutner)
float compute_lens_mask(float2 masktc, float num_tubes)
{
	masktc.y *= get_flip_down_scale();

	float is_single_center = step(abs(num_tubes - 1.0), 0.02);
	float is_single_left   = step(abs(num_tubes - 1.1), 0.02);
	float is_single_right  = step(abs(num_tubes - 1.2), 0.02);
	float is_dual          = step(abs(num_tubes - 2.0), 0.02);
	float is_quad          = step(abs(num_tubes - 4.0), 0.02);
	float is_quad_classic  = step(abs(num_tubes - 4.1), 0.02);

	float single_c = step(distance(masktc, single_tube_centered),    tube_radius);
	float single_l = step(distance(masktc, single_tube_offset_left), tube_radius);
	float single_r = step(distance(masktc, single_tube_offset_right),tube_radius);

	float dual = max(
		step(distance(masktc, dual_tube_offset_1), tube_radius),
					 step(distance(masktc, dual_tube_offset_2), tube_radius));

	float quad = compute_pano_mask(masktc);

	// Classic (original Beef's) quad: four discrete circular tubes
	float quad_classic = max(
		max(step(distance(masktc, quad_tube_offset_1), tube_radius),
			step(distance(masktc, quad_tube_offset_2), tube_radius)),
		max(step(distance(masktc, quad_tube_offset_3), tube_radius),
			step(distance(masktc, quad_tube_offset_4), tube_radius)));

	return is_single_center * single_c
	+ is_single_left   * single_l
	+ is_single_right  * single_r
	+ is_dual          * dual
	+ is_quad          * quad
	+ is_quad_classic  * quad_classic;
}
// ------------------------------------------------------------------
// MARCOS (BetterBeefsNVG): distancia normalizada al borde del tubo.
// 0 = centro, 1 = borde exacto del tubo; > 1 fuera. Mismo trazado que compute_lens_mask,
// pero continuo, para poder suavizar el borde y dibujar la carcasa del ocular.
// ------------------------------------------------------------------
#define BNVG_BEZEL_WIDTH   float(0.10)	// grosor de la carcasa del ocular (en radios de tubo)
#define BNVG_EDGE_SOFT     float(0.82)	// a partir de aqui la optica del ocular desenfoca el borde

float bnvg_lens_dist(float2 masktc, float num_tubes)
{
	masktc.y *= get_flip_down_scale();
	float r = max(tube_radius, 0.01);

	float is_single_center = step(abs(num_tubes - 1.0), 0.02);
	float is_single_left   = step(abs(num_tubes - 1.1), 0.02);
	float is_single_right  = step(abs(num_tubes - 1.2), 0.02);
	float is_dual          = step(abs(num_tubes - 2.0), 0.02);
	float is_quad          = step(abs(num_tubes - 4.0), 0.02);
	float is_quad_classic  = step(abs(num_tubes - 4.1), 0.02);
	float is_none = 1.0 - saturate(is_single_center + is_single_left + is_single_right + is_dual + is_quad + is_quad_classic);

	float d_sc = distance(masktc, single_tube_centered) / r;
	float d_sl = distance(masktc, single_tube_offset_left) / r;
	float d_sr = distance(masktc, single_tube_offset_right) / r;
	float d_dual = min(distance(masktc, dual_tube_offset_1), distance(masktc, dual_tube_offset_2)) / r;
	float d_quad = sqrt(min(stadium_dist(masktc, tube_center_left_x, tube_center_right_x, pano_cy, pano_radii),
						min(stadium_dist(masktc, pano_side_rect_outer_l, tube_far_left_x, pano_cy, pano_radii),
							stadium_dist(masktc, tube_far_right_x, pano_side_rect_outer_r, pano_cy, pano_radii))));
	float d_qc = min(min(distance(masktc, quad_tube_offset_1), distance(masktc, quad_tube_offset_2)),
					 min(distance(masktc, quad_tube_offset_3), distance(masktc, quad_tube_offset_4))) / r;

	return is_single_center * d_sc
	+ is_single_left   * d_sl
	+ is_single_right  * d_sr
	+ is_dual          * d_dual
	+ is_quad          * d_quad
	+ is_quad_classic  * d_qc
	+ is_none          * 10.0;
}

// GPNVG-18: cuanto de este pixel pertenece a los tubos laterales (0 = tubos centrales, 1 = lateral)
// y una linea oscura suave donde el borde de los tubos centrales se superpone a los laterales.
float2 bnvg_pano_side(float2 masktc)
{
	masktc.y *= get_flip_down_scale();
	float dc = sqrt(stadium_dist(masktc, tube_center_left_x, tube_center_right_x, pano_cy, pano_radii));
	float side = smoothstep(0.97, 1.03, dc);
	float seam_w = 0.035;
	float seam = exp(-((dc - 1.0) * (dc - 1.0)) / (seam_w * seam_w));
	return float2(side, seam);
}

// Patron hexagonal fijo del haz de fibra optica ("chicken wire"). Devuelve 0..1 (1 = linea).
float bnvg_hex_lines(float2 p)
{
	const float2 s = float2(1.0, 1.7320508);
	float4 hC = floor(float4(p, p - float2(0.5, 1.0)) / s.xyxy) + 0.5;
	float4 h = float4(p - hC.xy * s, p - (hC.zw + 0.5) * s);
	float2 q = (dot(h.xy, h.xy) < dot(h.zw, h.zw)) ? h.xy : h.zw;
	q = abs(q);
	float d = max(dot(q, s * 0.5), q.x);	// 0.5 = borde de la celda
	return smoothstep(0.44, 0.5, d);
}

// Fuera del tubo: modo de fondo + carcasa del ocular alrededor del tubo
float3 bnvg_outside(float3 image, float3 half_res_blur, float lens_d)
{
	float mode = round(frac(shader_param_8.w) * 10.0);

	float3 result_blur  = clamp(half_res_blur, 0.0, 1.0);
	float3 result_black = float3(0.0, 0.0, 0.0);
	float3 result_clear = clamp(image, 0.0, 1.0);

	float is_blur  = step(mode, 0.5) * step(-0.5, mode);
	float is_black = step(0.5, mode) * step(mode, 1.5);
	float is_clear = step(1.5, mode);

	float3 bg = is_blur * result_blur + is_black * result_black + is_clear * result_clear;

	// Carcasa: anillo negro mate pegado al tubo que se funde con el fondo hacia fuera,
	// con un reflejo tenue en el aro que sujeta la lente.
	float t = saturate((lens_d - 1.0) / BNVG_BEZEL_WIDTH);
	float housing_k = smoothstep(0.55, 1.0, t);
	float rim = exp(-((t - 0.12) * (t - 0.12)) / 0.0025) * 0.035;
	float3 housing = float3(0.010, 0.010, 0.011) + rim;
	return lerp(housing, bg, housing_k);
}

// Aspect ratio correction (Credit: LVutner)

float2 aspect_ratio_correction (float2 tc)
{
	tc.x -= 0.5f;
	tc.x *= (screen_res.x / screen_res.y);
	tc.x += 0.5f;
	return tc;
}

// CRT effect (Credit: Mattias, ShaderToy)

float2 curve_texturecoords(float2 curved_tc)
{
	curved_tc = (curved_tc - 0.5) * 2.0;
	curved_tc *= 1.1;
	curved_tc.x *= 1.0 + pow((abs(curved_tc.y) / 5.0), 2.0);
	curved_tc.y *= 1.0 + pow((abs(curved_tc.x) / 4.0), 2.0);
	curved_tc  = (curved_tc / 2.0) + 0.5;
	curved_tc =  curved_tc *0.92 + 0.04;
	return curved_tc;
}

float3 make_crt_ified(float3 fragColor, float2 tc )
{
	float2 uv = curve_texturecoords(tc);
	float3 col;
	float x =  sin(0.3*timers.x+uv.y*21.0)*sin(0.7*timers.x+uv.y*29.0)*sin(0.3+0.33*timers.x+uv.y*31.0)*0.0017;

	col.r = fragColor.r;
	col.g = fragColor.g;
	col.b = fragColor.b;

	col.r += 0.08f * fragColor.r;
	col.g += 0.05f * fragColor.g;
	col.b += 0.08f * fragColor.b;

	col = clamp(col*0.6+0.4*col*col*1.0,0.0,1.0);

	float vig = (0.0 + 1.0*16.0*uv.x*uv.y*(1.0-uv.x)*(1.0-uv.y));
	col *= float(pow(abs(vig),0.3));

	col *= float3(0.95,1.05,0.95);
	col *= 2.8;

	float scans = clamp( 0.35+0.35*sin(uv.y*screen_res.y*2.0), 0.0, 1.0);

	float s = pow(scans,1.7);
	col = col*float( 0.4+0.7*s) ;

	col *= 1.0+0.01*sin(110.0*timers.x);

	float in_bounds = step(0.0, uv.x) * step(uv.x, 1.0) * step(0.0, uv.y) * step(uv.y, 1.0);
	col *= in_bounds;

	col*=1.0-0.65*float(clamp(((tc.x % 2.0)-1.0)*2.0,0.0f,1.0f));

	float comp = smoothstep( 0.1, 0.9, sin(timers.x) );

	fragColor = col;
	return fragColor;
}
// Vignette calculator — branchless

float calc_vignette (float num_tubes, float2 tc, float vignette_amount)
{
	float2 corrected_texturecoords = aspect_ratio_correction(tc);
	corrected_texturecoords.y *= get_flip_down_scale();

	float is_single_center = step(abs(num_tubes - 1.0), 0.02);
	float is_single_left   = step(abs(num_tubes - 1.1), 0.02);
	float is_single_right  = step(abs(num_tubes - 1.2), 0.02);
	float is_dual          = step(abs(num_tubes - 2.0), 0.02);
	float is_quad          = step(abs(num_tubes - 4.0), 0.02);
	float is_quad_classic  = step(abs(num_tubes - 4.1), 0.02);

	#define TUBE_VIG(center) pow(smoothstep(tube_radius, tube_radius - vignette_amount, distance(corrected_texturecoords, center)), 3)

	float vig_sc = TUBE_VIG(single_tube_centered);
	float vig_sl = TUBE_VIG(single_tube_offset_left);
	float vig_sr = TUBE_VIG(single_tube_offset_right);

	float vig_d1 = TUBE_VIG(dual_tube_offset_1);
	float vig_d2 = TUBE_VIG(dual_tube_offset_2);
	float vig_dual = 1.0 - (1.0 - vig_d1) * (1.0 - vig_d2);

	float vig_quad = calc_pano_vignette(corrected_texturecoords, vignette_amount);

	// Classic (original Beef's) quad vignette: four circular tubes, screen-blended
	float vig_q1 = TUBE_VIG(quad_tube_offset_1);
	float vig_q2 = TUBE_VIG(quad_tube_offset_2);
	float vig_q3 = TUBE_VIG(quad_tube_offset_3);
	float vig_q4 = TUBE_VIG(quad_tube_offset_4);
	float vig_quad_classic = 1.0 - (1.0 - vig_q1) * (1.0 - vig_q2) * (1.0 - vig_q3) * (1.0 - vig_q4);

	#undef TUBE_VIG

	return is_single_center * vig_sc
	+ is_single_left   * vig_sl
	+ is_single_right  * vig_sr
	+ is_dual          * vig_dual
	+ is_quad          * vig_quad
	+ is_quad_classic  * vig_quad_classic;
}

///// blur functions
float IGN_calc(float2 uv)
{
	uv = frac(uv);
	float f = 0.06711056 * uv.x + 0.00583715 * uv.y;
	return 6.28*(frac(52.9829189 * frac(f)));
}

float2x2 rot(float a)
{
	float c;
	float s;
	sincos(a,s,c);
	return float2x2 (c, s, -s, c);
}

// Luma sharpen (Credit: xwize, ShaderToy)
float3 YUVFromRGB( float3 color)
{
	return float3 (color.r * 0.299 + color.g * 0.587 + color.b * 0.114,
				   color.r * -0.147 + color.g * -0.289 + color.b * 0.436,
				color.r * 0.615 + color.g * -0.515 + color.b * -0.100);
}

float3 RGBFromYUV ( float3 color)
{
	return float3 (color.r * 1.0 + color.b * 1.140,
				   color.r * 1.0 + color.g * -0.395 + color.b * 0.581 ,
				color.r * 1.0 + color.g * 2.032);
}

float extractLuma(float3 c)
{
	return (c.r * 0.299 + c.g * 0.587 + c.b * 0.114);
}

float3 luma_sharpen(float3 image, float2 uv, float detail = 1.0)
{
	float3 yuv = YUVFromRGB(image);
	float2 imgSize = screen_res.xy;
	float accumY = 0.0;
	for(int i = -1; i <= 1; ++i) {
		for(int j = -1; j <= 1; ++j) {
			float2 offset = float2(i,j) / imgSize;
			float s = extractLuma(s_blur_2.SampleLevel(smp_rtlinear,uv + offset,0).rrr);
			float notCentre = min(float(i*i + j*j),1.0);
			accumY += s * (9.0 - notCentre*10.0);
		}
	}
	accumY *= detail / 9.0;	// detail < 1: menos realce con el mismo tono de color
	float gain = 0.9;
	accumY = (accumY + yuv.x)*gain;
	image = RGBFromYUV (float3(accumY,yuv.y,yuv.z));
	return image;
}
// Blurred depth sampling

float blurred_depth (float2 tc)
{
	float Pi = 6.28318530718;
	float Directions = 12.0;
	float Quality = 4.0;
	float Size = 6;
	float2 Radius = Size/screen_res.xy;

	float center_depth = s_position.Load( int3( (tc)*screen_res.xy, 0 ), 0 ).z;
	center_depth = (center_depth < 0.001) ? 10000.0 : center_depth;

	float depth_average = 0;
	float depth_sample;
	float weight = 0.0;
	float total_weight = 0.0;

	for(float i=1.0; i<=Quality; i++)
	{
		for( float d=0.0; d<Pi; d+=Pi/Directions)
		{
			depth_sample = s_position.Load( int3( ((tc+float2(cos(d),sin(d))*Radius*i) * screen_res.xy), 0 ), 0 ).z;
			depth_sample = (depth_sample < 0.001) ? 10000.0 : depth_sample;

			float sigma_depth = 2.0;
			float depth_diff = abs(depth_sample - center_depth);
			float bilateral = exp(-(depth_diff * depth_diff) / (2.0 * sigma_depth * sigma_depth));
			float spatial = Quality - pow((i - 1), 0.5);
			weight = bilateral * spatial;

			depth_average += depth_sample * weight;
			total_weight += weight;
		}
	}
	depth_average /= total_weight;
	return depth_average;
}
////////////////////////////////////////////////////////////////////
//////// GLITCH EFFECT /////////////////

float3 glitchEffect( float3 image, float2 tc, float power)
{
	float time = fmod(timers.x, 32.0);
	float GLITCH = saturate(power);

	float rnd0 = rand(timers.x);
	float r0 = saturate((1.0-GLITCH)*0.7 + rnd0);
	float rnd1 = rand(floor(tc.x*10.0f * r0) / (10.0f * r0) * time);
	float r1 = 0.5 - (0.5 * GLITCH) + rnd1;
	r1 = 1.0 - max( 0.0, r1);
	float rnd2 = rand(floor(tc.y*40.0f * r1) / (40.0f * r1) * time);
	float r2 = saturate(rnd2);
	float rnd3 = rand(floor(tc.y*10.0f * r0) / (10.0f * r0) * time);
	float r3 = (1.0 - saturate(rnd3 + 0.8)) - 0.1f;

	float pxrnd = rand( dot(tc.x,tc.y) + time );
	float test_result = 2.0 * step(0.5, rnd0) - 1.0;
	float ofs = 0.05 * r2 * GLITCH * test_result;
	ofs += 0.5 * pxrnd * ofs;
	tc.y += 0.1 * r3 * GLITCH;

	int NUM_SAMPLES = 10;
	float RCP_NUM_SAMPLES_F = 1.0 / (float)NUM_SAMPLES;
	float3 sum = 0.0f;
	float3 wsum = 0.0f;

	for( int i=0; i<NUM_SAMPLES; ++i )
	{
		float t = (float)i * RCP_NUM_SAMPLES_F;
		tc.x = saturate(tc.x + ofs * t);
		float3 samplecol = s_blur_2.SampleLevel(smp_rtlinear, tc, 0).rgb;
		sum += samplecol;
		wsum += 1.0f;
	}
	return sum.rgb / wsum;
}

// Bloom gather: gaussian-weighted rings over the quarter and eighth res buffers.
// A single thresholded sample of s_blur_8 gave a flat disc with a hard rim; a wide
// weighted gather falls off smoothly instead. Radius scales with resolution.

float3 bloom_gather(float2 tc)
{
	float tau = 6.28318530718;
	float px_scale = screen_res.y / 1080.0;
	float ring_step = 10.0 * px_scale;	// pixels between rings (outer ring = 3x)

	float3 sum = 0.5 * (s_blur_8.SampleLevel(smp_rtlinear, tc, 0).rgb
					  + s_blur_4.SampleLevel(smp_rtlinear, tc, 0).rgb);
	float wsum = 1.0;

	for (int i = 1; i <= 3; i++)
	{
		float w = exp(-0.5 * float(i * i) / 2.56);	// sigma = 1.6 rings
		float a0 = float(i) * 0.39;					// rotate each ring, avoids spokes

		for (int d = 0; d < 8; d++)
		{
			float s, c;
			sincos(a0 + float(d) * tau / 8.0, s, c);
			float2 offset = float2(c, s) * ring_step * float(i) / screen_res.xy;

			sum += w * 0.5 * (s_blur_8.SampleLevel(smp_rtlinear, tc + offset, 0).rgb
							+ s_blur_4.SampleLevel(smp_rtlinear, tc + offset, 0).rgb);
			wsum += w;
		}
	}

	return sum / wsum;
}

// helpers: rgb <-> hsv
float3 rgb2hsv(float3 c) {
	// from: common fast implementation
	float4 K = float4(0.0, -1.0/3.0, 2.0/3.0, -1.0);
	float4 p = (c.g < c.b) ? float4(c.bg, K.wz) : float4(c.gb, K.xy);
	float4 q = (c.r < p.x) ? float4(p.xyw, c.r) : float4(c.r, p.yzx);
	float d = q.x - min(q.w, q.y);
	float e = 1e-10;
	float h = abs(q.z + (q.w - q.y) / (6.0 * d + e));
	float s = d / (q.x + e);
	return float3(h, s, q.x);
}
float3 hsv2rgb(float3 c) {
	float3 K = float3(1.0, 2.0/3.0, 1.0/3.0);
	float3 p = abs(frac(c.x + K) * 6.0 - 3.0);
	return c.z * lerp(float3(1.0,1.0,1.0), clamp(p - 1.0, 0.0, 1.0), c.y);
}

// ------------------------------------------------------------------
// FASE 3 (BetterBeefsNVG): lluvia y vaho en la lente, desgaste del tubo.
// Coordenadas p: corregidas de aspecto, 1 unidad = alto de la pantalla.
// ------------------------------------------------------------------
float bnvg_hash1(float2 p)
{
	float3 p3 = frac(p.xyx * 0.1031);
	p3 += dot(p3, p3.yzx + 33.33);
	return frac((p3.x + p3.y) * p3.z);
}

float3 bnvg_hash3(float2 p)
{
	float3 p3 = frac(p.xyx * float3(0.1031, 0.1030, 0.0973));
	p3 += dot(p3, p3.yxz + 33.33);
	return frac((p3.xxy + p3.yzz) * p3.zyx);
}

float bnvg_vnoise(float2 p)
{
	float2 i = floor(p);
	float2 f = frac(p);
	f = f * f * (3.0 - 2.0 * f);
	return lerp(lerp(bnvg_hash1(i), bnvg_hash1(i + float2(1.0, 0.0)), f.x),
				lerp(bnvg_hash1(i + float2(0.0, 1.0)), bnvg_hash1(i + float2(1.0, 1.0)), f.x), f.y);
}

// Gotas quietas: aparecen, se quedan un rato y se secan. xy = desplazamiento de la imagen, z = mascara, w = brillo (+ claro, - oscuro)
float4 bnvg_drops_still(float2 p, float t, float cells, float seed, float density)
{
	float2 g = p * cells + seed * 17.3;
	float2 id = floor(g);
	float2 f = frac(g) - 0.5;
	float3 h0 = bnvg_hash3(id + seed);
	float life = t * lerp(0.09, 0.20, h0.x) + h0.y * 13.0;
	float cyc = floor(life);
	float k = life - cyc;
	float3 h = bnvg_hash3(id + seed + fmod(cyc, 97.0) * 7.31);
	float alive = step(h.z, density) * smoothstep(0.0, 0.05, k) * (1.0 - smoothstep(0.55, 1.0, k));
	float rad = lerp(0.09, 0.24, h.x * h.x);
	float2 d = f - (h.xy - 0.5) * 0.46;
	// ninguna gota es un circulo perfecto
	float ang = atan2(d.y, d.x + 1e-5);
	d *= 1.0 + 0.10 * sin(ang * 2.0 + h0.z * 6.283) + 0.06 * sin(ang * 3.0 + h0.y * 6.283);
	d.y *= 0.88;
	float q = saturate(1.0 - dot(d, d) / (rad * rad));	// perfil de casquete: 1 en el centro, 0 en el borde
	float m = smoothstep(0.0, 0.65, q) * alive;
	// la gota invierte la escena: cielo (claro) abajo y suelo (oscuro) arriba
	float shade = m * (d.y / rad) * 0.45 - smoothstep(0.0, 0.15, q) * smoothstep(0.55, 0.15, q) * alive * 0.16;
	return float4(-d * 2.2 / cells * q * alive, m, shade);	// la gota hace de lente: invierte lo que hay detras
}

// Gotas que resbalan: bajan a tirones y dejan un rastro fino
float4 bnvg_drops_running(float2 p, float t, float density)
{
	float2 a = float2(9.0, 2.1);
	float2 g = p * a;
	float col = floor(g.x);
	float hc = bnvg_hash1(float2(col, 3.7));
	float tt = t * lerp(0.10, 0.28, hc);
	float y = g.y - (tt + sin(tt * 12.566) * 0.055) + hc * 10.0;
	float2 id = float2(col, floor(y));
	float3 h = bnvg_hash3(id + 41.0);
	float alive = step(h.z, density);
	float x = (h.x - 0.5) * 0.5 + sin(p.y * 17.0 + h.y * 6.283) * 0.06;
	float2 d = float2((frac(g.x) - 0.5 - x) / a.x, (frac(y) - 0.78) / a.y);
	float rad = lerp(0.010, 0.020, h.y);
	float2 dh = float2(d.x, d.y * 0.8);
	float q = saturate(1.0 - dot(dh, dh) / (rad * rad));
	float head = smoothstep(0.0, 0.40, q);
	float up = frac(y);	// 0 = arriba de la celda, 0.78 = la gota
	float trail = smoothstep(rad * 0.55, rad * 0.15, abs(d.x)) * smoothstep(0.15, 0.78, up) * step(up, 0.78) * 0.45;
	float m = max(head, trail) * alive;
	// el reguero solo emborrona: si desplazara la imagen dejaria rayas horizontales
	float2 ofs = -d * 2.2 * q * alive;
	float shade = head * (dh.y / rad) * 0.45 - smoothstep(0.0, 0.15, q) * smoothstep(0.55, 0.15, q) * 0.16;
	return float4(ofs, m, shade * alive);
}

float4 bnvg_lens_drops(float2 p, float t, float amount)
{
	float4 r = bnvg_drops_still(p, t, 6.5, 1.0, amount * 0.40);
	r += bnvg_drops_still(p, t * 1.3, 17.0, 2.0, amount * 0.42) * float4(1.0, 1.0, 0.8, 0.7);
	r += bnvg_drops_running(p, t, saturate(amount - 0.20) * 0.75);
	return float4(r.xy, saturate(r.z), clamp(r.w, -0.5, 0.5));
}

// Vaho: entra desde el borde del ocular hacia el centro, con contorno irregular
float bnvg_fog_mask(float2 p, float lens_d, float amount)
{
	float n = bnvg_vnoise(p * 5.0) * 0.6 + bnvg_vnoise(p * 13.0 + 7.0) * 0.4;
	float start = 1.05 - 1.15 * amount;
	return smoothstep(start, start + 0.55, lens_d + (n - 0.5) * 0.40) * saturate(amount * 4.0);
}

// Desenfoque amplio para el vaho y el agua. El canal B sale de s_image: en s_blur_2 es la profundidad
float3 bnvg_soft_blur(float2 tc, float radius)
{
	float3 sum = float3(s_blur_2.SampleLevel(smp_rtlinear, tc, 0).rg, s_image.SampleLevel(smp_rtlinear, tc, 0).b);
	float2 px = float2(screen_res.y / screen_res.x, 1.0) * radius;
	for (int i = 1; i <= 12; i++)
	{
		float s, c;
		sincos(float(i) * 2.399963, s, c);
		float2 stc = tc + float2(c, s) * px * sqrt(float(i));
		sum += float3(s_blur_2.SampleLevel(smp_rtlinear, stc, 0).rg, s_image.SampleLevel(smp_rtlinear, stc, 0).b);
	}
	return sum / 13.0;
}

// Manchas negras fijas del tubo gastado. 0 = limpio, 1 = negro
float bnvg_spot_layer(float2 p, float cells, float seed, float density)
{
	float2 g = p * cells + seed;
	float2 id = floor(g);
	float3 h = bnvg_hash3(id + seed * 3.1);
	float size = bnvg_hash1(id + seed * 5.7 + 11.0);
	float rad = lerp(0.05, 0.20, size * size);
	float2 d = frac(g) - 0.5 - (h.xy - 0.5) * 0.55;
	// cada mancha aparece cuando el desgaste pasa de su umbral y crece un poco despues
	float grow = saturate((density - h.z) * 8.0);
	rad *= 0.5 + 0.5 * grow;
	return (1.0 - smoothstep(rad * 0.45, rad, length(d))) * step(h.z, density) * lerp(0.55, 0.92, size);
}

float bnvg_wear_spots(float2 p, float wear)
{
	float gen = floor(shader_param_8.x);	// dibujo distinto en cada generacion
	float a = bnvg_spot_layer(p, 7.0, 5.0 + gen * 13.0, wear * 0.22);
	float b = bnvg_spot_layer(p, 18.0, 9.0 + gen * 7.0, wear * 0.16);
	// el centro, donde se apunta, queda siempre limpio
	return max(a, b) * smoothstep(0.07, 0.14, distance(p, float2(0.5, 0.5)));
}

// FASE 4: ILUMINADOR INFRARROJO
// Un foco junto a los ojos no proyecta sombras visibles, asi que basta con iluminar lo que ya se ve:
// cono de luz, caida con la distancia y angulo de la superficie. Devuelve la luz (0..1) que llega al pixel.
float bnvg_ir_light(float2 tc)
{
	float2 px = floor(saturate(tc) * (screen_res.xy - 1.0)) + 0.5;
	float4 g = s_position.Load(int3(px, 0), 0);
	if (g.z < 0.001) return 0.0;	// cielo

	float3 P = float3(g.z * (px * pos_decompression_params.zw - pos_decompression_params.xy), g.z);
	float dist = length(P);
	float3 view = P / dist;

	float facing = saturate(-dot(gbuf_unpack_normal(g.xy), view));
	float beam = 0.12 + 0.88 * smoothstep(0.72, 0.98, view.z);	// foco central y algo de luz alrededor
	float reach = (1.0 - smoothstep(40.0, 80.0, dist)) / (1.0 + dist * dist / 400.0);
	float close = lerp(0.04, 1.0, smoothstep(0.7, 2.2, dist));	// que el arma no deslumbre
	return (0.35 + 0.65 * facing) * beam * reach * close;
}

// Direccion desde el ojo hasta un pixel (z = 1)
float3 bnvg_ray(float2 px)
{
	return float3(px * pos_decompression_params.zw - pos_decompression_params.xy, 1.0);
}

// FASE 4: FUSION TERMICA
// x = cuerpos, y = fuego. El fuego lo escribe bnvg_fire.h. g = posicion del pixel, solo si hay un cuerpo
float2 bnvg_heat(float2 px, out float4 g)
{
	int3 at = int3(clamp(px, 0.0, screen_res.xy - 1.0), 0);
	float2 h = s_heat.Load(at).rg;
	g = 0.0;
	[branch] if (h.r > 0.0) g = s_position.Load(at, 0);
	// Las manos y el arma propias ya llegan frias (deffer_base_hud_*.ps). Esto es solo un seguro muy de cerca
	return float2(h.r * smoothstep(0.35, 0.55, g.z * length(bnvg_ray(px))), h.g);
}

// Colores de camara termica: de morado (tibio) a amarillo claro (caliente)
float3 bnvg_iron(float t)
{
	float3 c = lerp(float3(0.12, 0.03, 0.30), float3(0.52, 0.05, 0.58), smoothstep(0.00, 0.30, t));
	c = lerp(c, float3(0.94, 0.30, 0.18), smoothstep(0.30, 0.58, t));
	c = lerp(c, float3(1.00, 0.72, 0.12), smoothstep(0.58, 0.82, t));
	return lerp(c, float3(1.00, 0.97, 0.78), smoothstep(0.82, 1.00, t));
}

// x = contorno, y = cuerpo, z = temperatura, w = fuego
float4 bnvg_thermal_mask(float2 tc)
{
	float2 px = floor(saturate(tc) * (screen_res.xy - 1.0)) + 0.5;
	float unit = screen_res.y / 1440.0;

	float4 g, gi;
	float2 c = bnvg_heat(px, g);
	float lo = c.x, hi = c.x, lo2 = c.x, hi2 = c.x;
	float sum = c.x, fire = c.y;
	float depth = g.z;
	float3 n = gbuf_unpack_normal(g.xy) * c.x;

	[unroll] for (int i = 0; i < 8; i++)
	{
		float a = 0.7853982 * i;
		float2 dir = float2(cos(a), sin(a)) * unit;
		float2 h1 = bnvg_heat(px + dir * 1.3, gi);
		depth = max(depth, gi.z);
		float2 h2 = bnvg_heat(px + dir * 2.9, gi);
		n += gbuf_unpack_normal(gi.xy) * h2.x;
		lo = min(lo, h1.x); hi = max(hi, h1.x);
		lo2 = min(lo2, h2.x); hi2 = max(hi2, h2.x);
		sum += h1.x;
		fire += h1.y + h2.y;
	}
	float edge = max(hi - lo, (hi2 - lo2) * 0.55);

	// Volumen del cuerpo, suavizado para que no se vean las arrugas de la ropa: mas radio cuanto mas cerca
	[branch] if (sum > 0.01)
	{
		float rad = unit * clamp(50.0 / max(depth, 1.0), 3.0, 14.0);
		[unroll] for (int j = 0; j < 12; j++)
		{
			float a = 2.3999632 * j;	// espiral, reparte las muestras por todo el circulo
			float2 h3 = bnvg_heat(px + float2(cos(a), sin(a)) * rad * sqrt((j + 0.5) / 12.0), gi);
			n += gbuf_unpack_normal(gi.xy) * h3.x;
		}
	}
	// Respecto a la linea de vision de este punto: si no, a los lados todo saldria frio
	float facing = saturate(-dot(n, normalize(bnvg_ray(px))) / max(length(n), 0.0001));
	float body = sum / 9.0;
	float temp = saturate(hi) * lerp(0.25, 0.95, facing * facing);
	return float4(saturate(edge * 1.4), saturate(body * 2.0), temp, saturate(fire / 17.0));
}

// Main NVG processing

float4 nvg_process(p_screen I, NVGParams params)
{
	// Setup
	float2 corrected_texturecoords = aspect_ratio_correction(I.tc0);
	float lua_param_nvg_num_tubes = frac(shader_param_8.x) * 10.0f;
	float lens_d = bnvg_lens_dist(corrected_texturecoords, lua_param_nvg_num_tubes);

	// FASE 3: estado de la lente (0..1)
	float lens_wear = bnvg_digit23(shader_param_7.x);
	float lens_fog  = bnvg_digit23(shader_param_7.y);
	float lens_rain = bnvg_digit23(shader_param_7.z);

	// Gotas: desplazan la imagen. Se anulan cerca del borde para no traer imagen de fuera del tubo
	float4 drops = float4(0.0, 0.0, 0.0, 0.0);
	if (lens_rain > 0.005 && lens_d < 1.0)
	{
		drops = bnvg_lens_drops(corrected_texturecoords, timers.x, lens_rain);
		drops *= 1.0 - smoothstep(0.82, 0.97, lens_d);
	}
	float2 lens_tc = I.tc0 + drops.xy * float2(screen_res.y / screen_res.x, 1.0);

	float3 image = s_image.SampleLevel(smp_rtlinear, lens_tc, 0).xyz;
	float ir_albedo = image.b;	// color propio de las superficies (combine_1.ps lo guarda en B)
	float3 half_res_blur = s_blur_2.SampleLevel(smp_rtlinear, lens_tc, 0).rgb;
	float3 quarter_res_blur = s_blur_4.SampleLevel(smp_rtlinear, lens_tc, 0).rgb;
	float3 eighth_res_blur = s_blur_8.SampleLevel(smp_rtlinear, lens_tc, 0).rgb;

	// Unpack MCM-driven params from shader_param_7
	// .x digito 1 = bloom(0..9), .w floor = halo*10+imgblur(0..99), .w frac = near_blur(00..99)
	float lua_bloom_strength = bnvg_digit1(shader_param_7.x) / 9.0;
	float packed_w = floor(shader_param_7.w);
	float lua_halo_intensity = floor(packed_w / 10.0) / 9.0;
	float lua_image_blur = fmod(packed_w, 10.0) / 9.0;

	// Borde del tubo suavizado (antes era un corte duro con dientes de sierra)
	float lens_aa = 5.0 / screen_res.y;
	float lens_mask = 1.0 - smoothstep(1.0 - lens_aa, 1.0, lens_d);
	float3 outside_color = bnvg_outside(image, half_res_blur, lens_d);

	if (lens_mask > 0.0)
	{
		float is_pano = step(abs(lua_param_nvg_num_tubes - 4.0), 0.02);
		float2 pano_side = bnvg_pano_side(corrected_texturecoords) * is_pano;

		// Optica del ocular: el borde del campo se ve algo desenfocado.
		// Solo .rg: en s_blur_2 el canal B es la profundidad (ver pp_blur.ps), no imagen, y aclararia el borde.
		float edge_soft = smoothstep(BNVG_EDGE_SOFT, 1.0, lens_d);
		image.rg = lerp(image.rg, half_res_blur.rg, edge_soft * 0.85);
		// GPNVG-18: los tubos laterales son vision periferica, un poco mas blandos
		image.rg = lerp(image.rg, half_res_blur.rg, pano_side.x * 0.35);

		float4 jitter = float4(
			frac(sin(dot(I.tc0, float2(12.0, 78.0) + (timers.x) )) * 12345.0),
							   frac(sin(dot(I.tc0-fmod(I.tc0,float2(3.0,3.0)/screen_res.xy), float2(12.0, 78.0) + (timers.x) )) * 22738.0),
							   frac(sin(dot(I.tc0-fmod(I.tc0,float2(3.0,3.0)/screen_res.xy), float2(12.0, 78.0) + (timers.x) )) * 78372.0),
							   frac(sin(dot(I.tc0, float2(12.0, 78.0) + (timers.x) )) * 37857.0));

		float depth = blurred_depth(I.tc0);

		// IMAGE BLUR — overall softness (0=sharp, 1=very soft)
		float img_blur = saturate(lua_image_blur);
		float3 blur_target = lerp(half_res_blur, quarter_res_blur, img_blur);
		image = lerp(image, blur_target, img_blur);

		// NEAR BLUR — additional depth-based blur for close objects (stacks on image blur)
		float lua_near_blur_strength = bnvg_near_blur;
		float lua_near_blur_range = max(bnvg_digit1(shader_param_7.z), 1.0);
		float near_factor = 1.0f - smoothstep(0, lua_near_blur_range, depth);
		float blur_mix = saturate(near_factor * lua_near_blur_strength);
		float3 near_blur_source = lerp(half_res_blur, quarter_res_blur, saturate(img_blur + 0.5));
		image = lerp(image, near_blur_source, blur_mix);

		// VAHO y GOTAS: emborronan la imagen (las gotas limpian el vaho a su paso)
		float fog_m = 0.0;
		float water = saturate(drops.z * 1.8);
		float3 lens_soft = float3(0.0, 0.0, 0.0);
		if (lens_fog > 0.005)
		{
			fog_m = bnvg_fog_mask(corrected_texturecoords, lens_d, lens_fog) * (1.0 - 0.7 * drops.z);
		}
		if (fog_m > 0.002 || water > 0.002)
		{
			lens_soft = bnvg_soft_blur(lens_tc, lerp(0.0024, 0.0055, fog_m));
			image = lerp(image, lens_soft, max(fog_m * 0.9, water * 0.95));
			image *= 1.0 + drops.w;
		}

		// FASE 4: ILUMINADOR INFRARROJO
		if (bnvg_ir_level > 0.05)
		{
			float ir = bnvg_ir_light(lens_tc) * bnvg_ir_level;
			// Raiz: de noche los colores llegan muy oscuros, y en infrarrojo todo refleja mas parecido.
			// La exponencial evita que lo cercano se queme en blanco.
			// El color guardado ya viene multiplicado por la ganancia: se compensa en parte, o al maximo lo quemaria todo.
			float ir_gain = max(floor(shader_param_8.y) / 10.0, 0.1);
			float lit = 1.0 - exp(-sqrt(max(ir_albedo, 0.0) * sqrt(0.5 / ir_gain)) * ir * BNVG_IR_GAIN);
			// Solo rellena el margen que queda hasta el punto de quemado (ver WASHOUT)
			float ir_ceil = 0.85 - (round(frac(shader_param_8.y) * 10.0) + 1.0) / 20.0;
			float ir_base = (image.r * 3.0 + image.b) / 4.0 + image.g;
			float ir_room = saturate(1.0 - ir_base / max(ir_ceil, 0.2));
			image.r += 0.95 * lit * ir_room * (1.0 - 0.8 * blur_mix) * (1.0 - 0.5 * max(fog_m, water));
		}

		// GAMMA ADJUST
		image = pow(image, params.gamma_adjust);

		// DISTANCE ATTENUATION
		if (depth < 1000 && params.dist_att_strength > 0.001)
		{
			float light_att = pow(1.0f - (smoothstep(5, 500, depth)), 0.5);
			float att_mask = 1.0 - smoothstep(0.7, 1.0, image.r + image.g);
			image.r *= lerp(1.0, light_att + 0.4f, att_mask * params.dist_att_strength);
		}

		// GLITCH EFFECT
		float lua_param_glitch_power = fmod(shader_param_8.z, 1.0f);
		image = lerp(image, glitchEffect(image, I.tc0, lua_param_glitch_power), 0.9 * step(0.001, lua_param_glitch_power));

		// CRT
		image = lerp(image, make_crt_ified(half_res_blur, I.tc0), params.crt_factor);

		// NOISE
		float lua_param_nvg_gain_current = floor(shader_param_8.y) / 10.0f;
		image.r += jitter.y * (params.noise_factor * pow(lua_param_nvg_gain_current, 0.5));

		// DESGASTE: grano que aumenta con el uso
		image.r += (jitter.y - 0.35) * lens_wear * 0.075 * sqrt(max(lua_param_nvg_gain_current, 0.1));
		image.r = max(image.r, 0.0);

		// SCINTILLATION
		float scint_threshold = params.scintillation - (1.0 - params.scintillation) * (lua_param_nvg_gain_current - 1.0f);
		image.r = max(image.r, step(scint_threshold, jitter.z));

		float washout_thresh = (round(frac(shader_param_8.y) * 10.0) + 1.0) / 20.0; // 0.05-0.50
		float threshold = 1.0 - (washout_thresh);
		// --- COLOR TINT ---
		// Convert to monochrome luminance, apply NVG color
		float luma = saturate((image.r * 3.0f + image.b) / 4.0f + image.g); // MY TONEMAP
		float3 packed_color = unpack_nvg_color();
		float3 nvg_active_color = saturate(packed_color);
		image.rgb = luma * nvg_active_color;

		// --- WASHOUT (white-hot pixels) ---
		// Transicion suave hacia fosforo saturado (color de la NVG muy claro) en vez de manchas grises planas.
		// Empieza casi donde el original (threshold - 0.05) pero termina por encima del umbral,
		// asi solo se queman las zonas realmente brillantes y el borde queda suave.
		float washout_mask = smoothstep(saturate(threshold - 0.05), threshold + 0.15, luma);
		float washout_peak = max(max(max(nvg_active_color.r, nvg_active_color.g), nvg_active_color.b), 0.001);
		float3 washout_color = lerp(nvg_active_color / washout_peak, float3(1.0, 1.0, 1.0), 0.55);
		image.rgb = lerp(image.rgb, washout_color, washout_mask);

		// --- VAHO --- velo lechoso que quita contraste
		float veil_luma = saturate(lens_soft.r * 0.75 + lens_soft.g);
		image.rgb = lerp(image.rgb, nvg_active_color * saturate(veil_luma * 0.9 + 0.035), fog_m * 0.55);

		// --- CRUSH BLACK ---
		//float crush_black = 1.0 - smoothstep(0.0, 0.10, luma);
		//image.rgb *= (1.0 - crush_black);

		// --- BLOOM (soft glow)
		// Wide gather, long quadratic ramp below the washout threshold, screen blend:
		// the glow fades out with no visible rim and never clips to a flat colour.
		float3 bloom_buf = bloom_gather(I.tc0);
		float bloom_luma = saturate((bloom_buf.r * 3.0f + bloom_buf.b) / 4.0f + bloom_buf.g); // MY TONEMAP
		float bloom_softness = 0.45; // width of the ramp below threshold (was 0.2: narrow ramp = hard rim)
		float bloom_lo = max(threshold - bloom_softness, 0.0);
		float bloom_wide = saturate((bloom_luma - bloom_lo) / max(threshold - bloom_lo, 0.001));
		bloom_wide *= bloom_wide;
		float3 hsv = rgb2hsv(nvg_active_color);
		hsv.y = lerp(hsv.y, 1.0, lua_halo_intensity);
		float targetValue = 0.75;
		hsv.z = lerp(hsv.z, targetValue, lua_halo_intensity * 0.8);
		float3 tint = hsv2rgb(hsv);
		float3 bloom_add = saturate(lua_bloom_strength * bloom_wide * tint);
		image.rgb = 1.0 - (1.0 - saturate(image.rgb)) * (1.0 - bloom_add);

		// CONTRAST
		float3 midpoint = 0.5 * nvg_active_color;
		image.rgb = saturate((image.rgb - midpoint) * params.contrast + midpoint);

		if (params.sharpen_factor > 0.001)
		{
			// sin realce donde hay vaho o agua: devolveria el detalle que acaban de borrar
			float3 sharpened = luma_sharpen(image, lens_tc, 1.0 - max(fog_m, water));
			image = lerp(image, sharpened, saturate(params.sharpen_factor));
		}

		// FASE 4: FUSION TERMICA (en todos los tubos)
		// 1-3 contorno, 4-6 relleno, 7-9 ambos; dentro de cada grupo: naranja, blanco, rojo
		if (bnvg_thermal > 0)
		{
			float4 th = bnvg_thermal_mask(lens_tc);
			uint th_code = uint(bnvg_thermal - 1) % 12u;
			uint th_style = th_code / 4u;
			uint th_col = th_code % 4u;
			bool th_iron = th_col == 3;
			float3 th_line = th_col == 0 ? float3(1.0, 0.45, 0.06) : (th_col == 1 ? float3(0.95, 0.97, 1.0) : (th_iron ? bnvg_iron(0.15 + 0.60 * th.z) : float3(1.0, 0.10, 0.05)));
			float3 th_body = th_iron ? bnvg_iron(th.z) : th_line;
			float th_fill = th_iron ? th.y * 0.85 : th.y * th.z * 0.70;
			float th_edge = th_style == 1 ? 0.0 : th.x;
			th_fill *= th_style == 0 ? 0.0 : (th_style == 1 ? 1.0 : (th_iron ? 0.85 : 0.65));
			float3 th_color = lerp(th_body, th_line, th_edge);
			float th_amount = max(th_edge, th_fill);

			// Fuego: siempre relleno
			float th_fire = saturate(th.w * 2.0) * 0.85;
			th_color = lerp(th_color, th_iron ? bnvg_iron(0.38 + 0.54 * th.w) : lerp(th_line, float3(1.0, 1.0, 1.0), 0.20 * th.w), saturate(th_fire * 1.5));
			th_amount = max(th_amount, th_fire);

			th_amount *= 1.0 - 0.6 * fog_m;
			image.rgb = lerp(image.rgb, th_color, saturate(th_amount * 0.9));
		}

		// DESGASTE: manchas negras fijas
		if (lens_wear > 0.005)
		{
			image.rgb *= 1.0 - bnvg_wear_spots(corrected_texturecoords, lens_wear);
		}

		// PATRON HEXAGONAL FIJO (fibra optica): mas visible con ganancia alta y en zonas claras
		if (params.fixed_pattern > 0.001)
		{
			float hex_cells = 34.0;	// celdas a lo alto de la pantalla
			float hex = bnvg_hex_lines(corrected_texturecoords * hex_cells);
			float hex_luma = saturate(dot(image.rgb, luma_conversion_coeff) * 2.0);
			float hex_gain = saturate(lua_param_nvg_gain_current / 2.0);
			image.rgb *= 1.0 - params.fixed_pattern * hex * hex_luma * (0.5 + 0.5 * hex_gain);
		}

		// GPNVG-18: laterales algo mas oscuros y linea de solape con los tubos centrales
		image.rgb *= 1.0 - 0.12 * pano_side.x;
		image.rgb *= 1.0 - 0.45 * pano_side.y;

		// VIGNETTE
		float lua_param_vignette_current = floor(shader_param_8.z) / 100.0f;
		float vignette = calc_vignette(lua_param_nvg_num_tubes, I.tc0, lua_param_vignette_current);
		image = saturate(image * vignette);

		// Ultimo anillo del campo: el borde de la lente oscurece un poco antes del corte
		image *= 1.0 - 0.35 * smoothstep(0.93, 1.0, lens_d);

		return float4(lerp(outside_color, image, lens_mask), 1.0);
	}
	else
	{
		return float4(outside_color, 1.0);
	}
}
