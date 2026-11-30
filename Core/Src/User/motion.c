#include "User/motion.h"

static uint8_t frameA[8][128];
static uint8_t frameB[8][128];
static uint8_t ( *curr )[128] = frameA;
static uint8_t ( *prev )[128] = frameB;
static int prevStored;

static int CountOnes( uint8_t frame[8][128] )
{
	int count = 0;

	for ( int p = 0; p < 8; p++ )
	{
		for ( int x = 0; x < 128; x++ )
		{
			for ( int bit = 0; bit < 8; bit++ )
			{
				if ( frame[p][x] & ( 1 << bit ) ) count++;
			}
		}
	}
	return count;
}

static int PercentChange( int currCount, int prevCount )
{
	if ( prevCount == 0 )
	{
		return currCount == 0 ? 0 : 100;
	}
	return abs( currCount - prevCount ) * 100 / prevCount;
}

void MotionReset( void )
{
	prevStored = 0;
}

int MotionDetect( const uint8_t frame[8][128] )
{
	int motion = 0;

	memcpy( curr, frame, sizeof frameA );

	if ( prevStored )
	{
		int currOnes = CountOnes( curr );
		int prevOnes = CountOnes( prev );
		int currZeros = 64 * 128 - currOnes;
		int prevZeros = 64 * 128 - prevOnes;

		int onesChange = PercentChange( currOnes, prevOnes );
		int zerosChange = PercentChange( currZeros, prevZeros );

		motion = ( onesChange + zerosChange ) / 2 >= MOTION_THRESHOLD;
	}

	uint8_t ( *temp )[128] = prev;
	prev = curr;
	curr = temp;
	prevStored = 1;

	return motion;
}
