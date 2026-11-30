#include "User/screen.h"

static void ScreenWrite( uint8_t ctrl, const uint8_t *data, uint16_t len )
{
	vTaskSuspendAll();
	HAL_I2C_Mem_Write(&hi2c1, OLED_ADDR, ctrl, I2C_MEMADD_SIZE_8BIT, (uint8_t *)data, len, 100);
	xTaskResumeAll();
}

void ScreenInit( void )
{
	static const uint8_t blank[8][128] = { 0 };
	static const uint8_t display_on = 0xAF;

	vTaskDelay(pdMS_TO_TICKS(100));
	ScreenWrite(0x00, Adafruit128x64init, sizeof Adafruit128x64init);
	ScreenDisplay(blank);
	ScreenWrite(0x00, &display_on, 1);
}

void ScreenDisplay( const uint8_t arr[8][128] )
{
	for (uint8_t p = 0; p < 8; p++) {
		const uint8_t pos[3] = { 0xB0 | p, COL_OFFSET & 0x0F, 0x10 | (COL_OFFSET >> 4) };
		ScreenWrite(0x00, pos, 3);
		ScreenWrite(0x40, arr[p], 128);
	}
}
