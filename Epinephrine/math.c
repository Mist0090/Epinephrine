#include "Epinephrine.h"

void FastDCT1D( int *data )
{
	const int FIX_COS_PI_4 = 181;
	const int FIX_COS_3PI_8 = 98;
	const int FIX_ROT_S1 = 139;
	const int FIX_ROT_S2 = 334;

	int tmp0, tmp1, tmp2, tmp3, tmp4, tmp5, tmp6, tmp7;
	int tmp10, tmp11, tmp12, tmp13;
	int z1, z2, z3, z4, z5, z11, z13;

	tmp0 = data[ 0 ] + data[ 7 ];
	tmp7 = data[ 0 ] - data[ 7 ];
	tmp1 = data[ 1 ] + data[ 6 ];
	tmp6 = data[ 1 ] - data[ 6 ];
	tmp2 = data[ 2 ] + data[ 5 ];
	tmp5 = data[ 2 ] - data[ 5 ];
	tmp3 = data[ 3 ] + data[ 4 ];
	tmp4 = data[ 3 ] - data[ 4 ];

	tmp10 = tmp0 + tmp3;
	tmp13 = tmp0 - tmp3;
	tmp11 = tmp1 + tmp2;
	tmp12 = tmp1 - tmp2;

	data[ 0 ] = tmp10 + tmp11;
	data[ 4 ] = tmp10 - tmp11;

	z1 = ( ( tmp12 + tmp13 ) * FIX_COS_PI_4 ) >> 8;
	data[ 2 ] = tmp13 + z1;
	data[ 6 ] = tmp13 - z1;

	tmp10 = tmp4 + tmp5;
	tmp11 = tmp5 + tmp6;
	tmp12 = tmp6 + tmp7;

	z5 = ( ( tmp10 - tmp12 ) * FIX_COS_3PI_8 ) >> 8;
	z2 = ( ( tmp10 * FIX_ROT_S1 ) >> 8 ) + z5;
	z4 = ( ( tmp12 * FIX_ROT_S2 ) >> 8 ) + z5;
	z3 = ( tmp11 * FIX_COS_PI_4 ) >> 8;

	z11 = tmp7 + z3;
	z13 = tmp7 - z3;

	data[ 5 ] = z13 + z2;
	data[ 3 ] = z13 - z2;
	data[ 1 ] = z11 + z4;
	data[ 7 ] = z11 - z4;
}

void FastIDCT1D( int *data )
{
	const int FIX_SQRT2 = 362;
	const int FIX_INV_ROT_S0 = 473;
	const int FIX_INV_ROT_S1 = 277;
	const int FIX_INV_ROT_S2 = -669;
	const int IDCT_NORM_SHIFT = 3;

	int tmp0, tmp1, tmp2, tmp3, tmp4, tmp5, tmp6, tmp7;
	int tmp10, tmp11, tmp12, tmp13;
	int z5, z10, z11, z12, z13;

	tmp0 = data[ 0 ];
	tmp1 = data[ 2 ];
	tmp2 = data[ 4 ];
	tmp3 = data[ 6 ];

	tmp10 = tmp0 + tmp2;
	tmp11 = tmp0 - tmp2;

	tmp13 = tmp1 + tmp3;
	tmp12 = ( ( ( tmp1 - tmp3 ) * FIX_SQRT2 ) >> 8 ) - tmp13;

	tmp0 = tmp10 + tmp13;
	tmp3 = tmp10 - tmp13;
	tmp1 = tmp11 + tmp12;
	tmp2 = tmp11 - tmp12;

	tmp4 = data[ 1 ];
	tmp5 = data[ 3 ];
	tmp6 = data[ 5 ];
	tmp7 = data[ 7 ];

	z13 = tmp6 + tmp5;
	z10 = tmp6 - tmp5;
	z11 = tmp4 + tmp7;
	z12 = tmp4 - tmp7;

	tmp7 = z11 + z13;
	tmp11 = ( ( z11 - z13 ) * FIX_SQRT2 ) >> 8;

	z5 = ( ( z10 + z12 ) * FIX_INV_ROT_S0 ) >> 8;
	tmp10 = ( ( z12 * FIX_INV_ROT_S1 ) >> 8 ) - z5;
	tmp12 = ( ( z10 * FIX_INV_ROT_S2 ) >> 8 ) + z5;

	tmp6 = tmp12 - tmp7;
	tmp5 = tmp11 - tmp6;
	tmp4 = tmp10 + tmp5;

	data[ 0 ] = ( tmp0 + tmp7 ) >> IDCT_NORM_SHIFT;
	data[ 7 ] = ( tmp0 - tmp7 ) >> IDCT_NORM_SHIFT;
	data[ 1 ] = ( tmp1 + tmp6 ) >> IDCT_NORM_SHIFT;
	data[ 6 ] = ( tmp1 - tmp6 ) >> IDCT_NORM_SHIFT;
	data[ 2 ] = ( tmp2 + tmp5 ) >> IDCT_NORM_SHIFT;
	data[ 5 ] = ( tmp2 - tmp5 ) >> IDCT_NORM_SHIFT;
	data[ 3 ] = ( tmp3 + tmp4 ) >> IDCT_NORM_SHIFT;
	data[ 4 ] = ( tmp3 - tmp4 ) >> IDCT_NORM_SHIFT;
}

#define DEFAULT_XOR_SEED 0x1337BEEFu

uint32_t xor_seed = DEFAULT_XOR_SEED;

float    sinTable[ SIN_TABLE_SIZE ];

void SeedXorshift32( uint32_t seed )
{
	xor_seed = ( seed != 0 ) ? seed : DEFAULT_XOR_SEED;
}

void InitFastSin( void )
{
	int idx;

	for( idx = 0; idx < SIN_TABLE_SIZE; idx++ )
	{
		sinTable[ idx ] = sinf( ( float ) idx * ( TWO_PI / ( float ) SIN_TABLE_SIZE ) );
	}
}
