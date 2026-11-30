#ifndef PROCESSING_H
#define PROCESSING_H

#include <stdint.h>
#include <string.h>

extern uint8_t processedPhotograph[8][128];

void ProcessPhotograph( uint8_t photograph[64][128] );

#endif
