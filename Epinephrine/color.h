#pragma once
#include "Epinephrine.h"

#ifdef _MSC_VER
#pragma warning( push )
#pragma warning( disable : 4201 )
#endif

typedef union tagPIXEL32 {
	COLORREF color;
	RGBQUAD  rgb;
	struct {
		uint8_t b;
		uint8_t g;
		uint8_t r;
		uint8_t a;
	};
	uint8_t channels[ 4 ];
} PIXEL32, *PPIXEL32;

#ifdef _MSC_VER
#pragma warning( pop )
#endif

typedef struct tagHSLCOLOR {
	float h;
	float s;
	float l;
} HSLCOLOR, *PHSLCOLOR;

HSLCOLOR RGBToHSL( PIXEL32 rgb );
PIXEL32  HSLToRGB( HSLCOLOR hsl );
