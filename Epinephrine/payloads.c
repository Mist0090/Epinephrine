#include "Epinephrine.h"

#pragma region GDI
PIXEL32 *ScrBuf = NULL;
PIXEL32 *TmpBuf = NULL;

int      X = 0;
int      Y = 0;
int      Width = 0;
int      Height = 0;

HDC      hDeskDC = NULL;
HDC      hMemDC = NULL;
HBITMAP  hbmTemp = NULL;
HBITMAP  hbmOld = NULL;

void InitScreen( void )
{
	const WORD BITS_PER_PIXEL = 32;

	BITMAPINFOHEADER bmi;
	size_t           buffer_bytes;

	X = GetSystemMetrics( SM_XVIRTUALSCREEN );
	Y = GetSystemMetrics( SM_YVIRTUALSCREEN );
	Width = GetSystemMetrics( SM_CXVIRTUALSCREEN );
	Height = GetSystemMetrics( SM_CYVIRTUALSCREEN );

	hDeskDC = GetDC( HWND_DESKTOP );
	hMemDC = CreateCompatibleDC( hDeskDC );

	buffer_bytes = ( size_t )Width * ( size_t )Height * sizeof( PIXEL32 );
	TmpBuf = ( PIXEL32 * )malloc( buffer_bytes );

	memset( &bmi, 0, sizeof( bmi ) );
	bmi.biSize = sizeof( BITMAPINFOHEADER );
	bmi.biWidth = Width;
	bmi.biHeight = -Height;
	bmi.biPlanes = 1;
	bmi.biBitCount = BITS_PER_PIXEL;
	bmi.biCompression = BI_RGB;

	hbmTemp = CreateDIBSection( hMemDC, ( const BITMAPINFO * )&bmi, DIB_RGB_COLORS, ( void ** )&ScrBuf, NULL, 0 );
	hbmOld = SelectObject( hMemDC, hbmTemp );
}

void FreeScreen( void )
{
	if( TmpBuf != NULL )
	{
		free( TmpBuf );
		TmpBuf = NULL;
	}

	if( hMemDC != NULL )
	{
		if( hbmOld != NULL )
		{
			SelectObject( hMemDC, hbmOld );
			hbmOld = NULL;
		}
		DeleteDC( hMemDC );
		hMemDC = NULL;
	}

	if( hbmTemp != NULL )
	{
		DeleteObject( hbmTemp );
		hbmTemp = NULL;
		ScrBuf = NULL;
	}

	if( hDeskDC != NULL )
	{
		ReleaseDC( HWND_DESKTOP, hDeskDC );
		hDeskDC = NULL;
	}
}

static void GdiEffect1( int w, int h, int i )
{
	const int GLITCH_ITERATIONS = 6;
	const int MIN_BLOCK_SIZE = 64;
	const int MAX_JITTER_OFFSET = 30;
	const int JITTER_RANGE = ( MAX_JITTER_OFFSET * 2 ) + 1;
	const int ZOOM_STEP = 8;

	int iter;

	if( w <= ( MIN_BLOCK_SIZE * 2 ) || h <= ( MIN_BLOCK_SIZE * 2 ) )
	{
		return;
	}

	for( iter = 0; iter < GLITCH_ITERATIONS; iter++ )
	{
		int block_w = ( Xorshift32( ) % ( w / 3 ) ) + MIN_BLOCK_SIZE;
		int block_h = ( Xorshift32( ) % ( h / 3 ) ) + MIN_BLOCK_SIZE;

		int src_x = Xorshift32( ) % ( w - block_w );
		int src_y = Xorshift32( ) % ( h - block_h );

		int dst_x = src_x + ( ( Xorshift32( ) % JITTER_RANGE ) - MAX_JITTER_OFFSET );
		int dst_y = src_y + ( ( Xorshift32( ) % JITTER_RANGE ) - MAX_JITTER_OFFSET );

		DWORD rop = ( iter & 1 ) ? SRCINVERT : SRCPAINT;

		BitBlt( hDeskDC, X + dst_x, Y + dst_y, block_w, block_h, hDeskDC, X + src_x, Y + src_y, rop );
	}

	int zoom = ( i & 1 ) ? ZOOM_STEP : -ZOOM_STEP;
	StretchBlt( hDeskDC, X - zoom, Y - zoom, w + ( zoom * 2 ), h + ( zoom * 2 ), hDeskDC, X, Y, w, h, SRCCOPY );
}

static void GdiEffect2( int w, int h, int i )
{
	const int BASE_TWIST = 24;
	const int MAX_JITTER = 8;
	const int JITTER_RANGE = ( MAX_JITTER * 2 ) + 1;
	const int SHRINK_MARGIN = 16;
	const int INVERT_INTERVAL = 4;

	POINT dst_pts[ 3 ];

	int base_dir = ( i & 1 ) ? BASE_TWIST : -BASE_TWIST;
	int jitter = ( Xorshift32( ) % JITTER_RANGE ) - MAX_JITTER;
	int twist = base_dir + jitter;

	dst_pts[ 0 ].x = X + SHRINK_MARGIN + twist;
	dst_pts[ 0 ].y = Y + SHRINK_MARGIN - twist;

	dst_pts[ 1 ].x = X + w - SHRINK_MARGIN + twist;
	dst_pts[ 1 ].y = Y + SHRINK_MARGIN + twist;

	dst_pts[ 2 ].x = X + SHRINK_MARGIN - twist;
	dst_pts[ 2 ].y = Y + h - SHRINK_MARGIN - twist;

	PlgBlt( hDeskDC, dst_pts, hDeskDC, X, Y, w, h, NULL, 0, 0 );

	if( ( i % INVERT_INTERVAL ) == 0 )
	{
		BitBlt( hDeskDC, X, Y, w, h, hDeskDC, X, Y, DSTINVERT );
	}
}

static void GdiEffect3( int w, int h, int i )
{
	const int MELT_ITERATIONS = 20;
	const int MIN_SLICE_WIDTH = 8;
	const int SLICE_WIDTH_RANGE = 40;
	const int MIN_DROP_OFFSET = 5;
	const int DROP_OFFSET_RANGE = 25;

	const int TEAR_ITERATIONS = 12;
	const int MIN_BAND_HEIGHT = 4;
	const int BAND_HEIGHT_RANGE = 32;
	const int MAX_TEAR_SHIFT = 40;
	const int TEAR_SHIFT_RANGE = ( MAX_TEAR_SHIFT * 2 ) + 1;
	const int INVERT_INTERVAL = 3;

	int iter;

	( void )i;

	for( iter = 0; iter < MELT_ITERATIONS; iter++ )
	{
		int slice_w = ( Xorshift32( ) % SLICE_WIDTH_RANGE ) + MIN_SLICE_WIDTH;
		int src_x = Xorshift32( ) % ( w - slice_w );
		int drop_y = ( Xorshift32( ) % DROP_OFFSET_RANGE ) + MIN_DROP_OFFSET;

		BitBlt( hDeskDC, X + src_x, Y + drop_y, slice_w, h - drop_y,
			hDeskDC, X + src_x, Y, SRCCOPY );
	}

	for( iter = 0; iter < TEAR_ITERATIONS; iter++ )
	{
		int band_h = ( Xorshift32( ) % BAND_HEIGHT_RANGE ) + MIN_BAND_HEIGHT;
		int src_y = Xorshift32( ) % ( h - band_h );
		int shift_x = ( Xorshift32( ) % TEAR_SHIFT_RANGE ) - MAX_TEAR_SHIFT;

		DWORD rop = ( ( iter % INVERT_INTERVAL ) == 0 ) ? NOTSRCCOPY : SRCINVERT;

		BitBlt( hDeskDC, X + shift_x, Y + src_y, w, band_h,
			hDeskDC, X, Y + src_y, rop );
	}
}

static void GdiEffect4( int w, int h, int i )
{
	const int MAX_SHAKE_OFFSET = 16;
	const int SHAKE_RANGE = ( MAX_SHAKE_OFFSET * 2 ) + 1;
	const int ZOOM_SPEED = 17;
	const int ZOOM_MASK = 63;
	const int MIN_ZOOM_INSET = 10;

	int shake_x = ( Xorshift32( ) % SHAKE_RANGE ) - MAX_SHAKE_OFFSET;
	int shake_y = ( Xorshift32( ) % SHAKE_RANGE ) - MAX_SHAKE_OFFSET;

	BitBlt( hDeskDC, X + shake_x, Y + shake_y, w, h, hDeskDC, X, Y, SRCCOPY );

	int zoom = ( ( i * ZOOM_SPEED ) & ZOOM_MASK ) + MIN_ZOOM_INSET;

	StretchBlt( hDeskDC, X + zoom, Y + zoom, w - ( zoom * 2 ), h - ( zoom * 2 ), hDeskDC, X, Y, w, h, SRCERASE );
}

static void GdiEffect5( int w, int h, int i )
{
	const int SWAP_ITERATIONS = 10;
	const int MIN_BLOCK_SIZE = 32;

	int half_w = w / 2;
	int half_h = h / 2;
	int flip_mode = i & 3;
	int iter;

	if( flip_mode == 0 || flip_mode == 2 )
	{
		StretchBlt( hDeskDC, X + w - 1, Y, -half_w, h,
			hDeskDC, X, Y, half_w, h, SRCCOPY );
	}
	else
	{
		StretchBlt( hDeskDC, X, Y + h - 1, w, -half_h,
			hDeskDC, X, Y, w, half_h, SRCINVERT );
	}

	for( iter = 0; iter < SWAP_ITERATIONS; iter++ )
	{
		int block_w = ( Xorshift32( ) % ( w / 4 ) ) + MIN_BLOCK_SIZE;
		int block_h = ( Xorshift32( ) % ( h / 4 ) ) + MIN_BLOCK_SIZE;

		int src_x = Xorshift32( ) % ( w - block_w );
		int src_y = Xorshift32( ) % ( h - block_h );
		int dst_x = Xorshift32( ) % ( w - block_w );
		int dst_y = Xorshift32( ) % ( h - block_h );

		DWORD rop = ( iter & 1 ) ? SRCINVERT : NOTSRCCOPY;

		BitBlt( hDeskDC, X + dst_x, Y + dst_y, block_w, block_h,
			hDeskDC, X + src_x, Y + src_y, rop );
	}
}

static void GdiEffect6( int w, int h, int i )
{
	const int BASE_SHEAR = 45;
	const int MAX_SHEAR_JITTER = 15;
	const int SHEAR_JITTER_SPAN = ( MAX_SHEAR_JITTER * 2 ) + 1;
	const int MAX_BOUNCE_Y = 10;
	const int BOUNCE_Y_SPAN = ( MAX_BOUNCE_Y * 2 ) + 1;

	const int SLICE_ITERATIONS = 14;
	const int MIN_SLICE_HEIGHT = 4;
	const int SLICE_HEIGHT_SPAN = 24;
	const int MAX_SHIFT_X = 60;
	const int SHIFT_X_SPAN = ( MAX_SHIFT_X * 2 ) + 1;
	const int PAINT_INTERVAL = 3;

	POINT dst_pts[ 3 ];
	int iter;

	int base_dir = ( i & 1 ) ? BASE_SHEAR : -BASE_SHEAR;
	int jitter = ( ( int )( Xorshift32( ) % SHEAR_JITTER_SPAN ) ) - MAX_SHEAR_JITTER;
	int shear = base_dir + jitter;
	int bounce_y = ( ( int )( Xorshift32( ) % BOUNCE_Y_SPAN ) ) - MAX_BOUNCE_Y;

	dst_pts[ 0 ].x = X + shear;
	dst_pts[ 0 ].y = Y + bounce_y;

	dst_pts[ 1 ].x = X + w + shear;
	dst_pts[ 1 ].y = Y - bounce_y;

	dst_pts[ 2 ].x = X - shear;
	dst_pts[ 2 ].y = Y + h + bounce_y;

	PlgBlt( hDeskDC, dst_pts, hDeskDC, X, Y, w, h, NULL, 0, 0 );

	for( iter = 0; iter < SLICE_ITERATIONS; iter++ )
	{
		int slice_h = ( Xorshift32( ) % SLICE_HEIGHT_SPAN ) + MIN_SLICE_HEIGHT;
		int src_y = Xorshift32( ) % ( h - slice_h );
		int shift_x = ( ( int )( Xorshift32( ) % SHIFT_X_SPAN ) ) - MAX_SHIFT_X;

		DWORD rop = ( ( iter % PAINT_INTERVAL ) == 0 ) ? SRCPAINT : SRCINVERT;

		BitBlt( hDeskDC, X + shift_x, Y + src_y, w, slice_h,
			hDeskDC, X, Y + src_y, rop );
	}
}

static void GdiEffect7( int w, int h, int i )
{
	static const int SIN_TABLE[ 16 ] = {
		0, 98, 181, 237, 256, 237, 181, 98,
		0, -98, -181, -237, -256, -237, -181, -98
	};

	const int   TABLE_MASK = 15;
	const int   PHASE_STEP = 3;
	const float SIN_SCALE = 4096.0f;
	const float BASE_ZOOM = 1.03f;
	const float PULSE_ZOOM_IN = 0.08f;
	const float PULSE_ZOOM_OUT = -0.02f;
	const int   PULSE_INTERVAL = 4;

	int   table_idx = ( i * PHASE_STEP ) & TABLE_MASK;
	float sin_val = ( float )SIN_TABLE[ table_idx ] / SIN_SCALE;
	float scale_val = BASE_ZOOM + ( ( ( i % PULSE_INTERVAL ) == 0 ) ? PULSE_ZOOM_IN : PULSE_ZOOM_OUT );

	float center_x = ( float )( X + ( w / 2 ) );
	float center_y = ( float )( Y + ( h / 2 ) );

	float hw = w * 0.5f;
	float hh = h * 0.5f;

	POINT pts[ 3 ];

	float rx[ 3 ];
	float ry[ 3 ];

	rx[ 0 ] = -hw;
	rx[ 1 ] = hw;
	rx[ 2 ] = -hw;

	ry[ 0 ] = -hh;
	ry[ 1 ] = -hh;
	ry[ 2 ] = hh;

	for( int k = 0; k < 3; k++ )
	{
		pts[ k ].x = ( LONG )( center_x + ( rx[ k ] * scale_val - ry[ k ] * sin_val ) );
		pts[ k ].y = ( LONG )( center_y + ( rx[ k ] * sin_val + ry[ k ] * scale_val ) );
	}

	HDC hTempDC = CreateCompatibleDC( hDeskDC );
	HBITMAP hTempBmp = CreateCompatibleBitmap( hDeskDC, w, h );
	HGDIOBJ hOldBmp = SelectObject( hTempDC, hTempBmp );

	PlgBlt( hTempDC, pts, hDeskDC, X, Y, w, h, NULL, 0, 0 );

	DWORD rop = ( ( i & 7 ) == 0 ) ? SRCINVERT : SRCCOPY;
	BitBlt( hDeskDC, X, Y, w, h, hTempDC, 0, 0, rop );

	SelectObject( hTempDC, hOldBmp );
	DeleteObject( hTempBmp );
	DeleteDC( hTempDC );
}

static void GdiEffect8( int w, int h, int i )
{
	const int BAR_ITERATIONS = 8;
	const int MIN_BAR_THICK = 4;
	const int BAR_THICK_SPAN = 28;
	const int ICON_ITERATIONS = 12;
	const int MAX_SHAKE = 10;
	const int SHAKE_SPAN = ( MAX_SHAKE * 2 ) + 1;

	int iter;

	for( iter = 0; iter < BAR_ITERATIONS; iter++ )
	{
		COLORREF neon_color = RGB( ( Xorshift32( ) & 1 ) ? 255 : 0, ( Xorshift32( ) & 1 ) ? 255 : 0, ( Xorshift32( ) & 1 ) ? 255 : 0 );

		if( neon_color == RGB( 0, 0, 0 ) )
		{
			neon_color = RGB( 255, 0, 255 );
		}

		HBRUSH brush = CreateSolidBrush( neon_color );
		HBRUSH old_brush = ( HBRUSH )SelectObject( hDeskDC, brush );

		if( iter & 1 )
		{
			int bar_h = ( Xorshift32( ) % BAR_THICK_SPAN ) + MIN_BAR_THICK;
			int bar_y = Xorshift32( ) % ( h - bar_h );
			PatBlt( hDeskDC, X, Y + bar_y, w, bar_h, PATINVERT );
		}
		else
		{
			int bar_w = ( Xorshift32( ) % BAR_THICK_SPAN ) + MIN_BAR_THICK;
			int bar_x = Xorshift32( ) % ( w - bar_w );
			PatBlt( hDeskDC, X + bar_x, Y, bar_w, h, PATINVERT );
		}

		SelectObject( hDeskDC, old_brush );
		DeleteObject( brush );
	}

	HICON icon = LoadIconW( NULL, ( i & 1 ) ? IDI_ERROR : IDI_WARNING );
	for( iter = 0; iter < ICON_ITERATIONS; iter++ )
	{
		int icon_x = X + ( int )( Xorshift32( ) % w );
		int icon_y = Y + ( int )( Xorshift32( ) % h );
		DrawIcon( hDeskDC, icon_x, icon_y, icon );
	}

	int shake_x = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE;
	int shake_y = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE;
	BitBlt( hDeskDC, X + shake_x, Y + shake_y, w, h, hDeskDC, X, Y, SRCCOPY );
}

static void GdiEffect9( int w, int h, int i )
{
	static LPCWSTR CURSORS[ 4 ] = { IDC_ARROW, IDC_WAIT, IDC_NO, IDC_CROSS };

	const int   CURSOR_COUNT = 24;
	const float ROTATION_SPEED = 0.3f;
	const int   RADIUS_FRAME_STEP = 23;
	const int   RADIUS_INDEX_STEP = 35;
	const int   MIN_ORBIT_RADIUS = 16;

	const int   TUNNEL_STEPS = 3;
	const int   TUNNEL_STEP_SIZE = 24;
	const int   TUNNEL_JITTER_SPEED = 11;
	const int   TUNNEL_JITTER_MASK = 15;

	int   center_x = X + ( w / 2 );
	int   center_y = Y + ( h / 2 );
	int   half_w = w / 2;
	float frame_f = ( float )i;

	HCURSOR cursor = LoadCursorW( NULL, CURSORS[ i & 3 ] );
	int     iter;
	int     step;

	for( iter = 0; iter < CURSOR_COUNT; iter++ )
	{
		float angle = ( frame_f * ROTATION_SPEED ) + ( ( float )iter * ( TWO_PI / ( float )CURSOR_COUNT ) );
		int   spread = ( ( i * RADIUS_FRAME_STEP ) + ( iter * RADIUS_INDEX_STEP ) ) % half_w;
		float radius = ( float )( spread + MIN_ORBIT_RADIUS );

		int pos_x = center_x + ( int )( FastCos( angle ) * radius );
		int pos_y = center_y + ( int )( FastSin( angle ) * radius );

		DrawIcon( hDeskDC, pos_x, pos_y, ( HICON )cursor );
	}

	for( step = 1; step <= TUNNEL_STEPS; step++ )
	{
		int offset_x = ( step * TUNNEL_STEP_SIZE ) + ( ( i * TUNNEL_JITTER_SPEED ) & TUNNEL_JITTER_MASK );
		int offset_y = ( offset_x * h ) / w;

		StretchBlt( hDeskDC, X + offset_x, Y + offset_y, w - ( offset_x * 2 ), h - ( offset_y * 2 ),
			hDeskDC, X, Y, w, h, NOTSRCCOPY );
	}
}

static void GdiEffect10( int w, int h, int i )
{
	const float TIME_STEP = 0.25f;
	const float SWAY_AMPLITUDE = 0.14f;
	const float BASE_SCALE = 0.94f;
	const float PULSE_FREQUENCY = 1.5f;
	const float PULSE_AMPLITUDE = 0.04f;

	float phase = ( float )i * TIME_STEP;
	float sin_val = FastSin( phase ) * SWAY_AMPLITUDE;
	float scale_val = BASE_SCALE + ( FastCos( phase * PULSE_FREQUENCY ) * PULSE_AMPLITUDE );

	float half_w = ( float )w * 0.5f;
	float half_h = ( float )h * 0.5f;

	float tl_x = -half_w;
	float tl_y = -half_h;
	float tr_x = half_w;
	float tr_y = -half_h;
	float bl_x = -half_w;
	float bl_y = half_h;

	POINT dst_pts[ 3 ];

	dst_pts[ 0 ].x = X + ( int )( half_w + ( ( tl_x * scale_val ) - ( tl_y * sin_val ) ) );
	dst_pts[ 0 ].y = Y + ( int )( half_h + ( ( tl_x * sin_val ) + ( tl_y * scale_val ) ) );

	dst_pts[ 1 ].x = X + ( int )( half_w + ( ( tr_x * scale_val ) - ( tr_y * sin_val ) ) );
	dst_pts[ 1 ].y = Y + ( int )( half_h + ( ( tr_x * sin_val ) + ( tr_y * scale_val ) ) );

	dst_pts[ 2 ].x = X + ( int )( half_w + ( ( bl_x * scale_val ) - ( bl_y * sin_val ) ) );
	dst_pts[ 2 ].y = Y + ( int )( half_h + ( ( bl_x * sin_val ) + ( bl_y * scale_val ) ) );

	PlgBlt( hDeskDC, dst_pts, hDeskDC, X, Y, w, h, NULL, 0, 0 );
}

static void GdiEffect11( int w, int h, int i )
{
	const int   TRIANGLE_COUNT = 4;
	const int   VERTICES_PER_POLY = 3;
	const float ROTATION_SPEED = 0.2f;
	const int   RADIUS_FRAME_STEP = 29;
	const int   RADIUS_INDEX_STEP = 140;
	const int   MIN_RADIUS = 80;
	const float QUARTER_TURN = TWO_PI / 4.0f;

	int    old_rop = SetROP2( hDeskDC, R2_NOT );
	HPEN   null_pen = ( HPEN )GetStockObject( NULL_PEN );
	HBRUSH brush = ( HBRUSH )GetStockObject( WHITE_BRUSH );
	HPEN   old_pen = ( HPEN )SelectObject( hDeskDC, null_pen );
	HBRUSH old_brush = ( HBRUSH )SelectObject( hDeskDC, brush );

	float phase = ( float )i * ROTATION_SPEED;
	int   center_x = X + ( w / 2 );
	int   center_y = Y + ( h / 2 );
	int   half_w = w / 2;
	int   iter;
	int   vert;

	for( iter = 0; iter < TRIANGLE_COUNT; iter++ )
	{
		int   spread = ( ( i * RADIUS_FRAME_STEP ) + ( iter * RADIUS_INDEX_STEP ) ) % half_w;
		float radius = ( float )( spread + MIN_RADIUS );
		float dir = ( iter & 1 ) ? 1.0f : -1.0f;
		float base_angle = ( phase * dir ) + ( ( float )iter * QUARTER_TURN );

		POINT poly[ 3 ];

		for( vert = 0; vert < VERTICES_PER_POLY; vert++ )
		{
			float angle = base_angle + ( ( float )vert * ( TWO_PI / ( float )VERTICES_PER_POLY ) );
			poly[ vert ].x = center_x + ( int )( FastCos( angle ) * radius );
			poly[ vert ].y = center_y + ( int )( FastSin( angle ) * radius );
		}

		Polygon( hDeskDC, poly, VERTICES_PER_POLY );
	}

	SelectObject( hDeskDC, old_brush );
	SelectObject( hDeskDC, old_pen );
	SetROP2( hDeskDC, old_rop );
}

static void GdiEffect12( int w, int h, int i )
{
	const int BEAT_INTERVAL = 4;
	const int BEAT_EXPAND = 48;
	const int NORMAL_EXPAND = 12;

	int   is_beat = ( ( i % BEAT_INTERVAL ) == 0 );
	int   expand = is_beat ? BEAT_EXPAND : NORMAL_EXPAND;
	DWORD rop = is_beat ? SRCINVERT : SRCCOPY;

	StretchBlt( hDeskDC, X - expand, Y - expand, w + ( expand * 2 ), h + ( expand * 2 ),
		hDeskDC, X, Y, w, h, rop );

	int quarter_w = w / 4;
	int quarter_h = h / 4;

	StretchBlt( hDeskDC, X, Y, quarter_w, quarter_h,
		hDeskDC, X, Y, w, h, NOTSRCCOPY );

	StretchBlt( hDeskDC, X + w - quarter_w, Y + h - quarter_h, quarter_w, quarter_h,
		hDeskDC, X, Y, w, h, NOTSRCCOPY );
}

static void GdiEffect13( int w, int h, int i )
{
	const int SLICE_ITERATIONS = 10;
	const int MIN_SLICE_THICK = 4;
	const int SLICE_THICK_SPAN = 24;
	const int MAX_SHIFT_OFFSET = 40;
	const int SHIFT_OFFSET_SPAN = ( MAX_SHIFT_OFFSET * 2 ) + 1;

	int iter;

	( void )i;

	for( iter = 0; iter < SLICE_ITERATIONS; iter++ )
	{
		int slice_h = ( Xorshift32( ) % SLICE_THICK_SPAN ) + MIN_SLICE_THICK;
		int src_y = Xorshift32( ) % ( h - slice_h );
		int shift_x = ( ( int )( Xorshift32( ) % SHIFT_OFFSET_SPAN ) ) - MAX_SHIFT_OFFSET;

		BitBlt( hDeskDC, X + shift_x, Y + src_y, w, slice_h,
			hDeskDC, X, Y + src_y, SRCPAINT );
	}

	for( iter = 0; iter < SLICE_ITERATIONS; iter++ )
	{
		int slice_w = ( Xorshift32( ) % SLICE_THICK_SPAN ) + MIN_SLICE_THICK;
		int src_x = Xorshift32( ) % ( w - slice_w );
		int shift_y = ( ( int )( Xorshift32( ) % SHIFT_OFFSET_SPAN ) ) - MAX_SHIFT_OFFSET;

		BitBlt( hDeskDC, X + src_x, Y + shift_y, slice_w, h,
			hDeskDC, X + src_x, Y, SRCINVERT );
	}
}

static void GdiEffect14( int w, int h, int i )
{
	static const WCHAR PAYLOAD_TEXT[ ] = L"EPINEPHRINE";

	const int   OBJECT_COUNT = 16;
	const float ROTATION_SPEED = 0.25f;
	const float SPIRAL_ANGLE_GAP = 0.45f;
	const int   DIST_FRAME_STEP = 19;
	const int   DIST_INDEX_STEP = 45;
	const int   MIN_ORBIT_DIST = 20;
	const int   TEXT_INTERVAL = 3;
	const int   TEXT_LENGTH = ( int )( ( sizeof( PAYLOAD_TEXT ) / sizeof( WCHAR ) ) - 1 );

	int   center_x = X + ( w / 2 );
	int   center_y = Y + ( h / 2 );
	int   half_w = w / 2;
	float frame_f = ( float )i;

	HICON err_icon = LoadIconW( NULL, IDI_ERROR );
	HICON warn_icon = LoadIconW( NULL, IDI_WARNING );
	int   iter;

	SetBkMode( hDeskDC, TRANSPARENT );
	SetTextColor( hDeskDC, ( i & 1 ) ? RGB( 255, 0, 128 ) : RGB( 0, 255, 255 ) );

	for( iter = 0; iter < OBJECT_COUNT; iter++ )
	{
		float angle = ( frame_f * ROTATION_SPEED ) + ( ( float )iter * SPIRAL_ANGLE_GAP );
		int   spread = ( ( i * DIST_FRAME_STEP ) + ( iter * DIST_INDEX_STEP ) ) % half_w;
		float dist = ( float )( spread + MIN_ORBIT_DIST );

		int pos_x = center_x + ( int )( FastCos( angle ) * dist );
		int pos_y = center_y + ( int )( FastSin( angle ) * dist );

		if( ( iter % TEXT_INTERVAL ) == 0 )
		{
			TextOutW( hDeskDC, pos_x, pos_y, PAYLOAD_TEXT, TEXT_LENGTH );
		}
		else
		{
			DrawIcon( hDeskDC, pos_x, pos_y, ( iter & 1 ) ? err_icon : warn_icon );
		}
	}
}

static void GdiEffect15( int w, int h, int i )
{
	const int BASE_INSET = 16;
	const int INSET_PHASE_STEP = 7;
	const int INSET_JITTER_MASK = 15;
	const int INVERT_INTERVAL = 3;

	int   inset_x = BASE_INSET + ( ( i * INSET_PHASE_STEP ) & INSET_JITTER_MASK );
	int   inset_y = ( inset_x * h ) / w;
	DWORD rop = ( ( i % INVERT_INTERVAL ) == 0 ) ? SRCINVERT : SRCCOPY;

	StretchBlt( hDeskDC, X + inset_x, Y + inset_y, w - ( inset_x * 2 ), h - ( inset_y * 2 ),
		hDeskDC, X, Y, w, h, rop );
}

static void GdiEffect16( int w, int h, int i )
{
	const int BLOCK_ITERATIONS = 18;
	const int MIN_BLOCK_SIZE = 32;
	const int MAX_SHAKE_OFFSET = 14;
	const int SHAKE_SPAN = ( MAX_SHAKE_OFFSET * 2 ) + 1;

	int iter;

	( void )i;

	for( iter = 0; iter < BLOCK_ITERATIONS; iter++ )
	{
		int block_w = ( Xorshift32( ) % ( w / 4 ) ) + MIN_BLOCK_SIZE;
		int block_h = ( Xorshift32( ) % ( h / 4 ) ) + MIN_BLOCK_SIZE;

		int src_x = Xorshift32( ) % ( w - block_w );
		int src_y = Xorshift32( ) % ( h - block_h );
		int dst_x = Xorshift32( ) % ( w - block_w );
		int dst_y = Xorshift32( ) % ( h - block_h );

		DWORD rop;
		switch( iter & 3 )
		{
			case 0:  rop = NOTSRCCOPY; break;
			case 1:  rop = SRCINVERT;  break;
			case 2:  rop = SRCPAINT;   break;
			default: rop = SRCAND;     break;
		}

		BitBlt( hDeskDC, X + dst_x, Y + dst_y, block_w, block_h,
			hDeskDC, X + src_x, Y + src_y, rop );
	}

	int shake_x = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE_OFFSET;
	int shake_y = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE_OFFSET;

	BitBlt( hDeskDC, X + shake_x, Y + shake_y, w, h, hDeskDC, X, Y, SRCCOPY );
}

static void GdiShader1( int w, int h, int i )
{
	const int BEAT_INTERVAL = 4;
	const int BEAT_ZOOM = 210;
	const int BASE_ZOOM = 245;
	const int ZOOM_SPEED = 7;
	const int ZOOM_MASK = 15;
	const int CHROMA_SPREAD = 14;

	const int MAX_SHAKE = 10;
	const int SHAKE_SPAN = ( MAX_SHAKE * 2 ) + 1;
	const int SPARK_PROB_MASK = 31;
	const int MAX_SPARK_SHIFT = 40;
	const int SPARK_SHIFT_SPAN = ( MAX_SPARK_SHIFT * 2 ) + 1;

	const int CONTRAST_MIDPOINT = 128;
	const int BEAT_RED_BOOST = 60;
	const int BEAT_BLUE_BOOST = 30;

	int center_x = w / 2;
	int center_y = h / 2;
	int is_beat = ( ( i % BEAT_INTERVAL ) == 0 );
	int pulse = is_beat ? BEAT_ZOOM : ( BASE_ZOOM - ( ( i * ZOOM_SPEED ) & ZOOM_MASK ) );

	int shake_x = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE;
	int shake_y = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE;

	int scale_r = pulse - CHROMA_SPREAD;
	int scale_g = pulse;
	int scale_b = pulse + CHROMA_SPREAD;

	int x;
	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		int      dy = ( y - center_y ) + shake_y;

		int ry = center_y + ( ( dy * scale_r ) >> 8 );
		int gy = center_y + ( ( dy * scale_g ) >> 8 );
		int by = center_y + ( ( dy * scale_b ) >> 8 );

		if( ry < 0 ) ry = -ry;
		if( ry >= h ) ry = ( ( h * 2 ) - 1 ) - ry;
		if( ry < 0 ) ry = 0;
		if( ry >= h ) ry = h - 1;

		if( gy < 0 ) gy = -gy;
		if( gy >= h ) gy = ( ( h * 2 ) - 1 ) - gy;
		if( gy < 0 ) gy = 0;
		if( gy >= h ) gy = h - 1;

		if( by < 0 ) by = -by;
		if( by >= h ) by = ( ( h * 2 ) - 1 ) - by;
		if( by < 0 ) by = 0;
		if( by >= h ) by = h - 1;

		PIXEL32 *row_r = &TmpBuf[ ry * w ];
		PIXEL32 *row_g = &TmpBuf[ gy * w ];
		PIXEL32 *row_b = &TmpBuf[ by * w ];
		PIXEL32 *orig_row = &TmpBuf[ y * w ];

		int spark_shift = 0;
		if( ( Xorshift32( ) & SPARK_PROB_MASK ) == 0 )
		{
			spark_shift = ( ( int )( Xorshift32( ) % SPARK_SHIFT_SPAN ) ) - MAX_SPARK_SHIFT;
		}

		for( x = 0; x < w; x++ )
		{
			int dx = ( x - center_x ) + shake_x + spark_shift;

			int rx = center_x + ( ( dx * scale_r ) >> 8 );
			int gx = center_x + ( ( dx * scale_g ) >> 8 );
			int bx = center_x + ( ( dx * scale_b ) >> 8 );

			if( rx < 0 ) rx = -rx;
			if( rx >= w ) rx = ( ( w * 2 ) - 1 ) - rx;
			if( rx < 0 ) rx = 0;
			if( rx >= w ) rx = w - 1;

			if( gx < 0 ) gx = -gx;
			if( gx >= w ) gx = ( ( w * 2 ) - 1 ) - gx;
			if( gx < 0 ) gx = 0;
			if( gx >= w ) gx = w - 1;

			if( bx < 0 ) bx = -bx;
			if( bx >= w ) bx = ( ( w * 2 ) - 1 ) - bx;
			if( bx < 0 ) bx = 0;
			if( bx >= w ) bx = w - 1;

			int r = row_r[ rx ].r;
			int g = row_g[ gx ].g;
			int b = row_b[ bx ].b;

			int edge = abs( r - orig_row[ x ].r )
				+ abs( g - orig_row[ x ].g )
				+ abs( b - orig_row[ x ].b );

			r = ( ( r - CONTRAST_MIDPOINT ) * 2 ) + CONTRAST_MIDPOINT + ( edge / 2 );
			g = ( ( g - CONTRAST_MIDPOINT ) * 2 ) + CONTRAST_MIDPOINT;
			b = ( ( b - CONTRAST_MIDPOINT ) * 2 ) + CONTRAST_MIDPOINT + ( edge / 2 );

			if( is_beat )
			{
				r += BEAT_RED_BOOST;
				b += BEAT_BLUE_BOOST;
			}

			dst_row[ x ].r = ClampByte( r );
			dst_row[ x ].g = ClampByte( g );
			dst_row[ x ].b = ClampByte( b );
		}
	}
}

static void GdiShader2( int w, int h, int i )
{
	const int MAX_CHROMA_OFFSET = 15;
	const int CHROMA_OFFSET_SPAN = ( MAX_CHROMA_OFFSET * 2 ) + 1;
	const int WAVE_MASK = 15;
	const int WAVE_CENTER = 7;
	const int BLEND_MIDPOINT = 128;
	const int GREEN_DIV_BIAS = 16;
	const int BLUE_DIFF_THRESH = 64;

	int offset_r = ( ( int )( Xorshift32( ) % CHROMA_OFFSET_SPAN ) ) - MAX_CHROMA_OFFSET;
	int offset_g = ( ( int )( Xorshift32( ) % CHROMA_OFFSET_SPAN ) ) - MAX_CHROMA_OFFSET;
	int offset_b = ( ( int )( Xorshift32( ) % CHROMA_OFFSET_SPAN ) ) - MAX_CHROMA_OFFSET;

	int x;
	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *base_row = &ScrBuf[ y * w ];
		int      src_y = y + ( ( ( y ^ i ) & WAVE_MASK ) - WAVE_CENTER );

		if( src_y < 0 )
		{
			src_y = 0;
		}
		else if( src_y >= h )
		{
			src_y = h - 1;
		}

		PIXEL32 *top_row = &TmpBuf[ src_y * w ];

		for( x = 0; x < w; x++ )
		{
			int rx = x + offset_r;
			int gx = x + offset_g;
			int bx = x + offset_b;

			if( rx < 0 ) rx = 0; else if( rx >= w ) rx = w - 1;
			if( gx < 0 ) gx = 0; else if( gx >= w ) gx = w - 1;
			if( bx < 0 ) bx = 0; else if( bx >= w ) bx = w - 1;

			int base_r = base_row[ x ].r;
			int base_g = base_row[ x ].g;
			int base_b = base_row[ x ].b;

			int top_r = top_row[ rx ].r;
			int top_g = top_row[ gx ].g;
			int top_b = top_row[ bx ].b;

			int out_r;
			if( top_r < BLEND_MIDPOINT )
			{
				out_r = ( top_r == 0 ) ? 0 : ( 255 - ( ( ( 255 - base_r ) << 8 ) / ( top_r * 2 ) ) );
			}
			else
			{
				int divisor = ( 255 - top_r ) * 2;
				out_r = ( divisor == 0 ) ? 255 : ( ( base_r << 8 ) / divisor );
			}

			int out_g = ( base_r << 7 ) / ( top_g + GREEN_DIV_BIAS );

			int diff_b = abs( base_b - top_b );
			int out_b = ( diff_b > BLUE_DIFF_THRESH ) ? ( diff_b * 2 ) : ( base_b ^ top_r );

			base_row[ x ].r = ClampByte( ( out_r + base_r ) / 2 );
			base_row[ x ].g = ClampByte( ( out_g + base_g ) / 2 );
			base_row[ x ].b = ClampByte( ( out_b + base_b ) / 2 );
		}
	}
}

static void GdiShader3( int w, int h, int i )
{
	const int  BEAT_INTERVAL = 4;
	const int  BEAT_ZOOM = 215;
	const int  BASE_ZOOM = 242;
	const int  CHROMA_Y_SPREAD = 10;
	const int  CHROMA_X_SPREAD = 12;

	const int  MAX_SHAKE = 8;
	const int  SHAKE_SPAN = ( MAX_SHAKE * 2 ) + 1;
	const int  GLITCH_PROB_MASK = 31;
	const int  MAX_GLITCH_SHIFT = 30;
	const int  GLITCH_SHIFT_SPAN = ( MAX_GLITCH_SHIFT * 2 ) + 1;

	const int  FLIP_PHASE_STEP = 37;
	const BYTE FLIP_HIGH_BITS = 0xC0;
	const BYTE BEAT_FLIP_BIT = 0x80;
	const int  EDGE_THRESHOLD = 50;

	int center_x = w / 2;
	int center_y = h / 2;
	int is_beat = ( ( i % BEAT_INTERVAL ) == 0 );
	int zoom = is_beat ? BEAT_ZOOM : BASE_ZOOM;
	int twist_dir = ( ( i / BEAT_INTERVAL ) & 1 ) ? 1 : -1;

	int shake_x = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE;
	int shake_y = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE;

	BYTE flip_mask = ( BYTE )( ( ( i * FLIP_PHASE_STEP ) & FLIP_HIGH_BITS ) | ( is_beat ? BEAT_FLIP_BIT : 0x00 ) );

	int x;
	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *orig_row = &TmpBuf[ y * w ];

		int dy = ( y - center_y ) + shake_y;
		int swirl_x = ( ( dy * twist_dir ) >> 4 ) * ( is_beat ? 3 : 1 );

		if( ( Xorshift32( ) & GLITCH_PROB_MASK ) == 0 )
		{
			swirl_x += ( ( int )( Xorshift32( ) % GLITCH_SHIFT_SPAN ) ) - MAX_GLITCH_SHIFT;
		}

		int ry = center_y + ( ( dy * ( zoom - CHROMA_Y_SPREAD ) ) >> 8 );
		int gy = center_y + ( ( dy * zoom ) >> 8 );
		int by = center_y + ( ( dy * ( zoom + CHROMA_Y_SPREAD ) ) >> 8 );

		if( ry < 0 ) ry = -ry;
		if( ry >= h ) ry = ( ( h * 2 ) - 1 ) - ry;
		if( ry < 0 ) ry = 0;
		if( ry >= h ) ry = h - 1;

		if( gy < 0 ) gy = -gy;
		if( gy >= h ) gy = ( ( h * 2 ) - 1 ) - gy;
		if( gy < 0 ) gy = 0;
		if( gy >= h ) gy = h - 1;

		if( by < 0 ) by = -by;
		if( by >= h ) by = ( ( h * 2 ) - 1 ) - by;
		if( by < 0 ) by = 0;
		if( by >= h ) by = h - 1;

		PIXEL32 *row_r = &TmpBuf[ ry * w ];
		PIXEL32 *row_g = &TmpBuf[ gy * w ];
		PIXEL32 *row_b = &TmpBuf[ by * w ];

		for( x = 0; x < w; x++ )
		{
			int dx = ( x - center_x ) + shake_x;
			int swirl_y_shift = ( dx * twist_dir ) >> 5;

			int rx = center_x + ( ( dx * ( zoom - CHROMA_X_SPREAD ) ) >> 8 ) + swirl_x + swirl_y_shift;
			int gx = center_x + ( ( dx * zoom ) >> 8 ) + swirl_x;
			int bx = center_x + ( ( dx * ( zoom + CHROMA_X_SPREAD ) ) >> 8 ) + swirl_x - swirl_y_shift;

			if( rx < 0 ) rx = -rx;
			if( rx >= w ) rx = ( ( w * 2 ) - 1 ) - rx;
			if( rx < 0 ) rx = 0;
			if( rx >= w ) rx = w - 1;

			if( gx < 0 ) gx = -gx;
			if( gx >= w ) gx = ( ( w * 2 ) - 1 ) - gx;
			if( gx < 0 ) gx = 0;
			if( gx >= w ) gx = w - 1;

			if( bx < 0 ) bx = -bx;
			if( bx >= w ) bx = ( ( w * 2 ) - 1 ) - bx;
			if( bx < 0 ) bx = 0;
			if( bx >= w ) bx = w - 1;

			int r = row_r[ rx ].r;
			int g = row_g[ gx ].g;
			int b = row_b[ bx ].b;

			int edge_r = abs( r - orig_row[ x ].r );
			int edge_g = abs( g - orig_row[ x ].g );
			int edge_b = abs( b - orig_row[ x ].b );

			if( ( edge_r + edge_g + edge_b ) > EDGE_THRESHOLD )
			{
				r = ( r ^ flip_mask ) + ( edge_r * 2 );
				g = ( g ^ ( flip_mask >> 1 ) ) + ( edge_g * 2 );
				b = ( b ^ ( BYTE )( ~flip_mask ) ) + ( edge_b * 2 );
			}
			else
			{
				r = ( ( r ^ flip_mask ) + orig_row[ x ].r ) / 2;
				g = ( ( g ^ ( flip_mask >> 1 ) ) + orig_row[ x ].g ) / 2;
				b = ( ( b ^ flip_mask ) + orig_row[ x ].b ) / 2;
			}

			dst_row[ x ].r = ClampByte( r );
			dst_row[ x ].g = ClampByte( g );
			dst_row[ x ].b = ClampByte( b );
		}
	}
}

static void GdiShader4( int w, int h, int i )
{
	const int ORB_COUNT = 6;
	const int BASE_RADIUS = 130;
	const int RADIUS_FRAME_STEP = 13;
	const int RADIUS_ORB_STEP = 47;
	const int RADIUS_MASK = 63;

	const int MAX_SHAKE = 6;
	const int SHAKE_SPAN = ( MAX_SHAKE * 2 ) + 1;
	const int NEON_FORCE_SCALE = 5;
	const int NEON_FRAME_SCALE = 29;

	int orb_x[ 6 ];
	int orb_y[ 6 ];
	int orb_rad_sq[ 6 ];

	int period_w = ( w > 1 ) ? ( w - 1 ) : 1;
	int period_h = ( h > 1 ) ? ( h - 1 ) : 1;
	int orb;
	int x;
	int y;

	for( orb = 0; orb < ORB_COUNT; orb++ )
	{
		int speed_x = ( orb + 3 ) * 19;
		int speed_y = ( orb + 2 ) * 23;

		int raw_x = ( ( i * speed_x ) + ( orb * 211 ) ) % ( period_w * 2 );
		int raw_y = ( ( i * speed_y ) + ( orb * 173 ) ) % ( period_h * 2 );

		orb_x[ orb ] = ( raw_x < period_w ) ? raw_x : ( ( period_w * 2 ) - raw_x );
		orb_y[ orb ] = ( raw_y < period_h ) ? raw_y : ( ( period_h * 2 ) - raw_y );

		int radius = BASE_RADIUS + ( ( ( i * RADIUS_FRAME_STEP ) + ( orb * RADIUS_ORB_STEP ) ) & RADIUS_MASK );
		orb_rad_sq[ orb ] = radius * radius;
	}

	int shake_x = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE;
	int shake_y = ( ( int )( Xorshift32( ) % SHAKE_SPAN ) ) - MAX_SHAKE;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *orig_row = &TmpBuf[ y * w ];

		for( x = 0; x < w; x++ )
		{
			int total_force = 0;
			int force_x = 0;
			int force_y = 0;

			for( orb = 0; orb < ORB_COUNT; orb++ )
			{
				int dx = x - orb_x[ orb ];
				int dy = y - orb_y[ orb ];
				int dist_sq = ( dx * dx ) + ( dy * dy ) + 1;

				if( dist_sq < orb_rad_sq[ orb ] )
				{
					int power = ( orb_rad_sq[ orb ] - dist_sq ) >> 8;
					total_force += power;
					force_x += ( dx * power ) >> 5;
					force_y += ( dy * power ) >> 5;
				}
			}

			if( total_force > 0 )
			{
				int rx = ( x - force_x - ( total_force >> 2 ) ) + shake_x;
				int ry = ( y - force_y ) + shake_y;

				int gx = ( x - ( force_x >> 1 ) ) + shake_x;
				int gy = ( y - ( force_y >> 1 ) ) + shake_y;

				int bx = ( x + force_x + ( total_force >> 2 ) ) + shake_x;
				int by = ( y + force_y ) + shake_y;

				if( rx < 0 ) rx = 0; else if( rx >= w ) rx = w - 1;
				if( ry < 0 ) ry = 0; else if( ry >= h ) ry = h - 1;

				if( gx < 0 ) gx = 0; else if( gx >= w ) gx = w - 1;
				if( gy < 0 ) gy = 0; else if( gy >= h ) gy = h - 1;

				if( bx < 0 ) bx = 0; else if( bx >= w ) bx = w - 1;
				if( by < 0 ) by = 0; else if( by >= h ) by = h - 1;

				int r = TmpBuf[ ( ry * w ) + rx ].r;
				int g = TmpBuf[ ( gy * w ) + gx ].g;
				int b = TmpBuf[ ( by * w ) + bx ].b;

				BYTE neon = ( BYTE )( ( ( total_force * NEON_FORCE_SCALE ) + ( i * NEON_FRAME_SCALE ) ) & 0xFF );

				dst_row[ x ].r = ClampByte( ( r ^ neon ) + ( total_force >> 1 ) );
				dst_row[ x ].g = ClampByte( ( g ^ ( neon >> 1 ) ) + ( total_force >> 1 ) );
				dst_row[ x ].b = ClampByte( ( b ^ ( BYTE )( ~neon ) ) + ( total_force >> 1 ) );
			}
			else
			{
				int src_x = x + shake_x;
				if( src_x < 0 ) src_x = 0; else if( src_x >= w ) src_x = w - 1;
				dst_row[ x ] = orig_row[ src_x ];
			}
		}
	}
}

static void GdiShader5( int w, int h, int i )
{
	static QT_NODE leaves[ QT_MAX_NODES ];

	const int   MIN_LEAF_SIZE = 4;
	const int   MAX_TREE_DEPTH = 7;
	const int   BASE_THRESHOLD = 20;
	const int   THRESH_FRAME_STEP = 29;
	const int   THRESH_MASK = 31;

	const int   MAX_GLOBAL_SHAKE = 12;
	const int   GLOBAL_SHAKE_SPAN = ( MAX_GLOBAL_SHAKE * 2 ) + 1;
	const int   MAX_LEAF_SCATTER = 20;
	const int   LEAF_SCATTER_SPAN = ( MAX_LEAF_SCATTER * 2 ) + 1;

	const int   BEAT_INTERVAL = 4;
	const DWORD BEAT_BORDER_COLOR = 0x0000FFFF;
	const DWORD NORM_BORDER_COLOR = 0x00FF00FF;

	int threshold = BASE_THRESHOLD + ( ( i * THRESH_FRAME_STEP ) & THRESH_MASK );
	int count = BuildQuadtree( TmpBuf, w, h, MIN_LEAF_SIZE, MAX_TREE_DEPTH, threshold, leaves, QT_MAX_NODES );

	int global_shake_x = ( ( int )( Xorshift32( ) % GLOBAL_SHAKE_SPAN ) ) - MAX_GLOBAL_SHAKE;
	int global_shake_y = ( ( int )( Xorshift32( ) % GLOBAL_SHAKE_SPAN ) ) - MAX_GLOBAL_SHAKE;
	int is_beat = ( ( i % BEAT_INTERVAL ) == 0 );

	int leaf_idx;
	int x;
	int y;

	for( leaf_idx = 0; leaf_idx < count; leaf_idx++ )
	{
		int leaf_x = leaves[ leaf_idx ].x;
		int leaf_y = leaves[ leaf_idx ].y;
		int leaf_w = leaves[ leaf_idx ].w;
		int leaf_h = leaves[ leaf_idx ].h;
		int depth = leaves[ leaf_idx ].depth;

		int     mid_x = leaf_x + ( leaf_w / 2 );
		int     mid_y = leaf_y + ( leaf_h / 2 );
		PIXEL32 center_px = TmpBuf[ ( mid_y * w ) + mid_x ];

		BYTE pulse = ( BYTE )( ( ( depth * 53 ) + ( i * 47 ) ) & 0xFF );
		int  scatter_x = global_shake_x + ( ( ( int )( Xorshift32( ) % LEAF_SCATTER_SPAN ) ) - MAX_LEAF_SCATTER );
		int  scatter_y = global_shake_y + ( ( ( int )( Xorshift32( ) % LEAF_SCATTER_SPAN ) ) - MAX_LEAF_SCATTER );
		int  mode = ( depth + i + ( leaf_x >> 4 ) ) & 3;

		for( y = leaf_y; ( y < ( leaf_y + leaf_h ) ) && ( y < h ); y++ )
		{
			PIXEL32 *dst_row = &ScrBuf[ y * w ];
			int      src_y = y + scatter_y;

			if( src_y < 0 ) src_y = 0; else if( src_y >= h ) src_y = h - 1;

			PIXEL32 *src_row = &TmpBuf[ src_y * w ];
			int      is_top_edge = ( y == leaf_y );

			for( x = leaf_x; ( x < ( leaf_x + leaf_w ) ) && ( x < w ); x++ )
			{
				if( is_top_edge || ( x == leaf_x ) )
				{
					dst_row[ x ].color = is_beat ? BEAT_BORDER_COLOR : NORM_BORDER_COLOR;
				}
				else
				{
					int src_x = x + scatter_x;
					if( src_x < 0 ) src_x = 0; else if( src_x >= w ) src_x = w - 1;

					PIXEL32 px = src_row[ src_x ];

					switch( mode )
					{
						case 0:
							dst_row[ x ].r = ( BYTE )( ~px.b ^ pulse );
							dst_row[ x ].g = ( BYTE )( px.r ^ 0xFF );
							dst_row[ x ].b = ( BYTE )( ~px.g );
							break;
						case 1:
							dst_row[ x ].r = ( BYTE )( px.g ^ 0xFF );
							dst_row[ x ].g = ( BYTE )( ~px.b );
							dst_row[ x ].b = ( BYTE )( px.r ^ pulse );
							break;
						case 2:
							dst_row[ x ].r = ( BYTE )( px.r ^ center_px.b ^ 0xFF );
							dst_row[ x ].g = ( BYTE )( px.g ^ center_px.r );
							dst_row[ x ].b = ( BYTE )( px.b ^ center_px.g ^ 0xFF );
							break;
						default:
							dst_row[ x ] = px;
							break;
					}
				}
			}
		}
	}
}

static void GdiShader6( int w, int h, int i )
{
	const float WAVE_FREQ = 0.042f;
	const float WAVE_SPEED = 0.14f;
	const float WAVE_AMPLITUDE = 5.0f;
	const int   LUMA_THRESHOLD = 110;
	const BYTE  TRAIL_RED_STEP = 1;
	const BYTE  TRAIL_GREEN_STEP = 4;
	const BYTE  TRAIL_BLUE_STEP = 7;

	float frame_f = ( float )i;
	int   x;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *src_row = &TmpBuf[ y * w ];

		int shift_x = ( int )( FastSin( ( ( float )y * WAVE_FREQ ) + ( frame_f * WAVE_SPEED ) ) * WAVE_AMPLITUDE );
		if( shift_x < 0 )
		{
			shift_x += w;
		}
		else if( shift_x >= w )
		{
			shift_x -= w;
		}

		if( ( shift_x > 0 ) && ( shift_x < w ) )
		{
			size_t left_bytes = ( size_t )( w - shift_x ) * sizeof( PIXEL32 );
			size_t right_bytes = ( size_t )shift_x * sizeof( PIXEL32 );

			memcpy( dst_row, src_row + shift_x, left_bytes );
			memcpy( dst_row + ( w - shift_x ), src_row, right_bytes );
		}
		else
		{
			memcpy( dst_row, src_row, ( size_t )w * sizeof( PIXEL32 ) );
		}

		for( x = 0; x < w; x++ )
		{
			int r = dst_row[ x ].r;
			int g = dst_row[ x ].g;
			int b = dst_row[ x ].b;

			if( ( ( r + g + b ) > LUMA_THRESHOLD ) && ( dst_row[ x ].color != src_row[ x ].color ) )
			{
				dst_row[ x ].r = ( BYTE )( r + TRAIL_RED_STEP );
				dst_row[ x ].g = ( BYTE )( g + TRAIL_GREEN_STEP );
				dst_row[ x ].b = ( BYTE )( b + TRAIL_BLUE_STEP );
			}
		}
	}
}

static void GdiShader7( int w, int h, int i )
{
	const float WAVE_FREQ = 0.04f;
	const float WAVE_SPEED = 0.35f;
	const float WAVE_AMPLITUDE = 18.0f;
	const float VERT_WAVE_RATIO = 0.5f;
	const int   CHROMA_X_SPREAD = 4;

	int   center_x = w / 2;
	int   center_y = h / 2;
	float frame_f = ( float )i;
	int   x;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		int      dy = y - center_y;

		for( x = 0; x < w; x++ )
		{
			int   dx = x - center_x;
			int   dist = abs( dx ) + abs( dy ) + ( ( ( dx * dx ) + ( dy * dy ) ) >> 9 );
			float wave = FastSin( ( ( float )dist * WAVE_FREQ ) - ( frame_f * WAVE_SPEED ) ) * WAVE_AMPLITUDE;
			int   shift_x = ( int )wave;

			int rx = ( x + shift_x ) - CHROMA_X_SPREAD;
			int gx = x + shift_x;
			int bx = ( x + shift_x ) + CHROMA_X_SPREAD;
			int sy = y + ( int )( wave * VERT_WAVE_RATIO );

			if( rx < 0 ) rx = 0; else if( rx >= w ) rx = w - 1;
			if( gx < 0 ) gx = 0; else if( gx >= w ) gx = w - 1;
			if( bx < 0 ) bx = 0; else if( bx >= w ) bx = w - 1;
			if( sy < 0 ) sy = 0; else if( sy >= h ) sy = h - 1;

			PIXEL32 *src_row = &TmpBuf[ sy * w ];
			dst_row[ x ].r = src_row[ rx ].r;
			dst_row[ x ].g = src_row[ gx ].g;
			dst_row[ x ].b = src_row[ bx ].b;
		}
	}
}

static void GdiShader8( int w, int h, int i )
{
	const int BEAT_INTERVAL = 4;
	const int BEAT_ZOOM = 200;
	const int BASE_ZOOM = 235;
	const int MAX_SHIFT_X = 16;
	const int SHIFT_X_SPAN = ( MAX_SHIFT_X * 2 ) + 1;
	const int OVERLAY_MIDPOINT = 128;

	int center_x = w / 2;
	int center_y = h / 2;
	int is_beat = ( ( i % BEAT_INTERVAL ) == 0 );
	int zoom = is_beat ? BEAT_ZOOM : BASE_ZOOM;
	int shift_x = ( ( int )( Xorshift32( ) % SHIFT_X_SPAN ) ) - MAX_SHIFT_X;

	int x;
	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *base_row = &TmpBuf[ y * w ];
		int      src_y = center_y + ( ( ( y - center_y ) * zoom ) >> 8 );

		if( src_y < 0 ) src_y = 0; else if( src_y >= h ) src_y = h - 1;

		PIXEL32 *top_row = &TmpBuf[ src_y * w ];

		for( x = 0; x < w; x++ )
		{
			int src_x = center_x + ( ( ( x - center_x ) * zoom ) >> 8 ) + shift_x;
			if( src_x < 0 ) src_x = 0; else if( src_x >= w ) src_x = w - 1;

			int base_r = base_row[ x ].r;
			int base_g = base_row[ x ].g;
			int base_b = base_row[ x ].b;

			int top_r = top_row[ src_x ].r;
			int top_g = top_row[ src_x ].g;
			int top_b = top_row[ src_x ].b;

			int r = ( base_r < OVERLAY_MIDPOINT )
				? ( ( 2 * base_r * top_r ) >> 8 )
				: ( 255 - ( ( 2 * ( 255 - base_r ) * ( 255 - top_r ) ) >> 8 ) );

			int g = ( base_g < OVERLAY_MIDPOINT )
				? ( ( 2 * base_g * top_g ) >> 8 )
				: ( 255 - ( ( 2 * ( 255 - base_g ) * ( 255 - top_g ) ) >> 8 ) );

			int b = ( base_b < OVERLAY_MIDPOINT )
				? ( ( 2 * base_b * top_b ) >> 8 )
				: ( 255 - ( ( 2 * ( 255 - base_b ) * ( 255 - top_b ) ) >> 8 ) );

			dst_row[ x ].r = ClampByte( r );
			dst_row[ x ].g = ClampByte( g );
			dst_row[ x ].b = ClampByte( b );
		}
	}
}

static void GdiShader9( int w, int h, int i )
{
	const int MAX_SHIFT_X = 20;
	const int SHIFT_X_SPAN = ( MAX_SHIFT_X * 2 ) + 1;
	const int ROLL_SPEED = 7;
	const int ROLL_MASK = 31;
	const int DODGE_CLAMP_MAX = 250;
	const int LIGHT_MIDPOINT = 128;

	int shift_x = ( ( int )( Xorshift32( ) % SHIFT_X_SPAN ) ) - MAX_SHIFT_X;
	int x;
	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *base_row = &TmpBuf[ y * w ];
		int      src_y = ( y + ( ( i * ROLL_SPEED ) & ROLL_MASK ) ) % h;
		PIXEL32 *top_row = &TmpBuf[ src_y * w ];

		for( x = 0; x < w; x++ )
		{
			int src_x = x + shift_x;
			if( src_x < 0 ) src_x = 0; else if( src_x >= w ) src_x = w - 1;

			int base_r = base_row[ x ].r;
			int base_g = base_row[ x ].g;
			//int base_b = base_row[ x ].b;

			int top_r = top_row[ src_x ].r;
			int top_g = top_row[ src_x ].g;
			int top_b = top_row[ src_x ].b;

			int r = ( top_r >= DODGE_CLAMP_MAX ) ? 255 : ( ( base_r << 8 ) / ( 256 - top_r ) );
			int g = ( top_g < LIGHT_MIDPOINT ) ? min( base_g, 2 * top_g ) : max( base_g, 2 * ( top_g - LIGHT_MIDPOINT ) );
			int b = abs( ( base_r + top_b ) - 255 );

			dst_row[ x ].r = ClampByte( r );
			dst_row[ x ].g = ClampByte( g );
			dst_row[ x ].b = ClampByte( b );
		}
	}
}

static void GdiShader10( int w, int h, int i )
{
	const float WAVE_FREQ = 0.02f;
	const float WAVE_SPEED = 0.3f;
	const float WAVE_AMPLITUDE = 30.0f;

	float frame_f = ( float )i;
	int   x;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *base_row = &TmpBuf[ y * w ];
		int      shift_x = ( int )( FastSin( ( ( float )y * WAVE_FREQ ) + ( frame_f * WAVE_SPEED ) ) * WAVE_AMPLITUDE );

		for( x = 0; x < w; x++ )
		{
			int src_x = x + shift_x;
			if( src_x < 0 ) src_x = 0; else if( src_x >= w ) src_x = w - 1;

			int base_r = base_row[ x ].r;
			int base_g = base_row[ x ].g;
			int base_b = base_row[ x ].b;

			int top_r = base_row[ src_x ].r;
			int top_g = base_row[ src_x ].g;
			int top_b = base_row[ src_x ].b;

			int r = ( base_r + top_r ) - ( ( base_r * top_r ) >> 7 );
			int g = ( base_g + top_g ) - ( ( base_g * top_g ) >> 7 );
			int b = abs( base_b - top_b ) * 2;

			dst_row[ x ].r = ClampByte( r );
			dst_row[ x ].g = ClampByte( g );
			dst_row[ x ].b = ClampByte( b );
		}
	}
}

static void GdiShader11( int w, int h, int i )
{
	const int SAMPLE_OFFSET = 2;
	const int PULSE_SHARPEN_HIGH = 4;
	const int PULSE_SHARPEN_LOW = 2;
	const int CONTRAST_MIDPOINT = 128;
	const int CONTRAST_NUM = 3;
	const int CONTRAST_DEN = 2;

	int sharpen = ( i & 1 ) ? PULSE_SHARPEN_HIGH : PULSE_SHARPEN_LOW;
	int x;
	int y;

	for( y = SAMPLE_OFFSET; y < ( h - SAMPLE_OFFSET ); y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *cur_row = &TmpBuf[ y * w ];
		PIXEL32 *ref_row = &TmpBuf[ ( y - SAMPLE_OFFSET ) * w ];

		for( x = SAMPLE_OFFSET; x < ( w - SAMPLE_OFFSET ); x++ )
		{
			PIXEL32 cur_px = cur_row[ x ];
			PIXEL32 ref_px = ref_row[ x - SAMPLE_OFFSET ];

			int r = cur_px.r + ( ( cur_px.r - ref_px.r ) * sharpen );
			int g = cur_px.g + ( ( cur_px.g - ref_px.g ) * sharpen );
			int b = cur_px.b + ( ( cur_px.b - ref_px.b ) * sharpen );

			r = ( ( ( r - CONTRAST_MIDPOINT ) * CONTRAST_NUM ) / CONTRAST_DEN ) + CONTRAST_MIDPOINT;
			g = ( ( ( g - CONTRAST_MIDPOINT ) * CONTRAST_NUM ) / CONTRAST_DEN ) + CONTRAST_MIDPOINT;
			b = ( ( ( b - CONTRAST_MIDPOINT ) * CONTRAST_NUM ) / CONTRAST_DEN ) + CONTRAST_MIDPOINT;

			dst_row[ x ].r = ClampByte( r );
			dst_row[ x ].g = ClampByte( g );
			dst_row[ x ].b = ClampByte( b );
		}
	}
}

static void GdiShader12( int w, int h, int i )
{
	const int   HUE_TIME_STEP = 13;
	const int   HUE_MASK = 255;
	const float WAVE_FREQ = 0.015f;
	const float WAVE_SPEED = 0.25f;
	const float WAVE_AMPLITUDE = 0.35f;
	const float HORIZ_HUE_SPAN = 0.5f;
	const float MIN_LIGHTNESS = 0.15f;
	const float MAX_LIGHTNESS = 0.85f;
	const float LIGHTNESS_BOOST = 1.2f;

	float frame_f = ( float )i;
	float time_hue = ( float )( ( i * HUE_TIME_STEP ) & HUE_MASK ) / 255.0f;
	int   x;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *src_row = &TmpBuf[ y * w ];
		float    wave_hue = FastSin( ( ( float )y * WAVE_FREQ ) + ( frame_f * WAVE_SPEED ) ) * WAVE_AMPLITUDE;

		for( x = 0; x < w; x++ )
		{
			HSLCOLOR hsl = RGBToHSL( src_row[ x ] );
			float    grad_hue = ( ( float )x / ( float )w ) * HORIZ_HUE_SPAN;

			hsl.h += time_hue + wave_hue + grad_hue;
			while( hsl.h >= 1.0f ) hsl.h -= 1.0f;
			while( hsl.h < 0.0f )  hsl.h += 1.0f;

			hsl.s = 1.0f;
			hsl.l = ( hsl.l < MIN_LIGHTNESS ) ? MIN_LIGHTNESS : min( MAX_LIGHTNESS, hsl.l * LIGHTNESS_BOOST );

			dst_row[ x ] = HSLToRGB( hsl );
		}
	}
}

static void GdiShader13( int w, int h, int i )
{
	const float COMPLEMENT_HUE_SHIFT = 0.5f;
	const float SATURATION_BOOST = 0.5f;

	int   is_invert_beat = ( i & 1 );
	float hue_shift = is_invert_beat ? COMPLEMENT_HUE_SHIFT : 0.0f;
	int   pixel_count = w * h;
	int   idx;

	for( idx = 0; idx < pixel_count; idx++ )
	{
		HSLCOLOR hsl = RGBToHSL( TmpBuf[ idx ] );

		hsl.h += hue_shift;
		if( hsl.h >= 1.0f )
		{
			hsl.h -= 1.0f;
		}

		if( is_invert_beat )
		{
			hsl.l = 1.0f - hsl.l;
		}
		hsl.s = min( 1.0f, hsl.s + SATURATION_BOOST );

		ScrBuf[ idx ] = HSLToRGB( hsl );
	}
}

static void GdiShader14( int w, int h, int i )
{
	const int   HUE_SHIFT_STEP = 9;
	const int   HUE_MASK = 255;
	const float MAX_RGB_SUM = 765.0f;
	const float THERMO_HUE_RANGE = 0.75f;
	const float BASE_LIGHTNESS = 0.25f;
	const float LIGHTNESS_SPAN = 0.55f;

	float hue_shift = ( float )( ( i * HUE_SHIFT_STEP ) & HUE_MASK ) / 255.0f;
	int   pixel_count = w * h;
	int   idx;

	for( idx = 0; idx < pixel_count; idx++ )
	{
		PIXEL32 px = TmpBuf[ idx ];
		float   luma = ( float )( px.r + px.g + px.b ) / MAX_RGB_SUM;

		HSLCOLOR hsl;
		hsl.h = ( ( 1.0f - luma ) * THERMO_HUE_RANGE ) + hue_shift;
		while( hsl.h >= 1.0f )
		{
			hsl.h -= 1.0f;
		}

		hsl.s = 1.0f;
		hsl.l = BASE_LIGHTNESS + ( luma * LIGHTNESS_SPAN );

		ScrBuf[ idx ] = HSLToRGB( hsl );
	}
}

static void GdiShader15( int w, int h, int i )
{
	const int   MAX_CHANNEL_SHIFT = 20;
	const int   CHANNEL_SHIFT_SPAN = ( MAX_CHANNEL_SHIFT * 2 ) + 1;
	const float SATURATION_BOOST = 0.4f;

	int shift_h = ( ( int )( Xorshift32( ) % CHANNEL_SHIFT_SPAN ) ) - MAX_CHANNEL_SHIFT;
	int shift_s = ( ( int )( Xorshift32( ) % CHANNEL_SHIFT_SPAN ) ) - MAX_CHANNEL_SHIFT;
	int x;
	int y;

	( void )i;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *src_row = &TmpBuf[ y * w ];

		for( x = 0; x < w; x++ )
		{
			int hx = x + shift_h;
			int sx = x + shift_s;

			if( hx < 0 ) hx = 0; else if( hx >= w ) hx = w - 1;
			if( sx < 0 ) sx = 0; else if( sx >= w ) sx = w - 1;

			HSLCOLOR h_col = RGBToHSL( src_row[ hx ] );
			HSLCOLOR s_col = RGBToHSL( src_row[ sx ] );
			HSLCOLOR l_col = RGBToHSL( src_row[ x ] );

			HSLCOLOR out;
			out.h = h_col.h;
			out.s = min( 1.0f, s_col.s + SATURATION_BOOST );
			out.l = l_col.l;

			dst_row[ x ] = HSLToRGB( out );
		}
	}
}

static void GdiShader16( int w, int h, int i )
{
	const int DCT_SIZE = 8;
	const int BLOCK_PIXELS = 64;
	const int COLOR_CHANNELS = 3;
	const int LEVEL_SHIFT = 128;
	const int FIRST_HIGH_FREQ = 9;

	int block[ 64 ];
	int col[ 8 ];
	int pulse = ( i & 3 ) + 1;

	int blk_x;
	int blk_y;
	int chan;
	int x;
	int y;
	int idx;

	for( blk_y = 0; blk_y <= ( h - DCT_SIZE ); blk_y += DCT_SIZE )
	{
		for( blk_x = 0; blk_x <= ( w - DCT_SIZE ); blk_x += DCT_SIZE )
		{
			for( chan = 0; chan < COLOR_CHANNELS; chan++ )
			{
				for( y = 0; y < DCT_SIZE; y++ )
				{
					PIXEL32 *row = &TmpBuf[ ( ( blk_y + y ) * w ) + blk_x ];
					for( x = 0; x < DCT_SIZE; x++ )
					{
						block[ ( y * DCT_SIZE ) + x ] = ( int )row[ x ].channels[ chan ] - LEVEL_SHIFT;
					}
				}

				for( y = 0; y < DCT_SIZE; y++ )
				{
					FastDCT1D( &block[ y * DCT_SIZE ] );
				}
				for( x = 0; x < DCT_SIZE; x++ )
				{
					for( y = 0; y < DCT_SIZE; y++ )
					{
						col[ y ] = block[ ( y * DCT_SIZE ) + x ];
					}
					FastDCT1D( col );
					for( y = 0; y < DCT_SIZE; y++ )
					{
						block[ ( y * DCT_SIZE ) + x ] = col[ y ];
					}
				}

				block[ 1 ] *= pulse;
				block[ DCT_SIZE ] *= pulse;
				for( idx = FIRST_HIGH_FREQ; idx < BLOCK_PIXELS; idx++ )
				{
					block[ idx ] = 0;
				}

				for( x = 0; x < DCT_SIZE; x++ )
				{
					for( y = 0; y < DCT_SIZE; y++ )
					{
						col[ y ] = block[ ( y * DCT_SIZE ) + x ];
					}
					FastIDCT1D( col );
					for( y = 0; y < DCT_SIZE; y++ )
					{
						block[ ( y * DCT_SIZE ) + x ] = col[ y ];
					}
				}
				for( y = 0; y < DCT_SIZE; y++ )
				{
					FastIDCT1D( &block[ y * DCT_SIZE ] );
				}

				for( y = 0; y < DCT_SIZE; y++ )
				{
					PIXEL32 *row = &ScrBuf[ ( ( blk_y + y ) * w ) + blk_x ];
					for( x = 0; x < DCT_SIZE; x++ )
					{
						row[ x ].channels[ chan ] = ClampByte( block[ ( y * DCT_SIZE ) + x ] + LEVEL_SHIFT );
					}
				}
			}
		}
	}
}

static void GdiShader17( int w, int h, int i )
{
	const int DCT_SIZE = 8;
	const int BLOCK_PIXELS = 64;
	const int COLOR_CHANNELS = 3;
	const int LEVEL_SHIFT = 128;
	const int DC_OVERRIDE = -512;
	const int AC_GAIN = 3;

	int block[ 64 ];
	int col[ 8 ];
	int chan_shift = i % COLOR_CHANNELS;

	int blk_x;
	int blk_y;
	int chan;
	int x;
	int y;
	int idx;

	for( blk_y = 0; blk_y <= ( h - DCT_SIZE ); blk_y += DCT_SIZE )
	{
		for( blk_x = 0; blk_x <= ( w - DCT_SIZE ); blk_x += DCT_SIZE )
		{
			for( chan = 0; chan < COLOR_CHANNELS; chan++ )
			{
				for( y = 0; y < DCT_SIZE; y++ )
				{
					PIXEL32 *row = &TmpBuf[ ( ( blk_y + y ) * w ) + blk_x ];
					for( x = 0; x < DCT_SIZE; x++ )
					{
						block[ ( y * DCT_SIZE ) + x ] = ( int )row[ x ].channels[ chan ] - LEVEL_SHIFT;
					}
				}

				for( y = 0; y < DCT_SIZE; y++ )
				{
					FastDCT1D( &block[ y * DCT_SIZE ] );
				}
				for( x = 0; x < DCT_SIZE; x++ )
				{
					for( y = 0; y < DCT_SIZE; y++ )
					{
						col[ y ] = block[ ( y * DCT_SIZE ) + x ];
					}
					FastDCT1D( col );
					for( y = 0; y < DCT_SIZE; y++ )
					{
						block[ ( y * DCT_SIZE ) + x ] = col[ y ];
					}
				}

				block[ 0 ] = DC_OVERRIDE;
				for( idx = 1; idx < BLOCK_PIXELS; idx++ )
				{
					block[ idx ] *= AC_GAIN;
				}

				for( x = 0; x < DCT_SIZE; x++ )
				{
					for( y = 0; y < DCT_SIZE; y++ )
					{
						col[ y ] = block[ ( y * DCT_SIZE ) + x ];
					}
					FastIDCT1D( col );
					for( y = 0; y < DCT_SIZE; y++ )
					{
						block[ ( y * DCT_SIZE ) + x ] = col[ y ];
					}
				}
				for( y = 0; y < DCT_SIZE; y++ )
				{
					FastIDCT1D( &block[ y * DCT_SIZE ] );
				}

				int dst_chan = ( chan + chan_shift ) % COLOR_CHANNELS;
				for( y = 0; y < DCT_SIZE; y++ )
				{
					PIXEL32 *row = &ScrBuf[ ( ( blk_y + y ) * w ) + blk_x ];
					for( x = 0; x < DCT_SIZE; x++ )
					{
						row[ x ].channels[ dst_chan ] = ClampByte( block[ ( y * DCT_SIZE ) + x ] + LEVEL_SHIFT );
					}
				}
			}
		}
	}
}

static void GdiShader18( int w, int h, int i )
{
	const int DCT_SIZE = 8;
	const int GLITCH_PROB_MASK = 3;
	const int MAX_DC_GLITCH = 400;
	const int DC_GLITCH_SPAN = ( MAX_DC_GLITCH * 2 ) + 1;
	const int AC_LOW_BAND_COUNT = 15;
	const int AC_BIT_FLIP_MASK = 0x1FF;

	int luma_plane[ 64 ];
	int block_cb[ 64 ];
	int block_cr[ 64 ];
	int col_cb[ 8 ];
	int col_cr[ 8 ];

	int blk_x;
	int blk_y;
	int x;
	int y;

	( void )i;

	for( blk_y = 0; blk_y <= ( h - DCT_SIZE ); blk_y += DCT_SIZE )
	{
		for( blk_x = 0; blk_x <= ( w - DCT_SIZE ); blk_x += DCT_SIZE )
		{
			for( y = 0; y < DCT_SIZE; y++ )
			{
				PIXEL32 *row = &TmpBuf[ ( ( blk_y + y ) * w ) + blk_x ];
				for( x = 0; x < DCT_SIZE; x++ )
				{
					int r = row[ x ].r;
					int g = row[ x ].g;
					int b = row[ x ].b;
					int pos = ( y * DCT_SIZE ) + x;

					luma_plane[ pos ] = ( ( 77 * r ) + ( 150 * g ) + ( 29 * b ) ) >> 8;
					block_cb[ pos ] = ( ( -43 * r ) - ( 85 * g ) + ( 128 * b ) ) >> 8;
					block_cr[ pos ] = ( ( 128 * r ) - ( 107 * g ) - ( 21 * b ) ) >> 8;
				}
			}

			for( y = 0; y < DCT_SIZE; y++ )
			{
				FastDCT1D( &block_cb[ y * DCT_SIZE ] );
				FastDCT1D( &block_cr[ y * DCT_SIZE ] );
			}
			for( x = 0; x < DCT_SIZE; x++ )
			{
				for( y = 0; y < DCT_SIZE; y++ )
				{
					int pos = ( y * DCT_SIZE ) + x;
					col_cb[ y ] = block_cb[ pos ];
					col_cr[ y ] = block_cr[ pos ];
				}
				FastDCT1D( col_cb );
				FastDCT1D( col_cr );
				for( y = 0; y < DCT_SIZE; y++ )
				{
					int pos = ( y * DCT_SIZE ) + x;
					block_cb[ pos ] = col_cb[ y ];
					block_cr[ pos ] = col_cr[ y ];
				}
			}

			if( ( Xorshift32( ) & GLITCH_PROB_MASK ) == 0 )
			{
				int ac_idx_cb = ( ( int )( Xorshift32( ) % AC_LOW_BAND_COUNT ) ) + 1;
				int ac_idx_cr = ( ( int )( Xorshift32( ) % AC_LOW_BAND_COUNT ) ) + 1;

				block_cb[ 0 ] += ( ( int )( Xorshift32( ) % DC_GLITCH_SPAN ) ) - MAX_DC_GLITCH;
				block_cr[ 0 ] += ( ( int )( Xorshift32( ) % DC_GLITCH_SPAN ) ) - MAX_DC_GLITCH;
				block_cb[ ac_idx_cb ] ^= AC_BIT_FLIP_MASK;
				block_cr[ ac_idx_cr ] ^= AC_BIT_FLIP_MASK;
			}

			for( x = 0; x < DCT_SIZE; x++ )
			{
				for( y = 0; y < DCT_SIZE; y++ )
				{
					int pos = ( y * DCT_SIZE ) + x;
					col_cb[ y ] = block_cb[ pos ];
					col_cr[ y ] = block_cr[ pos ];
				}
				FastIDCT1D( col_cb );
				FastIDCT1D( col_cr );
				for( y = 0; y < DCT_SIZE; y++ )
				{
					int pos = ( y * DCT_SIZE ) + x;
					block_cb[ pos ] = col_cb[ y ];
					block_cr[ pos ] = col_cr[ y ];
				}
			}
			for( y = 0; y < DCT_SIZE; y++ )
			{
				FastIDCT1D( &block_cb[ y * DCT_SIZE ] );
				FastIDCT1D( &block_cr[ y * DCT_SIZE ] );
			}

			for( y = 0; y < DCT_SIZE; y++ )
			{
				PIXEL32 *row = &ScrBuf[ ( ( blk_y + y ) * w ) + blk_x ];
				for( x = 0; x < DCT_SIZE; x++ )
				{
					int pos = ( y * DCT_SIZE ) + x;
					int yv = luma_plane[ pos ];
					int cb = block_cb[ pos ];
					int cr = block_cr[ pos ];

					row[ x ].r = ClampByte( yv + ( ( 359 * cr ) >> 8 ) );
					row[ x ].g = ClampByte( yv - ( ( ( 88 * cb ) + ( 183 * cr ) ) >> 8 ) );
					row[ x ].b = ClampByte( yv + ( ( 454 * cb ) >> 8 ) );
				}
			}
		}
	}
}

static void GdiShader19( int w, int h, int i )
{
	static QT_NODE leaves[ QT_MAX_NODES ];

	const int   MIN_LEAF_SIZE = 8;
	const int   MAX_TREE_DEPTH = 6;
	const int   SPLIT_THRESHOLD = 30;
	const int   HUE_TIME_STEP = 19;
	const int   HUE_MASK = 255;
	const float DEPTH_HUE_STEP = 0.12f;
	const DWORD LEAF_BORDER_COLOR = 0x00FFFFFF;

	int   count = BuildQuadtree( TmpBuf, w, h, MIN_LEAF_SIZE, MAX_TREE_DEPTH, SPLIT_THRESHOLD, leaves, QT_MAX_NODES );
	float time_hue = ( float )( ( i * HUE_TIME_STEP ) & HUE_MASK ) / 255.0f;

	int leaf_idx;
	int x;
	int y;

	for( leaf_idx = 0; leaf_idx < count; leaf_idx++ )
	{
		int leaf_x = leaves[ leaf_idx ].x;
		int leaf_y = leaves[ leaf_idx ].y;
		int leaf_w = leaves[ leaf_idx ].w;
		int leaf_h = leaves[ leaf_idx ].h;

		int mid_x = leaf_x + ( leaf_w / 2 );
		int mid_y = leaf_y + ( leaf_h / 2 );

		HSLCOLOR block_hsl = RGBToHSL( TmpBuf[ ( mid_y * w ) + mid_x ] );
		block_hsl.h += time_hue + ( ( float )leaves[ leaf_idx ].depth * DEPTH_HUE_STEP );
		while( block_hsl.h >= 1.0f )
		{
			block_hsl.h -= 1.0f;
		}
		block_hsl.s = 1.0f;

		for( y = leaf_y; ( y < ( leaf_y + leaf_h ) ) && ( y < h ); y++ )
		{
			PIXEL32 *dst_row = &ScrBuf[ y * w ];
			int      src_y = mid_y + ( ( y - mid_y ) >> 1 );
			PIXEL32 *src_row = &TmpBuf[ src_y * w ];
			int      is_top_edge = ( y == leaf_y );

			for( x = leaf_x; ( x < ( leaf_x + leaf_w ) ) && ( x < w ); x++ )
			{
				if( is_top_edge || ( x == leaf_x ) )
				{
					dst_row[ x ].color = LEAF_BORDER_COLOR;
				}
				else
				{
					int      src_x = mid_x + ( ( x - mid_x ) >> 1 );
					HSLCOLOR px_hsl = RGBToHSL( src_row[ src_x ] );

					px_hsl.h = block_hsl.h;
					px_hsl.s = 1.0f;

					dst_row[ x ] = HSLToRGB( px_hsl );
				}
			}
		}
	}
}

static void GdiShader20( int w, int h, int i )
{
	const int   BORDER_MARGIN = 1;
	const float WAVE_FREQ = 0.02f;
	const float WAVE_SPEED = 0.3f;
	const float WAVE_AMPLITUDE = 16.0f;
	const int   EDGE_GAIN = 4;
	const int   DODGE_CLAMP_MAX = 250;

	float frame_f = ( float )i;
	int   x;
	int   y;

	for( y = BORDER_MARGIN; y < ( h - BORDER_MARGIN ); y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *cur_row = &TmpBuf[ y * w ];
		PIXEL32 *up_row = &TmpBuf[ ( y - 1 ) * w ];
		int      wave = ( int )( FastSin( ( ( float )y * WAVE_FREQ ) + ( frame_f * WAVE_SPEED ) ) * WAVE_AMPLITUDE );

		for( x = BORDER_MARGIN; x < ( w - BORDER_MARGIN ); x++ )
		{
			int src_x = x + wave;
			if( src_x < BORDER_MARGIN )
			{
				src_x = BORDER_MARGIN;
			}
			else if( src_x >= ( w - BORDER_MARGIN ) )
			{
				src_x = ( w - BORDER_MARGIN ) - 1;
			}

			PIXEL32 px = cur_row[ src_x ];
			int     edge_r = abs( px.r - up_row[ src_x ].r ) * EDGE_GAIN;
			int     edge_g = abs( px.g - cur_row[ src_x - 1 ].g ) * EDGE_GAIN;
			int     edge_b = abs( px.b - up_row[ src_x ].b ) * EDGE_GAIN;

			if( edge_r > DODGE_CLAMP_MAX ) edge_r = DODGE_CLAMP_MAX;
			if( edge_g > DODGE_CLAMP_MAX ) edge_g = DODGE_CLAMP_MAX;
			if( edge_b > DODGE_CLAMP_MAX ) edge_b = DODGE_CLAMP_MAX;

			dst_row[ x ].r = ClampByte( ( cur_row[ x ].r << 8 ) / ( 256 - edge_r ) );
			dst_row[ x ].g = ClampByte( ( cur_row[ x ].g << 8 ) / ( 256 - edge_g ) );
			dst_row[ x ].b = ClampByte( ( cur_row[ x ].b << 8 ) / ( 256 - edge_b ) );
		}
	}
}

static void GdiShader21( int w, int h, int i )
{
	const int   BEAT_INTERVAL = 4;
	const int   BEAT_ZOOM = 195;
	const int   BASE_ZOOM = 238;
	const float COMPLEMENT_HUE_SHIFT = 0.5f;
	const int   HUE_TIME_STEP = 17;
	const int   HUE_MASK = 255;

	int   center_x = w / 2;
	int   center_y = h / 2;
	int   is_beat = ( ( i % BEAT_INTERVAL ) == 0 );
	int   zoom = is_beat ? BEAT_ZOOM : BASE_ZOOM;
	float hue_shift = is_beat
		? COMPLEMENT_HUE_SHIFT
		: ( ( float )( ( i * HUE_TIME_STEP ) & HUE_MASK ) / 255.0f );

	int x;
	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		PIXEL32 *orig_row = &TmpBuf[ y * w ];
		int      src_y = center_y + ( ( ( y - center_y ) * zoom ) >> 8 );

		if( src_y < 0 ) src_y = 0; else if( src_y >= h ) src_y = h - 1;

		PIXEL32 *zoom_row = &TmpBuf[ src_y * w ];

		for( x = 0; x < w; x++ )
		{
			int src_x = center_x + ( ( ( x - center_x ) * zoom ) >> 8 );
			if( src_x < 0 ) src_x = 0; else if( src_x >= w ) src_x = w - 1;

			PIXEL32 zoom_px = zoom_row[ src_x ];
			PIXEL32 orig_px = orig_row[ x ];

			PIXEL32 blended;
			blended.r = ClampByte( ( zoom_px.r + orig_px.r ) - ( ( zoom_px.r * orig_px.r ) >> 7 ) );
			blended.g = ClampByte( ( zoom_px.g + orig_px.g ) - ( ( zoom_px.g * orig_px.g ) >> 7 ) );
			blended.b = ClampByte( ( zoom_px.b + orig_px.b ) - ( ( zoom_px.b * orig_px.b ) >> 7 ) );

			HSLCOLOR hsl = RGBToHSL( blended );
			hsl.h += hue_shift;
			while( hsl.h >= 1.0f )
			{
				hsl.h -= 1.0f;
			}

			hsl.s = 1.0f;
			if( is_beat )
			{
				hsl.l = 1.0f - hsl.l;
			}

			dst_row[ x ] = HSLToRGB( hsl );
		}
	}
}

static void GdiShader22( int w, int h, int i )
{
	static const uint8_t GLYPHS[ 5 ][ 8 ] = {
		{ 0x00, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00 },
		{ 0x00, 0x18, 0x18, 0x00, 0x00, 0x18, 0x18, 0x00 },
		{ 0x18, 0x18, 0x7E, 0x7E, 0x18, 0x18, 0x00, 0x00 },
		{ 0x66, 0xFF, 0x66, 0x66, 0xFF, 0x66, 0x00, 0x00 },
		{ 0x3C, 0x66, 0x6E, 0x6E, 0x60, 0x3C, 0x00, 0x00 }
	};

	const int CELL_SIZE = 8;
	const int GLYPH_LEVELS = 5;
	const int MAX_RGB_SUM = 766;

	int   pulse_shift = ( i & 1 ) ? 1 : 0;
	DWORD fg_color = ( ( i & 3 ) == 0 ) ? 0x00FF00FF : 0x0000FF44;

	int cell_x;
	int cell_y;
	int x;
	int y;

	for( cell_y = 0; cell_y <= ( h - CELL_SIZE ); cell_y += CELL_SIZE )
	{
		for( cell_x = 0; cell_x <= ( w - CELL_SIZE ); cell_x += CELL_SIZE )
		{
			PIXEL32 sample = TmpBuf[ ( ( cell_y + 4 ) * w ) + ( cell_x + 4 ) ];
			int     luma = sample.r + sample.g + sample.b;
			int     level = ( luma * GLYPH_LEVELS ) / MAX_RGB_SUM;

			if( level >= GLYPH_LEVELS )
			{
				level = GLYPH_LEVELS - 1;
			}

			for( y = 0; y < CELL_SIZE; y++ )
			{
				PIXEL32 *dst_row = &ScrBuf[ ( ( cell_y + y ) * w ) + cell_x ];
				uint8_t  bits = GLYPHS[ level ][ ( y + pulse_shift ) & 7 ];

				for( x = 0; x < CELL_SIZE; x++ )
				{
					int bit_on = ( bits >> ( 7 - x ) ) & 1;
					dst_row[ x ].color = bit_on ? fg_color : 0x00000000;
				}
			}
		}
	}
}

static void GdiShader23( int w, int h, int i )
{
	const float ZOOM_SPEED = 0.965f;
	const float TWIST_AMOUNT = 0.035f;
	const float WAVE_SPEED = 0.18f;
	const float HUE_SPEED = 0.015f;

	float cx = w * 0.5f;
	float cy = h * 0.5f;
	float time = ( float )i * WAVE_SPEED;

	float twist_base = FastSin( time ) * TWIST_AMOUNT;
	int   chroma_shift = ( int )( FastSin( time * 2.3f ) * 12.0f );

	int glitch_y_band = ( ( i % 16 ) == 0 ) ? ( ( i * 37 ) % h ) : -1;

	for( int y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		float dy = ( float )y - cy;

		int row_glitch = ( glitch_y_band >= 0 && abs( y - glitch_y_band ) < 24 ) ? 40 : 0;

		for( int x = 0; x < w; x++ )
		{
			float dx = ( float )x - cx;

			float dist_sq = ( dx * dx + dy * dy ) * 0.00001f;

			float angle = twist_base * dist_sq;
			float s = FastSin( angle );
			float c = FastCos( angle );

			float src_xf = cx + ( dx * c - dy * s ) * ZOOM_SPEED + ( float )row_glitch;
			float src_yf = cy + ( dx * s + dy * c ) * ZOOM_SPEED;

			int base_x = ( int )src_xf;
			int base_y = ( int )src_yf;

			if( base_x < 0 )
			{
				base_x = -base_x;
			}

			if( base_y < 0 )
			{
				base_y = -base_y;
			}

			if( base_x >= w )
			{
				base_x = ( w - 1 ) - ( base_x % w );
			}

			if( base_y >= h )
			{
				base_y = ( h - 1 ) - ( base_y % h );
			}

			int rx = base_x + chroma_shift;
			int bx = base_x - chroma_shift;

			if( rx < 0 )
			{
				rx = 0;
			}
			else if( rx >= w )
			{
				rx = w - 1;
			}

			if( bx < 0 )
			{
				bx = 0;
			}
			else if( bx >= w )
			{
				bx = w - 1;
			}

			PIXEL32 mixed;
			mixed.r = TmpBuf[ base_y * w + rx ].r;
			mixed.g = TmpBuf[ base_y * w + base_x ].g;
			mixed.b = TmpBuf[ base_y * w + bx ].b;
			mixed.a = 255;

			HSLCOLOR hsl = RGBToHSL( mixed );
			hsl.h += HUE_SPEED + ( dist_sq * 0.03f );
			if( hsl.h >= 1.0f ) hsl.h -= 1.0f;
			if( hsl.h < 0.0f )  hsl.h += 1.0f;

			hsl.s = min( 1.0f, hsl.s * 1.15f + 0.05f );

			dst_row[ x ] = HSLToRGB( hsl );
		}
	}
}

static void GdiShader24( int w, int h, int i )
{
	const float MELT_WAVE_FREQ = 0.03f;
	const float MELT_SPEED = 0.22f;
	const float MAX_DROP = 14.0f;

	float time = ( float )i * MELT_SPEED;

	for( int x = 0; x < w; x++ )
	{
		float n1 = FastSin( ( float )x * MELT_WAVE_FREQ + time );
		float n2 = FastSin( ( float )x * ( MELT_WAVE_FREQ * 2.7f ) - time * 1.5f );
		int   drop = ( int )( ( n1 + n2 + 2.0f ) * 0.25f * MAX_DROP ) + 1;

		for( int y = h - 1; y >= 0; y-- )
		{
			int src_y = y - drop;
			if( src_y < 0 )
			{
				src_y += h;
			}

			PIXEL32 src = TmpBuf[ src_y * w + x ];
			PIXEL32 orig = TmpBuf[ y * w + x ];

			int r = ( ( src.r * 3 + orig.g ) >> 2 ) + ( ( i & 7 ) == 0 ? 12 : 0 );
			int g = ( ( src.g * 3 + orig.b ) >> 2 );
			int b = ( ( src.b * 3 + orig.r ) >> 2 ) + ( drop >> 1 );

			PIXEL32 *dst = &ScrBuf[ y * w + x ];
			dst->r = ClampByte( r );
			dst->g = ClampByte( g );
			dst->b = ClampByte( b );
		}
	}
}

static void GdiShader25( int w, int h, int i )
{
	const int   BASE_TILE_SIZE = 1024;
	const int   TILE_STEP = 5;
	const int   TILE_MOD = 992;
	const float SLIDE_SPEED = 0.25f;
	const float SLIDE_AMP = 24.0f;
	const int   SCANLINE_BOOST_G = 45;
	const int   SCANLINE_BOOST_B = 65;

	int   tile_size = BASE_TILE_SIZE - ( ( i * TILE_STEP ) % TILE_MOD );
	float time = ( float )i * SLIDE_SPEED;
	int   slide_amt = ( int )( FastSin( time ) * SLIDE_AMP );
	int   mode = ( i >> 4 ) & 1;
	int   tile_y = 0;
	int   next_tile_y = tile_size;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row;
		int      is_scanline;
		int      tile_x;
		int      next_tile_x;
		int      x;

		if( y == next_tile_y )
		{
			tile_y++;
			next_tile_y += tile_size;
		}

		dst_row = &ScrBuf[ y * w ];
		is_scanline = ( y & 3 ) == 0;
		tile_x = 0;
		next_tile_x = tile_size;

		for( x = 0; x < w; x++ )
		{
			int     dir;
			int     src_x;
			int     src_y;
			PIXEL32 src;
			int     r;
			int     g;
			int     b;

			if( x == next_tile_x )
			{
				tile_x++;
				next_tile_x += tile_size;
			}

			dir = ( ( tile_x + tile_y ) & 1 ) ? 1 : -1;
			src_x = x;
			src_y = y;

			if( mode == 0 )
			{
				src_x = x + ( slide_amt * dir );
			}
			else
			{
				src_y = y + ( slide_amt * dir );
			}

			src_x %= w;
			if( src_x < 0 )
			{
				src_x += w;
			}

			src_y %= h;
			if( src_y < 0 )
			{
				src_y += h;
			}

			src = TmpBuf[ src_y * w + src_x ];
			r = src.r;
			g = src.g;
			b = src.b;

			if( dir > 0 && ( ( i >> 3 ) & 1 ) )
			{
				r = 255 - r;
				g = 255 - g;
				b = 255 - b;
			}

			if( is_scanline )
			{
				g = min( 255, g + SCANLINE_BOOST_G );
				b = min( 255, b + SCANLINE_BOOST_B );
			}

			dst_row[ x ].r = ( BYTE )r;
			dst_row[ x ].g = ( BYTE )g;
			dst_row[ x ].b = ( BYTE )b;
		}
	}
}

static void GdiShader26( int w, int h, int i )
{
	const float WAVE_SPEED = 0.15f;
	const float WAVE_FREQ = 0.025f;
	const float MAX_SPLIT = 28.0f;
	const float WAVE_AMP = 16.0f;
	const int   GLITCH_BAND_HALF = 18;
	const int   GLITCH_SHIFT = 45;
	const int   SCAN_BOOST = 18;

	float time = ( float )i * WAVE_SPEED;
	int   base_rx = ( int )( FastSin( time ) * MAX_SPLIT );
	int   base_ry = ( int )( FastSin( time * 0.8f + 1.0f ) * ( MAX_SPLIT * 0.5f ) );
	int   base_gx = ( int )( FastSin( time * 1.1f + 2.094f ) * ( MAX_SPLIT * 0.6f ) );
	int   base_gy = ( int )( FastSin( time * 0.9f + 4.188f ) * ( MAX_SPLIT * 0.6f ) );
	int   base_bx = -base_rx;
	int   base_by = -base_ry;
	int   glitch_y = ( ( i & 7 ) == 0 ) ? ( ( i * 53 ) % h ) : -1;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		int      wave_x = ( int )( FastSin( ( float )y * WAVE_FREQ + time * 1.4f ) * WAVE_AMP );
		int      glitch_shift = ( glitch_y >= 0 && abs( y - glitch_y ) < GLITCH_BAND_HALF ) ? GLITCH_SHIFT : 0;
		int      ry = ( y + base_ry ) % h;
		int      gy = ( y + base_gy ) % h;
		int      by = ( y + base_by ) % h;
		PIXEL32 *row_r;
		PIXEL32 *row_g;
		PIXEL32 *row_b;
		int      shift_r;
		int      shift_g;
		int      shift_b;
		int      x;

		if( ry < 0 )
		{
			ry += h;
		}
		if( gy < 0 )
		{
			gy += h;
		}
		if( by < 0 )
		{
			by += h;
		}

		row_r = &TmpBuf[ ry * w ];
		row_g = &TmpBuf[ gy * w ];
		row_b = &TmpBuf[ by * w ];

		shift_r = base_rx + wave_x + glitch_shift;
		shift_g = base_gx - ( wave_x >> 1 );
		shift_b = base_bx - wave_x - glitch_shift;

		for( x = 0; x < w; x++ )
		{
			int  rx = ( x + shift_r ) % w;
			int  gx = ( x + shift_g ) % w;
			int  bx = ( x + shift_b ) % w;
			BYTE r;
			BYTE g;
			BYTE b;

			if( rx < 0 )
			{
				rx += w;
			}
			if( gx < 0 )
			{
				gx += w;
			}
			if( bx < 0 )
			{
				bx += w;
			}

			r = row_r[ rx ].r;
			g = row_g[ gx ].g;
			b = row_b[ bx ].b;

			if( ( y % 3 ) == 0 )
			{
				r = ClampByte( ( int )r + SCAN_BOOST );
				b = ClampByte( ( int )b + SCAN_BOOST );
			}

			dst_row[ x ].r = r;
			dst_row[ x ].g = g;
			dst_row[ x ].b = b;
		}
	}
}

static void GdiShader27( int w, int h, int i )
{
	( void )i;

	const int SHIFT_R = 2;
	const int SHIFT_G = 1;
	const int SHIFT_B = -2;

	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *src_row = &TmpBuf[ y * w ];
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		int      x;

		for( x = 0; x < w; x++ )
		{
			int rx = ( x + SHIFT_R ) % w;
			int gx = ( x + SHIFT_G ) % w;
			int bx = ( x + SHIFT_B ) % w;

			if( rx < 0 )
			{
				rx += w;
			}
			if( gx < 0 )
			{
				gx += w;
			}
			if( bx < 0 )
			{
				bx += w;
			}

			dst_row[ x ].r = src_row[ rx ].r;
			dst_row[ x ].g = src_row[ gx ].g;
			dst_row[ x ].b = src_row[ bx ].b;
		}
	}
}

static void GdiShader28( int w, int h, int i )
{
	const float PULSE_SPEED = 0.02f;
	const int   BLOCK_MOD = 5;
	const int   MIN_BLOCK_SIZE = 2;
	const int   COLOR_MASK = 255;

	float max_block = ( float )( i % BLOCK_MOD );
	float wave = ( FastSin( ( float )i * PULSE_SPEED ) + 1.0f ) * 0.5f;
	int   block_size = MIN_BLOCK_SIZE + ( int )( wave * max_block );
	int   color_shift = i & COLOR_MASK;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		int      sample_y = ( y / block_size ) * block_size;
		PIXEL32 *src_row = &TmpBuf[ sample_y * w ];
		int      x;

		for( x = 0; x < w; x++ )
		{
			int     sample_x = ( x / block_size ) * block_size;
			PIXEL32 src = src_row[ sample_x ];
			int     r = ( src.r + ( color_shift >> 3 ) ) & COLOR_MASK;
			int     g = ( src.g + ( color_shift >> 4 ) ) & COLOR_MASK;
			int     b = ( src.b + ( color_shift >> 2 ) ) & COLOR_MASK;

			dst_row[ x ].r = ( BYTE )( ( src.r * 3 + r ) >> 2 );
			dst_row[ x ].g = ( BYTE )( ( src.g * 3 + g ) >> 2 );
			dst_row[ x ].b = ( BYTE )( ( src.b * 3 + b ) >> 2 );
		}
	}
}

static void GdiShader29( int w, int h, int i )
{
	const int DCT_BLOCK_SIZE = 8;
	const int LEVEL_SHIFT = 128;
	const int FREQ_BAND_COUNT = 7;

	int block_r[ 8 ];
	int block_g[ 8 ];
	int block_b[ 8 ];
	int glitch_freq = 1 + ( ( i >> 2 ) % FREQ_BAND_COUNT );
	int quant_shift = 2 + ( ( i >> 3 ) & 3 );
	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *src_row = &TmpBuf[ y * w ];
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		int      x;

		for( x = 0; x <= w - DCT_BLOCK_SIZE; x += DCT_BLOCK_SIZE )
		{
			int k;

			for( k = 0; k < DCT_BLOCK_SIZE; k++ )
			{
				block_r[ k ] = ( int )src_row[ x + k ].r - LEVEL_SHIFT;
				block_g[ k ] = ( int )src_row[ x + k ].g - LEVEL_SHIFT;
				block_b[ k ] = ( int )src_row[ x + k ].b - LEVEL_SHIFT;
			}

			FastDCT1D( block_r );
			FastDCT1D( block_g );
			FastDCT1D( block_b );

			for( k = 1; k < DCT_BLOCK_SIZE; k++ )
			{
				block_r[ k ] = ( block_r[ k ] >> quant_shift ) << quant_shift;
				block_g[ k ] = ( block_g[ k ] >> quant_shift ) << quant_shift;
				block_b[ k ] = ( block_b[ k ] >> quant_shift ) << quant_shift;
			}

			block_r[ glitch_freq ] = -block_r[ glitch_freq ];
			block_b[ DCT_BLOCK_SIZE - glitch_freq ] <<= 1;

			FastIDCT1D( block_r );
			FastIDCT1D( block_g );
			FastIDCT1D( block_b );

			for( k = 0; k < DCT_BLOCK_SIZE; k++ )
			{
				dst_row[ x + k ].r = ClampByte( block_r[ k ] + LEVEL_SHIFT );
				dst_row[ x + k ].g = ClampByte( block_g[ k ] + LEVEL_SHIFT );
				dst_row[ x + k ].b = ClampByte( block_b[ k ] + LEVEL_SHIFT );
			}
		}

		for( ; x < w; x++ )
		{
			dst_row[ x ] = src_row[ x ];
		}
	}
}

static void GdiShader30( int w, int h, int i )
{
	const float ORBIT_SPEED = 0.25f;
	const float ORBIT_RADIUS = 8.0f;
	const float HALF_PI = 1.5707963f;
	const int   EDGE_GAIN = 3;
	const int   PHASE_SHIFT = 3;
	const int   PHASE_COUNT = 3;

	float time = ( float )i * ORBIT_SPEED;
	int   offset_x = ( int )( FastSin( time ) * ORBIT_RADIUS );
	int   offset_y = ( int )( FastSin( time + HALF_PI ) * ORBIT_RADIUS );
	int   color_phase = ( i >> PHASE_SHIFT ) % PHASE_COUNT;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		int      up_y = ( y > 0 ) ? ( y - 1 ) : 0;
		int      orb_y = ( y + offset_y ) % h;
		int      x;

		if( orb_y < 0 )
		{
			orb_y += h;
		}

		for( x = 0; x < w; x++ )
		{
			int     left_x = ( x > 0 ) ? ( x - 1 ) : 0;
			int     orb_x = ( x + offset_x ) % w;
			PIXEL32 cur;
			PIXEL32 left;
			PIXEL32 up;
			PIXEL32 orb;
			int     edge_r;
			int     edge_g;
			int     edge_b;
			int     r;
			int     g;
			int     b;

			if( orb_x < 0 )
			{
				orb_x += w;
			}

			cur = TmpBuf[ y * w + x ];
			left = TmpBuf[ y * w + left_x ];
			up = TmpBuf[ up_y * w + x ];
			orb = TmpBuf[ orb_y * w + orb_x ];

			edge_r = ( abs( ( int )cur.r - ( int )left.r ) + abs( ( int )cur.r - ( int )up.r ) ) * EDGE_GAIN;
			edge_g = ( abs( ( int )cur.g - ( int )left.g ) + abs( ( int )cur.g - ( int )up.g ) ) * EDGE_GAIN;
			edge_b = ( abs( ( int )cur.b - ( int )left.b ) + abs( ( int )cur.b - ( int )up.b ) ) * EDGE_GAIN;

			r = ( orb.r >> 1 ) + edge_r;
			g = ( orb.g >> 1 ) + edge_g;
			b = ( orb.b >> 1 ) + edge_b;

			if( color_phase == 0 )
			{
				r += edge_b >> 1;
				b += edge_r >> 1;
			}
			else if( color_phase == 1 )
			{
				g += edge_r >> 1;
				b += edge_g >> 1;
			}
			else
			{
				r += edge_g >> 1;
				g += edge_b >> 1;
			}

			dst_row[ x ].r = ClampByte( r );
			dst_row[ x ].g = ClampByte( g );
			dst_row[ x ].b = ClampByte( b );
		}
	}
}

static void GdiShader31( int w, int h, int i )
{
	static const int BAYER_4X4[ 4 ][ 4 ] = {
		{   0, 128,  32, 160 },
		{ 192,  64, 224,  96 },
		{  48, 176,  16, 144 },
		{ 240, 112, 208,  80 }
	};

	const int BAYER_MASK = 3;
	const int SCROLL_SPEED_X = 2;
	const int SCROLL_SPEED_Y = 1;
	const int QUANT_LEVELS = 4;
	const int QUANT_DIV = 64;
	const int QUANT_STEP = 85;
	const int DITHER_SHIFT = 2;

	int half_w = w >> 1;
	int half_h = h >> 1;
	int scroll_x = ( i * SCROLL_SPEED_X ) % half_w;
	int scroll_y = ( i * SCROLL_SPEED_Y ) % half_h;
	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];

		int      mirror_y = ( y < half_h ) ? y : ( h - 1 - y );
		int      src_y = ( mirror_y + scroll_y ) % half_h;

		PIXEL32 *src_row = &TmpBuf[ src_y * w ];

		int      by = y & BAYER_MASK;
		int      x;

		for( x = 0; x < w; x++ )
		{
			int     mirror_x = ( x < half_w ) ? x : ( w - 1 - x );
			int     src_x = ( mirror_x + scroll_x ) % half_w;

			PIXEL32 src = src_row[ src_x ];

			int     threshold = BAYER_4X4[ by ][ x & BAYER_MASK ] >> DITHER_SHIFT;
			int     r = ( ( int )src.r + threshold ) / QUANT_DIV;
			int     g = ( ( int )src.g + threshold ) / QUANT_DIV;
			int     b = ( ( int )src.b + threshold ) / QUANT_DIV;

			if( r >= QUANT_LEVELS )
			{
				r = QUANT_LEVELS - 1;
			}
			if( g >= QUANT_LEVELS )
			{
				g = QUANT_LEVELS - 1;
			}
			if( b >= QUANT_LEVELS )
			{
				b = QUANT_LEVELS - 1;
			}

			dst_row[ x ].r = ( BYTE )( r * QUANT_STEP );
			dst_row[ x ].g = ( BYTE )( g * QUANT_STEP );
			dst_row[ x ].b = ( BYTE )( b * QUANT_STEP );
		}
	}
}

static void GdiShader32( int w, int h, int i )
{
	const float TUNNEL_SPEED = 0.0002f;
	const float ZOOM_BASE = 0.97f;
	const float ZOOM_PULSE = 0.015f;
	const float TWIST_SCALE = 0.000015f;
	const float TWIST_FREQ_RATIO = 0.7f;
	const float RIPPLE_FREQ = 0.00008f;
	const float RIPPLE_AMP = 32.0f;
	const float HALF_PI = 1.5707963f;
	const int   COLOR_SHIFT_SPEED = 2;
	const int   COLOR_MASK = 255;

	float time = ( float )i * TUNNEL_SPEED;
	float cx = ( float )( w >> 1 );
	float cy = ( float )( h >> 1 );
	float zoom = ZOOM_BASE + ( FastSin( time ) * ZOOM_PULSE );
	float twist = FastSin( time * TWIST_FREQ_RATIO ) * TWIST_SCALE;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		float    dy = ( float )y - cy;
		float    dy2 = dy * dy;
		int      x;

		for( x = 0; x < w; x++ )
		{
			float   dx = ( float )x - cx;
			float   dist2 = ( dx * dx ) + dy2;
			float   angle = dist2 * twist;
			float   s = FastSin( angle );
			float   c = FastSin( angle + HALF_PI );
			int     src_x = ( int )( cx + ( ( dx * c ) - ( dy * s ) ) * zoom );
			int     src_y = ( int )( cy + ( ( dx * s ) + ( dy * c ) ) * zoom );
			PIXEL32 src;
			int     plasma;
			int     r;
			int     g;
			int     b;

			if( src_x < 0 )
			{
				src_x = -src_x;
			}
			if( src_y < 0 )
			{
				src_y = -src_y;
			}
			if( src_x >= w )
			{
				src_x = ( w - 1 ) - ( src_x % w );
			}
			if( src_y >= h )
			{
				src_y = ( h - 1 ) - ( src_y % h );
			}

			src = TmpBuf[ src_y * w + src_x ];

			plasma = ( int )( ( FastSin( dist2 * RIPPLE_FREQ - time * 2.0f ) + 1.0f ) * RIPPLE_AMP );

			r = ( ( int )src.r + plasma + ( ( i * COLOR_SHIFT_SPEED ) & COLOR_MASK ) ) & COLOR_MASK;
			g = ( ( int )src.g + ( plasma >> 1 ) ) & COLOR_MASK;
			b = ( ( int )src.b - plasma + COLOR_MASK + 1 ) & COLOR_MASK;

			dst_row[ x ].r = ( BYTE )( ( ( int )src.r * 3 + r ) >> 2 );
			dst_row[ x ].g = ( BYTE )( ( ( int )src.g * 3 + g ) >> 2 );
			dst_row[ x ].b = ( BYTE )( ( ( int )src.b * 3 + b ) >> 2 );
		}
	}
}

static void GdiShader33( int w, int h, int i )
{
	const float RIPPLE_FREQ_X = 0.04f;
	const float RIPPLE_FREQ_Y = 0.03f;
	const float RIPPLE_SPEED = 0.12f;
	const float RIPPLE_AMP = 12.0f;
	const int   BLEND_ORIG = 3;
	const int   BLEND_SHIFT = 2;

	float time = ( float )i * RIPPLE_SPEED;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *src_row = &TmpBuf[ y * w ];
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		float    wy = FastSin( ( float )y * RIPPLE_FREQ_Y + time );
		int      x;

		for( x = 0; x < w; x++ )
		{
			float   wx = FastSin( ( float )x * RIPPLE_FREQ_X - time );
			int     off_x = ( int )( ( wx + wy ) * RIPPLE_AMP );
			int     off_y = ( int )( ( wx - wy ) * RIPPLE_AMP );
			int     sx = x + off_x;
			int     sy = y + off_y;
			PIXEL32 moved;
			PIXEL32 orig;

			if( sx < 0 )
			{
				sx = 0;
			}
			else if( sx >= w )
			{
				sx = w - 1;
			}

			if( sy < 0 )
			{
				sy = 0;
			}
			else if( sy >= h )
			{
				sy = h - 1;
			}

			moved = TmpBuf[ sy * w + sx ];
			orig = src_row[ x ];

			dst_row[ x ].r = ( BYTE )( ( ( int )orig.r * BLEND_ORIG + ( int )moved.r ) >> BLEND_SHIFT );
			dst_row[ x ].g = ( BYTE )( ( ( int )orig.g * BLEND_ORIG + ( int )moved.g ) >> BLEND_SHIFT );
			dst_row[ x ].b = ( BYTE )( ( ( int )orig.b * BLEND_ORIG + ( int )moved.b ) >> BLEND_SHIFT );
		}
	}
}

static void GdiShader34( int w, int h, int i )
{
	const float HEAT_FREQ_X = 0.03f;
	const float HEAT_FREQ_Y = 0.05f;
	const float HEAT_SPEED = 0.16f;
	const float HEAT_AMP = 6.0f;
	const int   RISE_SPEED = 2;
	const int   PRISM_SHIFT = 10;
	const int   BLEND_RISE = 3;
	const int   BLEND_SHIFT = 2;

	float time = ( float )i * HEAT_SPEED;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		int      base_y = ( y + RISE_SPEED ) % h;
		float    wave_y = FastSin( ( float )y * HEAT_FREQ_Y + time );
		PIXEL32 *src_row = &TmpBuf[ base_y * w ];
		int      x;

		for( x = 0; x < w; x++ )
		{
			float   wave_x = FastSin( ( float )x * HEAT_FREQ_X - time );
			int     sway = ( int )( ( wave_x + wave_y ) * HEAT_AMP );
			int     rx = ( x + sway + PRISM_SHIFT ) % w;
			int     gx = ( x + sway ) % w;
			int     bx = ( x + sway - PRISM_SHIFT ) % w;
			PIXEL32 orig;
			int     r;
			int     g;
			int     b;

			if( rx < 0 )
			{
				rx += w;
			}
			if( gx < 0 )
			{
				gx += w;
			}
			if( bx < 0 )
			{
				bx += w;
			}

			orig = TmpBuf[ y * w + x ];
			r = ( ( int )src_row[ rx ].r * BLEND_RISE + ( int )orig.r ) >> BLEND_SHIFT;
			g = ( ( int )src_row[ gx ].g * BLEND_RISE + ( int )orig.g ) >> BLEND_SHIFT;
			b = ( ( int )src_row[ bx ].b * BLEND_RISE + ( int )orig.b ) >> BLEND_SHIFT;

			dst_row[ x ].r = ( BYTE )r;
			dst_row[ x ].g = ( BYTE )g;
			dst_row[ x ].b = ( BYTE )b;
		}
	}
}

static void GdiShader35( int w, int h, int i )
{
	const int SCATTER_RADIUS = 5;
	const int SCATTER_DIAMETER = 11;
	const int BLEND_ORIG = 3;
	const int BLEND_SHIFT = 2;
	const int COLOR_MASK = 255;
	const int LEVEL_SHIFT_MAX = 4;
	const int LEVEL_SPEED_SHIFT = 4;

	int quant_shift = 1 + ( ( i >> LEVEL_SPEED_SHIFT ) % LEVEL_SHIFT_MAX );
	int quant_mask = ( COLOR_MASK << quant_shift ) & COLOR_MASK;
	int quant_half = 1 << ( quant_shift - 1 );
	int y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *src_row = &TmpBuf[ y * w ];
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		int      x;

		for( x = 0; x < w; x++ )
		{
			unsigned int rnd = Xorshift32( );
			int          ox = ( int )( rnd % SCATTER_DIAMETER ) - SCATTER_RADIUS;
			int          oy = ( int )( ( rnd >> 8 ) % SCATTER_DIAMETER ) - SCATTER_RADIUS;
			int          sx = x + ox;
			int          sy = y + oy;
			PIXEL32      scat;
			PIXEL32      orig;
			int          r;
			int          g;
			int          b;

			if( sx < 0 )
			{
				sx = 0;
			}
			else if( sx >= w )
			{
				sx = w - 1;
			}

			if( sy < 0 )
			{
				sy = 0;
			}
			else if( sy >= h )
			{
				sy = h - 1;
			}

			scat = TmpBuf[ sy * w + sx ];
			orig = src_row[ x ];

			r = ( ( ( int )orig.r * BLEND_ORIG + ( int )scat.r ) >> BLEND_SHIFT );
			g = ( ( ( int )orig.g * BLEND_ORIG + ( int )scat.g ) >> BLEND_SHIFT );
			b = ( ( ( int )orig.b * BLEND_ORIG + ( int )scat.b ) >> BLEND_SHIFT );

			r = ( r & quant_mask ) + quant_half;
			g = ( g & quant_mask ) + quant_half;
			b = ( b & quant_mask ) + quant_half;

			dst_row[ x ].r = ClampByte( r );
			dst_row[ x ].g = ClampByte( g );
			dst_row[ x ].b = ClampByte( b );
		}
	}
}

static void GdiShader36( int w, int h, int i )
{
	const float ROT_SPEED = 0.015f;
	const float ZOOM_SCALE = 0.85f;
	const float HALF_PI = 1.5707963f;
	const int   COLOR_SHIFT_SPEED = 1;
	const int   COLOR_MASK = 255;
	const int   BLEND_ORIG = 3;
	const int   BLEND_SHIFT = 2;

	float angle = ( float )i * ROT_SPEED;
	float s = FastSin( angle );
	float c = FastSin( angle + HALF_PI );
	float half_w = ( float )( w >> 1 );
	float half_h = ( float )( h >> 1 );
	int   hue_add = ( i * COLOR_SHIFT_SPEED ) & COLOR_MASK;
	int   y;

	for( y = 0; y < h; y++ )
	{
		PIXEL32 *dst_row = &ScrBuf[ y * w ];
		float    dy = ( float )y - half_h;
		float    ady = ( dy < 0.0f ) ? -dy : dy;
		int      x;

		for( x = 0; x < w; x++ )
		{
			float   dx = ( float )x - half_w;
			float   adx = ( dx < 0.0f ) ? -dx : dx;
			float   mx = ( adx > ady ) ? adx : ady;
			float   my = ( adx > ady ) ? ady : adx;
			int     sx = ( int )( half_w + ( ( mx * c ) - ( my * s ) ) * ZOOM_SCALE );
			int     sy = ( int )( half_h + ( ( mx * s ) + ( my * c ) ) * ZOOM_SCALE );
			PIXEL32 src;
			PIXEL32 orig;
			int     r;
			int     g;
			int     b;

			if( sx < 0 )
			{
				sx = -sx;
			}
			if( sy < 0 )
			{
				sy = -sy;
			}
			if( sx >= w )
			{
				sx = ( w - 1 ) - ( sx % w );
			}
			if( sy >= h )
			{
				sy = ( h - 1 ) - ( sy % h );
			}

			src = TmpBuf[ sy * w + sx ];
			orig = TmpBuf[ y * w + x ];

			r = ( ( int )src.r + hue_add ) & COLOR_MASK;
			g = ( ( int )src.g + ( hue_add >> 1 ) ) & COLOR_MASK;
			b = ( ( int )src.b - hue_add + COLOR_MASK + 1 ) & COLOR_MASK;

			dst_row[ x ].r = ( BYTE )( ( ( int )orig.r * BLEND_ORIG + r ) >> BLEND_SHIFT );
			dst_row[ x ].g = ( BYTE )( ( ( int )orig.g * BLEND_ORIG + g ) >> BLEND_SHIFT );
			dst_row[ x ].b = ( BYTE )( ( ( int )orig.b * BLEND_ORIG + b ) >> BLEND_SHIFT );
		}
	}
}

GDI_EFFECT *GdiEffects[ ] = {
	GdiEffect1,  GdiEffect2,  GdiEffect3,  GdiEffect4,
	GdiEffect5,  GdiEffect6,  GdiEffect7,  GdiEffect8,
	GdiEffect9,  GdiEffect10, GdiEffect11, GdiEffect12,
	GdiEffect13, GdiEffect14, GdiEffect15, GdiEffect16
};

GDI_SHADER *GdiShaders[ ] = {
	GdiShader1,  GdiShader2,  GdiShader3,  GdiShader4,
	GdiShader5,  GdiShader6,  GdiShader7,  GdiShader8,
	GdiShader9,  GdiShader10, GdiShader11, GdiShader12,
	GdiShader13, GdiShader14, GdiShader15, GdiShader16,
	GdiShader17, GdiShader18, GdiShader19, GdiShader20,
	GdiShader21, GdiShader22, GdiShader23, GdiShader24,
	GdiShader25, GdiShader26, GdiShader27, GdiShader28,
	GdiShader29, GdiShader30, GdiShader31, GdiShader32,
	GdiShader33, GdiShader34, GdiShader35, GdiShader36
};

uint32_t EffectCount = ( sizeof( GdiEffects ) / sizeof( GdiEffects[ 0 ] ) );

uint32_t ShaderCount = ( sizeof( GdiShaders ) / sizeof( GdiShaders[ 0 ] ) );

void ExecuteGDI( GDI_EFFECT *PreGdi, GDI_SHADER *GdiShader, GDI_EFFECT *PostGdi, DWORD sec )
{
	const DWORD MS_PER_SECOND = 1000;
	const DWORD FRAME_INTERVAL_MS = 25;
	const int   REDRAW_PROB_MASK = 63;

	DWORD  start_time = GetTickCount( );
	DWORD  duration_ms = sec * MS_PER_SECOND;
	size_t buffer_bytes = ( size_t )Width * ( size_t )Height * sizeof( PIXEL32 );
	int    frame;

	for( frame = 0; ; frame++ )
	{
		if( ( GetTickCount( ) - start_time ) >= duration_ms )
		{
			break;
		}

		if( ( Xorshift32( ) & REDRAW_PROB_MASK ) == 0 )
		{
			RedrawWindow( NULL, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW );
		}

		if( PreGdi != NULL )
		{
			PreGdi( Width, Height, frame );
		}

		if( GdiShader != NULL )
		{
			BitBlt( hMemDC, 0, 0, Width, Height, hDeskDC, X, Y, SRCCOPY );
			memcpy( TmpBuf, ScrBuf, buffer_bytes );

			GdiShader( Width, Height, frame );

			BitBlt( hDeskDC, X, Y, Width, Height, hMemDC, 0, 0, SRCCOPY );
		}

		if( PostGdi != NULL )
		{
			PostGdi( Width, Height, frame );
		}

		Sleep( FRAME_INTERVAL_MS );
	}
}

void GdiShaderThread( GDI_SHADER *ppShader )
{
	const int   EFFECT_PICK_MASK = 3;
	const int   LONG_WEIGHT_MOD = 3;
	const DWORD LONG_DURATION_MIN = 8;
	const DWORD LONG_DURATION_MAX = 12;
	const DWORD SHORT_DURATION_MIN = 2;
	const DWORD SHORT_DURATION_MAX = 5;

	GDI_EFFECT *pre_gdi = NULL;
	GDI_EFFECT *post_gdi = NULL;
	DWORD       duration_sec;

	if( ( Xorshift32( ) & 1 ) == 0 )
	{
		RedrawWindow( NULL, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW );
	}

	if( ( Xorshift32( ) & EFFECT_PICK_MASK ) != 0 )
	{
		pre_gdi = GdiEffects[ Xorshift32( ) % EffectCount ];
	}

	if( ( Xorshift32( ) & EFFECT_PICK_MASK ) != 0 )
	{
		post_gdi = GdiEffects[ Xorshift32( ) % EffectCount ];
	}

	if( ( pre_gdi == NULL ) && ( post_gdi == NULL ) )
	{
		pre_gdi = GdiEffects[ Xorshift32( ) % EffectCount ];
	}

	duration_sec = ( ( Xorshift32( ) % LONG_WEIGHT_MOD ) != 0 )
		? ( DWORD )Xorshift32Range( LONG_DURATION_MIN, LONG_DURATION_MAX )
		: ( DWORD )Xorshift32Range( SHORT_DURATION_MIN, SHORT_DURATION_MAX );

	ExecuteGDI( pre_gdi, ppShader, post_gdi, duration_sec );
}

#pragma endregion

#pragma region AUDIO

void AudioPre_SubDrone( int sampleRate, int sampleCount, short *samples )
{
	const float BASE_FREQ = 48.0f;
	const float MOD_DIVISOR = 22.0f;
	const float MOD_AMPLITUDE = 16.0f;
	const float OUTPUT_GAIN = 14000.0f;

	float sample_rate_f = ( float )sampleRate;
	int   sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		float pos_f = ( float )sample_idx;
		float freq = BASE_FREQ + ( FastSin( pos_f / MOD_DIVISOR ) * MOD_AMPLITUDE );

		samples[ sample_idx ] = ( short )( SquareWave( pos_f, freq, sample_rate_f ) * OUTPUT_GAIN );
	}
}

void AudioPre_HeartbeatPulse( int sampleRate, int sampleCount, short *samples )
{
	const float BASE_BEAT_RATE = 2.0f;
	const float BEAT_ACCEL_SPAN = 2.5f;
	const float KICK_START_FREQ = 170.0f;
	const float KICK_END_FREQ = 36.0f;
	const float KICK_DECAY_PHASE = 0.28f;
	const float OUTPUT_GAIN = 22000.0f;

	float sample_rate_f = ( float )sampleRate;
	float sample_count_f = ( float )sampleCount;
	int   sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		float pos_f = ( float )sample_idx;
		float elapsed_s = pos_f / sample_rate_f;
		float progress = pos_f / sample_count_f;

		float beat_rate = BASE_BEAT_RATE + ( progress * BEAT_ACCEL_SPAN );
		float total_beat = elapsed_s * beat_rate;
		float beat_phase = total_beat - ( float )( ( int )total_beat );

		float freq = KICK_END_FREQ + ( KICK_START_FREQ * ( 1.0f - beat_phase ) );
		float envelope = ( beat_phase < KICK_DECAY_PHASE )
			? ( 1.0f - ( beat_phase / KICK_DECAY_PHASE ) )
			: 0.0f;

		float kick = SineWave( beat_phase * sample_rate_f, freq, sample_rate_f ) * envelope;
		samples[ sample_idx ] = ( short )( kick * OUTPUT_GAIN );
	}
}

void AudioPre_StaticCrack( int sampleRate, int sampleCount, short *samples )
{
	const int      CRACK_PROB_MASK = 15;
	const uint32_t NOISE_AMPLITUDE = 0x7FFF;
	const int      NOISE_MIDPOINT = 16384;

	int sample_idx;

	( void )sampleRate;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		if( ( Xorshift32( ) & CRACK_PROB_MASK ) == 0 )
		{
			int noise = ( ( int )( Xorshift32( ) & NOISE_AMPLITUDE ) ) - NOISE_MIDPOINT;
			samples[ sample_idx ] = ( short )noise;
		}
	}
}

void AudioDsp_DriveEcho( int sampleRate, int sampleCount, short *samples )
{
	const int   DELAY_DIVISOR = 6;
	const float PCM_MAX_FLOAT = 32767.0f;
	const float PRE_DRIVE_GAIN = 1.5f;
	const float CUBIC_CLIP_FACTOR = 0.25f;
	const float ECHO_FEEDBACK_MIX = 0.42f;

	int delay_samples = sampleRate / DELAY_DIVISOR;
	int sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		float dry = ( ( float )samples[ sample_idx ] / PCM_MAX_FLOAT ) * PRE_DRIVE_GAIN;
		float sat = ClampFloat( dry - ( ( dry * dry * dry ) * CUBIC_CLIP_FACTOR ), -1.0f, 1.0f );
		float out = sat;

		if( sample_idx >= delay_samples )
		{
			float delayed = ( float )samples[ sample_idx - delay_samples ] / PCM_MAX_FLOAT;
			out = ClampFloat( out + ( delayed * ECHO_FEEDBACK_MIX ), -1.0f, 1.0f );
		}

		samples[ sample_idx ] = ( short )( out * PCM_MAX_FLOAT );
	}
}

void AudioDsp_BreakcoreGlitch( int sampleRate, int sampleCount, short *samples )
{
	const int      CHUNK_DIVISOR = 16;
	const uint32_t GLITCH_MOD_MASK = 7;
	const uint32_t MODE_REPEAT = 0;
	const uint32_t MODE_REVERSE = 1;

	int chunk_len = sampleRate / CHUNK_DIVISOR;
	int half_chunk = chunk_len / 2;
	int pos;
	int iter;

	if( chunk_len <= 0 )
	{
		return;
	}

	for( pos = 0; ( pos + chunk_len ) < sampleCount; pos += chunk_len )
	{
		uint32_t action = Xorshift32( ) & GLITCH_MOD_MASK;

		if( ( action == MODE_REPEAT ) && ( pos >= chunk_len ) )
		{
			memcpy( &samples[ pos ], &samples[ pos - chunk_len ], ( size_t )chunk_len * sizeof( short ) );
		}
		else if( action == MODE_REVERSE )
		{
			for( iter = 0; iter < half_chunk; iter++ )
			{
				short tmp = samples[ pos + iter ];
				samples[ pos + iter ] = samples[ pos + ( chunk_len - 1 ) - iter ];
				samples[ pos + ( chunk_len - 1 ) - iter ] = tmp;
			}
		}
	}
}

void AudioDsp_AcidFilter( int sampleRate, int sampleCount, short *samples )
{
	const int   SAMPLE_HOLD_MASK = ~1;
	const int   BITCRUSH_SHIFT = 4;
	const float PCM_MAX_FLOAT = 32767.0f;

	const float LFO_RATE_HZ = 0.75f;
	const float MIN_CUTOFF = 0.10f;
	const float CUTOFF_SPAN = 0.38f;
	const float OUTPUT_DRIVE = 1.7f;

	float lowpass = 0.0f;
	float sample_rate_f = ( float )sampleRate;
	int   sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		short held = samples[ sample_idx & SAMPLE_HOLD_MASK ];
		short crushed = ( short )( ( held >> BITCRUSH_SHIFT ) << BITCRUSH_SHIFT );
		float dry = ( float )crushed / PCM_MAX_FLOAT;

		float lfo = FastSin( ( TWO_PI * LFO_RATE_HZ * ( float )sample_idx ) / sample_rate_f );
		float cutoff = MIN_CUTOFF + ( ( lfo + 1.0f ) * CUTOFF_SPAN );

		lowpass += cutoff * ( dry - lowpass );

		float wet = ClampFloat( lowpass * OUTPUT_DRIVE, -1.0f, 1.0f );
		samples[ sample_idx ] = ( short )( wet * PCM_MAX_FLOAT );
	}
}

void AudioDsp_CyberDistort( int sampleRate, int sampleCount, short *samples )
{
	const float PCM_MAX_FLOAT = 32767.0f;
	const float CARRIER_FREQ_HZ = 130.81f;
	const float DRY_MIX = 0.75f;
	const float RING_MOD_MIX = 0.65f;
	const float OUTPUT_DRIVE = 1.6f;

	float sample_rate_f = ( float )sampleRate;
	int   sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		float dry = ( float )samples[ sample_idx ] / PCM_MAX_FLOAT;
		float carrier = FastSin( ( TWO_PI * CARRIER_FREQ_HZ * ( float )sample_idx ) / sample_rate_f );

		float signal = ( dry * DRY_MIX ) + ( ( dry * carrier ) * RING_MOD_MIX );
		float wet = ClampFloat( signal * OUTPUT_DRIVE, -1.0f, 1.0f );

		samples[ sample_idx ] = ( short )( wet * PCM_MAX_FLOAT );
	}
}

void AudioSequence1( int sampleRate, int sampleCount, short *samples )
{
	const float PCM_MAX_FLOAT = 32767.0f;
	const float ACCEL_SPAN = 1.5f;
	const float LFO_DIVISOR = 10.0f;
	const float LFO_DEPTH_HZ = 120.0f;
	const float BASE_CARRIER_HZ = 520.0f;
	const float TRI_SR_MULTIPLIER = 5.0f;
	const float TRI_MIX_GAIN = 0.25f;
	const float SQR_MIX_GAIN = 0.30f;

	const float KICK_BEAT_RATE = 3.0f;
	const float KICK_START_FREQ = 160.0f;
	const float KICK_END_FREQ = 38.0f;
	const float KICK_DECAY_PHASE = 0.3f;
	const float KICK_MIX_GAIN = 0.45f;

	float sample_rate_f = ( float )sampleRate;
	float sample_count_f = ( float )sampleCount;
	int   half_samples = sampleCount / 2;
	int   sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		float pos_f = ( float )sample_idx;
		float accel = 1.0f + ( ( pos_f / sample_count_f ) * ACCEL_SPAN );

		float lfo = FastSin( ( pos_f / LFO_DIVISOR ) * accel );
		float freq = ( lfo * LFO_DEPTH_HZ ) + ( BASE_CARRIER_HZ * accel );
		float fm_shift = lfo * sample_rate_f;

		float tri = TriangleWave( pos_f, freq, ( sample_rate_f * TRI_SR_MULTIPLIER ) + fm_shift ) * TRI_MIX_GAIN;
		float sqr = SquareWave( pos_f, freq, sample_count_f ) * SQR_MIX_GAIN;

		float kick = 0.0f;
		if( sample_idx > half_samples )
		{
			float elapsed_s = pos_f / sample_rate_f;
			float total_beat = elapsed_s * KICK_BEAT_RATE;
			float beat_phase = total_beat - ( float )( ( int )total_beat );

			float kick_freq = KICK_END_FREQ + ( KICK_START_FREQ * ( 1.0f - beat_phase ) );
			float kick_env = ( beat_phase < KICK_DECAY_PHASE )
				? ( 1.0f - ( beat_phase / KICK_DECAY_PHASE ) )
				: 0.0f;

			kick = SineWave( beat_phase * sample_rate_f, kick_freq, sample_rate_f ) * kick_env * KICK_MIX_GAIN;
		}

		float mixed = ClampFloat( tri + sqr + kick, -1.0f, 1.0f );
		samples[ sample_idx ] = ( short )( mixed * PCM_MAX_FLOAT );
	}
}

void AudioSequence2( int sampleRate, int sampleCount, short *samples )
{
	uint8_t *byte_buf = ( uint8_t * )samples;
	int      byte_count = sampleCount * ( int )sizeof( short );
	int      t;

	( void )sampleRate;

	for( t = 0; t < byte_count; t++ )
	{
		byte_buf[ t ] = ( uint8_t )(
			( t | ( t % 251 ) | ( t % 257 ) )
			+ ( t & ( t >> 8 ) )
			+ ( t * ( 38 & ( t >> 9 ) ) )
			+ ( ( t % ( ( ( t >> 7 ) | ( t >> 16 ) ) + 1 ) ) ^ ( t >> 1 ) )
			);
	}
}

void AudioSequence3( int sampleRate, int sampleCount, short *samples )
{
	const float PCM_MAX_FLOAT = 32767.0f;
	const float START_LFO_DIV = 900.0f;
	const float LFO_DIV_SWEEP = 860.0f;
	const float MIN_LFO_DIV = 25.0f;

	const float STEP_PITCH_UNIT = 0.25f;
	const float LEAD_LFO_DEPTH = 220.0f;
	const float LEAD_BASE_FREQ = 480.0f;
	const float FM_RATIO = 1.5f;
	const float FM_INDEX_SWEEP = 2.5f;
	const float LEAD_MIX_GAIN = 0.28f;
	const float TRI_MIX_GAIN = 0.22f;

	const float BASS_LFO_DEPTH = 60.0f;
	const float BASS_BASE_FREQ = 140.0f;
	const float BASS_FIFTH_MULT = 1.5f;
	const float BASS_MIX_GAIN = 0.30f;

	float sample_rate_f = ( float )sampleRate;
	float sample_count_f = ( float )sampleCount;
	int   sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		float pos_f = ( float )sample_idx;
		float progress = pos_f / sample_count_f;

		float lfo_div = START_LFO_DIV - ( progress * LFO_DIV_SWEEP );
		if( lfo_div < MIN_LFO_DIV )
		{
			lfo_div = MIN_LFO_DIV;
		}

		float step_pitch = 1.0f + ( ( float )( ( sample_idx >> 13 ) & 3 ) * STEP_PITCH_UNIT );
		float lfo = FastSin( pos_f / lfo_div );
		float freq = ( ( lfo * LEAD_LFO_DEPTH ) + LEAD_BASE_FREQ ) * step_pitch;

		float fm_depth = 1.0f + ( progress * FM_INDEX_SWEEP );
		float fm_mod = FastSin( ( TWO_PI * ( freq * FM_RATIO ) * pos_f ) / sample_rate_f ) * fm_depth;
		float lead = FastSin( ( ( TWO_PI * freq * pos_f ) / sample_rate_f ) + fm_mod ) * LEAD_MIX_GAIN;

		float tri = TriangleWave( pos_f, freq * 2.0f, sample_rate_f ) * TRI_MIX_GAIN;

		float bass_mult = ( ( sample_idx >> 14 ) & 1 ) ? BASS_FIFTH_MULT : 1.0f;
		float bass_freq = ( ( lfo * BASS_LFO_DEPTH ) + BASS_BASE_FREQ ) * bass_mult;
		float bass = SquareWave( pos_f, bass_freq, sample_count_f ) * BASS_MIX_GAIN;

		float mixed = ClampFloat( lead + tri + bass, -1.0f, 1.0f );
		samples[ sample_idx ] = ( short )( mixed * PCM_MAX_FLOAT );
	}
}

void AudioSequence4( int sampleRate, int sampleCount, short *samples )
{
	uint8_t *byte_buf = ( uint8_t * )samples;
	int      byte_count = sampleCount * ( int )sizeof( short );
	int      t;

	( void )sampleRate;

	for( t = 0; t < byte_count; t++ )
	{
		byte_buf[ t ] = ( uint8_t )(
			( ( t >> 2 ) * ( ( ( t >> 9 ) & ( t >> 12 ) ) + 3 ) )
			+ ( ( t & ( t >> 7 ) ) ^ ( t >> 4 ) )
			);
	}
}

void AudioSequence5( int sampleRate, int sampleCount, short *samples )
{
	const uint64_t BYTEBEAT_CLOCK_HZ = 16000;
	const float    BASS_BASE_FREQ = 45.0f;
	const float    BASS_MOD_DIVISOR = 15.0f;
	const float    BASS_MOD_DEPTH = 25.0f;
	const float    BASS_GAIN = 28000.0f;

	const float    SCREECH_BASE_FREQ = 600.0f;
	const float    SCREECH_MOD_DIVISOR = 8.0f;
	const float    SCREECH_MOD_DEPTH = 400.0f;
	const float    SCREECH_GAIN = 22000.0f;

	const int      PCM_SAMPLE_MAX = 32767;
	const int      PCM_SAMPLE_MIN = -32768;

	float sample_rate_f = ( float )sampleRate;
	float sample_count_f = ( float )sampleCount;
	int   sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		float    pos_f = ( float )sample_idx;
		uint32_t bt = ( uint32_t )( ( ( uint64_t )sample_idx * BYTEBEAT_CLOCK_HZ ) / ( uint64_t )sampleRate );

		short raw_a = ( short )( ( bt * ( ( ( bt >> 10 ) | ( bt >> 13 ) ) & 31 ) ) << 6 );
		short raw_b = ( short )( ( bt * ( ( ( bt >> 8 ) ^ ( bt >> 11 ) ) & 15 ) ) << 7 );

		float bass_freq = BASS_BASE_FREQ + ( FastSin( pos_f / BASS_MOD_DIVISOR ) * BASS_MOD_DEPTH );
		short sub_bass = ( short )( SquareWave( pos_f, bass_freq, sample_rate_f ) * BASS_GAIN );

		float screech_freq = SCREECH_BASE_FREQ + ( FastSin( pos_f / SCREECH_MOD_DIVISOR ) * SCREECH_MOD_DEPTH );
		short screech = ( short )( SawtoothWave( pos_f, screech_freq, sample_count_f ) * SCREECH_GAIN );

		int mixed = ( int )( raw_a ^ raw_b ) + ( int )( sub_bass / 2 ) + ( int )( screech / 2 );
		if( mixed > PCM_SAMPLE_MAX ) mixed = PCM_SAMPLE_MAX;
		if( mixed < PCM_SAMPLE_MIN ) mixed = PCM_SAMPLE_MIN;

		samples[ sample_idx ] = ( short )mixed;
	}
}

void AudioSequence6( int sampleRate, int sampleCount, short *samples )
{
	const uint64_t BYTEBEAT_CLOCK_HZ = 16000;
	const float    WOBBLE_BASE_RATE = 8.0f;
	const float    WOBBLE_ACCEL_SPAN = 18.0f;
	const float    SIREN_BASE_FREQ = 580.0f;
	const float    SIREN_MOD_DEPTH = 380.0f;
	const float    SIREN_GAIN = 16000.0f;

	const int      PCM_BYTE_MIDPOINT = 128;
	const int      BYTEBEAT_GAIN = 180;
	const int      PCM_SAMPLE_MAX = 32767;
	const int      PCM_SAMPLE_MIN = -32768;

	float sample_rate_f = ( float )sampleRate;
	float sample_count_f = ( float )sampleCount;
	int   sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		float pos_f = ( float )sample_idx;
		float elapsed_s = pos_f / sample_rate_f;
		float progress = pos_f / sample_count_f;

		float wobble = FastSin( elapsed_s * ( WOBBLE_BASE_RATE + ( progress * WOBBLE_ACCEL_SPAN ) ) );
		float siren_freq = SIREN_BASE_FREQ + ( wobble * SIREN_MOD_DEPTH );
		short siren = ( short )( TriangleWave( pos_f, siren_freq, sample_rate_f ) * SIREN_GAIN );

		uint32_t bt = ( uint32_t )( ( ( uint64_t )sample_idx * BYTEBEAT_CLOCK_HZ ) / ( uint64_t )sampleRate );
		uint8_t  bb = ( uint8_t )(
			( ( bt * ( ( ( bt >> 8 ) ^ ( bt >> 11 ) ) & 15 ) ) >> 2 )
			+ ( ( bt % ( ( ( bt >> 7 ) & 63 ) + 14 ) ) << 2 )
			);
		short bb_pcm = ( short )( ( ( int )bb - PCM_BYTE_MIDPOINT ) * BYTEBEAT_GAIN );

		int mixed = ( int )samples[ sample_idx ] + ( int )( siren ^ bb_pcm );
		if( mixed > PCM_SAMPLE_MAX ) mixed = PCM_SAMPLE_MAX;
		if( mixed < PCM_SAMPLE_MIN ) mixed = PCM_SAMPLE_MIN;

		samples[ sample_idx ] = ( short )mixed;
	}
}

void AudioSequence7( int sampleRate, int sampleCount, short *samples )
{
	uint8_t *byte_buf = ( uint8_t * )samples;
	int      byte_count = sampleCount * ( int )sizeof( short );
	int      t;

	( void )sampleRate;

	for( t = 0; t < byte_count; t++ )
	{
		int lead = ( t * ( 60 & ( t >> 10 ) ) ) >> 1;
		int choir = ( t | ( t % 251 ) | ( t % 257 ) );
		int beat = ( t & ( t >> 7 ) ) + ( ( t * 3 ) & ( t >> 9 ) );
		int robot = ( ( t % ( ( ( t >> 8 ) | ( t >> 15 ) ) + 1 ) ) ^ ( t >> 1 ) );

		byte_buf[ t ] = ( uint8_t )( choir + beat + lead + robot );
	}
}

void AudioSequence8( int sampleRate, int sampleCount, short *samples )
{
	uint8_t *byte_buf = ( uint8_t * )samples;
	int      byte_count = sampleCount * ( int )sizeof( short );
	int      t;

	( void )sampleRate;

	for( t = 0; t < byte_count; t++ )
	{
		int speed = ( t >> 15 ) & 3;
		int bt = t + ( ( t * speed ) >> 3 );

		int lead = ( bt * ( ( ( ( bt >> 9 ) ^ ( bt >> 11 ) ) & 15 ) | 5 ) ) >> 2;
		int bass = ( bt * ( ( ( bt >> 12 ) & 3 ) + 2 ) ) >> 3;
		int throat = ( ( bt >> 6 ) & 31 ) + 16;
		int vocal = ( ( bt * 3 ) % throat ) << 1;
		int beat = ( ( bt & 1023 ) < 180 ) ? ( ( bt * 5 ) & 63 ) : 0;

		byte_buf[ t ] = ( uint8_t )( ( lead & 63 ) + ( bass & 63 ) + vocal + beat );
	}
}

void AudioSequence9( int sampleRate, int sampleCount, short *samples )
{
	const uint64_t BYTEBEAT_CLOCK_HZ = 16000;
	const float    BASE_ACCEL = 1.2f;
	const float    ACCEL_SPAN = 1.4f;
	const float    LFO_DIVISOR = 9.0f;
	const float    LFO_DEPTH_HZ = 150.0f;
	const float    BASE_CARRIER_HZ = 560.0f;
	const float    TRI_SR_MULTIPLIER = 5.0f;
	const float    PULSE_MIX_GAIN = 0.28f;

	const float    PCM_BYTE_MIDPOINT = 127.5f;
	const float    BYTEBEAT_MIX_GAIN = 0.35f;
	const float    OUTPUT_SCALE = 26000.0f;
	const int      PCM_SAMPLE_MAX = 32767;
	const int      PCM_SAMPLE_MIN = -32768;

	float sample_rate_f = ( float )sampleRate;
	float sample_count_f = ( float )sampleCount;
	int   sample_idx;

	for( sample_idx = 0; sample_idx < sampleCount; sample_idx++ )
	{
		float pos_f = ( float )sample_idx;
		float progress = pos_f / sample_count_f;

		float accel = BASE_ACCEL + ( progress * ACCEL_SPAN );
		float mod = FastSin( ( pos_f / LFO_DIVISOR ) * accel );
		float pulse_freq = ( mod * LFO_DEPTH_HZ ) + ( BASE_CARRIER_HZ * accel );
		float pulse = TriangleWave( pos_f, pulse_freq, ( sample_rate_f * TRI_SR_MULTIPLIER ) + ( mod * sample_rate_f ) ) * PULSE_MIX_GAIN;

		uint32_t bt = ( uint32_t )( ( ( uint64_t )sample_idx * BYTEBEAT_CLOCK_HZ ) / ( uint64_t )sampleRate );
		uint8_t  bb = ( uint8_t )(
			( bt | ( bt % 253 ) | ( bt % 257 ) )
			+ ( bt & ( bt >> 8 ) )
			+ ( bt * ( 60 & ( bt >> 10 ) ) )
			+ ( ( bt % ( ( ( bt >> 8 ) | ( bt >> 15 ) ) + 1 ) ) ^ ( bt >> 1 ) )
			);
		float bb_float = ( ( ( float )bb / PCM_BYTE_MIDPOINT ) - 1.0f ) * BYTEBEAT_MIX_GAIN;

		int mixed = ( int )samples[ sample_idx ] + ( int )( ( pulse + bb_float ) * OUTPUT_SCALE );
		if( mixed > PCM_SAMPLE_MAX ) mixed = PCM_SAMPLE_MAX;
		if( mixed < PCM_SAMPLE_MIN ) mixed = PCM_SAMPLE_MIN;

		samples[ sample_idx ] = ( short )mixed;
	}
}

const AUDIO_SEQUENCE AudioSequence[ ] = {
	{ 44100, 44100 * 30, AudioSequence1, NULL,                    AudioDsp_DriveEcho },
	{ 8000,  8000 * 30,  AudioSequence2, NULL,                    AudioDsp_DriveEcho },
	{ 44100, 44100 * 30, AudioSequence3, NULL,                    AudioDsp_BreakcoreGlitch },
	{ 8000,  8000 * 30,  AudioSequence4, NULL,                    AudioDsp_DriveEcho },
	{ 44100, 44100 * 30, AudioSequence5, AudioPre_SubDrone,       AudioDsp_DriveEcho },
	{ 44100, 44100 * 30, AudioSequence6, AudioPre_HeartbeatPulse, AudioDsp_BreakcoreGlitch },
	{ 8000,  8000 * 30,  AudioSequence7, NULL,                    AudioDsp_DriveEcho },
	{ 8000,  8000 * 30,  AudioSequence8, NULL,                    AudioDsp_DriveEcho },
	{ 44100, 44100 * 30, AudioSequence9, AudioPre_SubDrone,       AudioDsp_DriveEcho }
};

const int AUDIO_LENGTH = ( int )( sizeof( AudioSequence ) / sizeof( AudioSequence[ 0 ] ) );

void ExecuteAudio( AUDIO_SEQUENCE seq )
{
	const WORD  PCM_CHANNELS = 1;
	const WORD  PCM_BITS_PER_SAMPLE = 16;
	const DWORD MS_PER_SECOND = 1000;
	const DWORD POLL_INTERVAL_MS = 1;

	short *samples;
	WAVEFORMATEX wave_format;
	WAVEHDR      wave_hdr;
	HWAVEOUT     wave_out;
	DWORD        duration_ms;

	if( ( seq.sequence == NULL ) || ( seq.sampleCount <= 0 ) || ( seq.sampleRate <= 0 ) )
	{
		return;
	}

	samples = ( short * )calloc( ( size_t )seq.sampleCount, sizeof( short ) );
	if( samples == NULL )
	{
		return;
	}

	memset( &wave_format, 0, sizeof( wave_format ) );
	wave_format.wFormatTag = WAVE_FORMAT_PCM;
	wave_format.nChannels = PCM_CHANNELS;
	wave_format.nSamplesPerSec = ( DWORD )seq.sampleRate;
	wave_format.wBitsPerSample = PCM_BITS_PER_SAMPLE;
	wave_format.nBlockAlign = ( wave_format.nChannels * wave_format.wBitsPerSample ) / 8;
	wave_format.nAvgBytesPerSec = wave_format.nSamplesPerSec * wave_format.nBlockAlign;

	memset( &wave_hdr, 0, sizeof( wave_hdr ) );
	wave_hdr.lpData = ( LPSTR )samples;
	wave_hdr.dwBufferLength = ( DWORD )( ( size_t )seq.sampleCount * sizeof( short ) );

	wave_out = NULL;
	if( waveOutOpen( &wave_out, WAVE_MAPPER, &wave_format, 0, 0, CALLBACK_NULL ) != MMSYSERR_NOERROR )
	{
		free( samples );
		return;
	}

	if( seq.preOp != NULL )
	{
		seq.preOp( seq.sampleRate, seq.sampleCount, samples );
	}

	seq.sequence( seq.sampleRate, seq.sampleCount, samples );

	if( seq.postOp != NULL )
	{
		seq.postOp( seq.sampleRate, seq.sampleCount, samples );
	}

	waveOutPrepareHeader( wave_out, &wave_hdr, sizeof( wave_hdr ) );
	waveOutWrite( wave_out, &wave_hdr, sizeof( wave_hdr ) );

	duration_ms = ( DWORD )( ( ( uint64_t )seq.sampleCount * MS_PER_SECOND ) / ( uint64_t )seq.sampleRate );
	Sleep( duration_ms );

	while( ( wave_hdr.dwFlags & WHDR_DONE ) == 0 )
	{
		Sleep( POLL_INTERVAL_MS );
	}

	waveOutReset( wave_out );
	waveOutUnprepareHeader( wave_out, &wave_hdr, sizeof( wave_hdr ) );
	waveOutClose( wave_out );
	free( samples );
}

void AudioPayloadThread( void )
{
	int idx;

	for( idx = 0; idx < AUDIO_LENGTH; idx++ )
	{
		ExecuteAudio( AudioSequence[ idx ] );
	}
}
#pragma endregion
