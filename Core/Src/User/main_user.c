#include "User/main_user.h"

static uint8_t photograph[64][128];

static SemaphoreHandle_t shutterButtonSemaphore;
static SemaphoreHandle_t photographSemaphore;
static SemaphoreHandle_t photographMutex;

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	if ( pin == CAM_VSYNC_Pin )
	{
		CameraVSYNCISR( &xHigherPriorityTaskWoken );
	}
	else if ( pin == SHUTTER_Pin && shutterButtonSemaphore != NULL )
	{
		xSemaphoreGiveFromISR( shutterButtonSemaphore, &xHigherPriorityTaskWoken );
	}

	portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

static void CaptureTask( void *arg )
{
	while ( CameraInit() != 0 )
	{
		vTaskDelay( pdMS_TO_TICKS(2000) );
	}

	while ( 1 )
	{
		xSemaphoreTake( shutterButtonSemaphore, portMAX_DELAY );

		vTaskDelay( pdMS_TO_TICKS( 20 ) );
		if ( HAL_GPIO_ReadPin( SHUTTER_GPIO_Port, SHUTTER_Pin ) == GPIO_PIN_SET ) continue;

		xSemaphoreTake( photographMutex, portMAX_DELAY );
		int ret = CameraCapture( photograph );
		xSemaphoreGive( photographMutex );

		if ( ret == 0 ) xSemaphoreGive( photographSemaphore );

		xSemaphoreTake( shutterButtonSemaphore, 0 );
	}
}

static void DisplayTask( void *arg )
{
	ScreenInit();

	while ( 1 )
	{
		xSemaphoreTake( photographSemaphore, portMAX_DELAY );

		xSemaphoreTake( photographMutex, portMAX_DELAY );
		ProcessPhotograph( photograph );
		xSemaphoreGive( photographMutex );

		ScreenDisplay( processedPhotograph );
	}
}

void main_user(){

	// configure input clock on camera
	GPIO_InitTypeDef xclk = {
			.Pin = CAM_XCLK_Pin,
			.Mode = GPIO_MODE_AF_PP,
			.Pull = GPIO_NOPULL,
	        .Speed = GPIO_SPEED_FREQ_MEDIUM,
			.Alternate = GPIO_AF0_MCO };
	HAL_GPIO_Init(CAM_XCLK_GPIO_Port, &xclk);

	util_init();

	shutterButtonSemaphore = xSemaphoreCreateBinary();
	photographSemaphore = xSemaphoreCreateBinary();
	photographMutex = xSemaphoreCreateMutex();

	xTaskCreate( CaptureTask, "capture", configMINIMAL_STACK_SIZE + 128, NULL, tskIDLE_PRIORITY + 2, NULL);
	xTaskCreate( DisplayTask, "display", configMINIMAL_STACK_SIZE + 128, NULL, tskIDLE_PRIORITY + 1, NULL);

	vTaskStartScheduler();

	while(1);
}
