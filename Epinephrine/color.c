#include "Epinephrine.h"

HSLCOLOR RGBToHSL( PIXEL32 rgb )
{
	const float RGB_SCALE = 255.0f;

	float norm_r = ( float ) rgb.r / RGB_SCALE;
	float norm_g = ( float ) rgb.g / RGB_SCALE;
	float norm_b = ( float ) rgb.b / RGB_SCALE;

	float rgb_min = min( min( norm_r, norm_g ), norm_b );
	float rgb_max = max( max( norm_r, norm_g ), norm_b );
	float delta = rgb_max - rgb_min;

	HSLCOLOR hsl;
	hsl.h = 0.0f;
	hsl.s = 0.0f;
	hsl.l = ( rgb_max + rgb_min ) * 0.5f;

	if( delta > 0.0f )
	{
		float half_delta = delta * 0.5f;
		float delta_r = ( ( ( rgb_max - norm_r ) / 6.0f ) + half_delta ) / delta;
		float delta_g = ( ( ( rgb_max - norm_g ) / 6.0f ) + half_delta ) / delta;
		float delta_b = ( ( ( rgb_max - norm_b ) / 6.0f ) + half_delta ) / delta;

		hsl.s = ( hsl.l < 0.5f )
			? ( delta / ( rgb_max + rgb_min ) )
			: ( delta / ( ( 2.0f - rgb_max ) - rgb_min ) );

		if( norm_r == rgb_max )
		{
			hsl.h = delta_b - delta_g;
		}
		else if( norm_g == rgb_max )
		{
			hsl.h = ( 1.0f / 3.0f ) + delta_r - delta_b;
		}
		else
		{
			hsl.h = ( 2.0f / 3.0f ) + delta_g - delta_r;
		}

		if( hsl.h < 0.0f )
		{
			hsl.h += 1.0f;
		}
		else if( hsl.h >= 1.0f )
		{
			hsl.h -= 1.0f;
		}
	}

	return hsl;
}

PIXEL32 HSLToRGB( HSLCOLOR hsl )
{
	const float RGB_SCALE = 255.0f;
	const int   HUE_SECTORS = 6;

	float r = hsl.l;
	float g = hsl.l;
	float b = hsl.l;

	float peak = ( hsl.l <= 0.5f )
		? ( hsl.l * ( 1.0f + hsl.s ) )
		: ( ( hsl.l + hsl.s ) - ( hsl.l * hsl.s ) );

	if( peak > 0.0f )
	{
		float base = ( hsl.l * 2.0f ) - peak;
		float chroma = ( peak - base ) / peak;

		float scaled_h = hsl.h * ( float ) HUE_SECTORS;
		int   sector = ( int ) scaled_h;
		float fract = scaled_h - ( float ) sector;

		float ramp = peak * chroma * fract;
		float rising = base + ramp;
		float falling = peak - ramp;

		switch( sector % HUE_SECTORS )
		{
			case 0:
				r = peak;
				g = rising;
				b = base;
				break;
			case 1:
				r = falling;
				g = peak;
				b = base;
				break;
			case 2:
				r = base;
				g = peak;
				b = rising;
				break;
			case 3:
				r = base;
				g = falling;
				b = peak;
				break;
			case 4:
				r = rising;
				g = base;
				b = peak;
				break;
			case 5:
				r = peak;
				g = base;
				b = falling;
				break;
		}
	}

	PIXEL32 rgb;
	rgb.color = 0;
	rgb.r = ( uint8_t ) ( r * RGB_SCALE );
	rgb.g = ( uint8_t ) ( g * RGB_SCALE );
	rgb.b = ( uint8_t ) ( b * RGB_SCALE );

	return rgb;
}
