#ifndef MOTION_H
#define MOTION_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MOTION_THRESHOLD 1

void MotionReset( void );
int MotionDetect( const uint8_t frame[8][128] );

#endif
