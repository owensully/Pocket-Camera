#include "User/processing.h"

uint8_t processedPhotograph[8][128];

static void SetPixel( int x, int y )
{
	if ( x >= 0 &&
		 x < 128 &&
		 y >= 0 &&
		 y < 64 )
	{
		processedPhotograph[y / 8][x] |= 1 << ( y % 8 );
	}
}

void ProcessPhotograph( uint8_t photograph[64][128] )
{
	static uint16_t hist[256];
	static uint8_t  lut[256];
	static int16_t  err[2][130];
	const int clip = 64 * 128 * 2 / 100;
	int lo, hi, sum;

	/*
	Apply contrast stretching algorithm to spread values between 0-255.
	*/
	memset( hist, 0, sizeof hist );
	for ( int y = 0; y < 64; y++ )
		for ( int x = 0; x < 128; x++ ) hist[photograph[y][x]]++;
	for ( lo = 0, sum = 0; lo < 255 && ( sum += hist[lo] ) <= clip; lo++ ) {}
	for ( hi = 255, sum = 0; hi > 0 && ( sum += hist[hi] ) <= clip; hi-- ) {}
	if ( hi <= lo ) { lo = 0; hi = 255; }
	for ( int v = 0; v < 256; v++ ) {
		int t = ( v - lo ) * 255 / ( hi - lo );
		lut[v] = t < 0 ? 0 : t > 255 ? 255 : ( uint8_t )t;
	}

	/*
	Apply Floyd-Steinberg dithering algorithm to determine binary display values.
	*/
	memset( processedPhotograph, 0, sizeof processedPhotograph );
	memset( err, 0, sizeof err );
	for ( int y = 0; y < 64; y++ ) {
		int16_t *cur = err[y % 2], *next = err[( y + 1 ) % 2];
		memset( next, 0, sizeof err[0] );
		for ( int x = 0; x < 128; x++ ) {
			int v = lut[photograph[y][x]] + cur[x + 1];
			int out = v >= 128 ? 255 : 0;
			if ( out ) SetPixel( x, y );
			int e = v - out;
			cur[x + 2]  += e * 7 / 16;
			next[x]     += e * 3 / 16;
			next[x + 1] += e * 5 / 16;
			next[x + 2] += e * 1 / 16;
		}
	}
}
