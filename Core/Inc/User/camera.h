#ifndef CAMERA_H
#define CAMERA_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "main.h"
#include "semphr.h"
#include "task.h"

#define LINE_BYTES 320
#define CAMERA_ADDRESS	( 0x21 << 1 )
#define XCROP			16
#define YCROP			28
#define TIMEOUT			2000000

extern I2C_HandleTypeDef hi2c2;

int CameraInit( void );
int CameraCapture( uint8_t photo[64][128] );
void CameraVSYNCISR( BaseType_t *xHigherPriorityTaskWoken );

#endif
