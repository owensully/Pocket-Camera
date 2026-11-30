#include "User/main_user.h"

static uint8_t photograph[64][128];
static uint8_t savedPhotograph[8][128];
static volatile uint8_t photographSaved;
static volatile uint8_t viewing;
static volatile uint8_t autonomous;

static SemaphoreHandle_t shutterButtonSemaphore;
static SemaphoreHandle_t viewButtonSemaphore;
static SemaphoreHandle_t modeButtonSemaphore;
static SemaphoreHandle_t viewSemaphore;
static SemaphoreHandle_t photographSemaphore;
static SemaphoreHandle_t displaySemaphore;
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
	else if ( pin == VIEW_Pin && viewButtonSemaphore != NULL )
	{
		xSemaphoreGiveFromISR( viewButtonSemaphore, &xHigherPriorityTaskWoken );
	}
	else if ( pin == MODE_Pin && modeButtonSemaphore != NULL )
	{
		xSemaphoreGiveFromISR( modeButtonSemaphore, &xHigherPriorityTaskWoken );
	}

	portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

static void CaptureTask( void *arg )
{
	while ( CameraInit() != 0 )
	{
		vTaskDelay( pdMS_TO_TICKS(2000) );
	}

	TickType_t lastCapture = xTaskGetTickCount();

	while ( 1 )
	{
		if ( xSemaphoreTake( viewSemaphore, 0 ) == pdTRUE )
		{
			viewing = 1;
			ScreenDisplay( savedPhotograph );
			xSemaphoreTake( viewSemaphore, portMAX_DELAY );
			viewing = 0;
		}

		if ( autonomous ) vTaskDelayUntil( &lastCapture, pdMS_TO_TICKS( AUTONOMOUS_PERIOD ) );
		else lastCapture = xTaskGetTickCount();

		xSemaphoreTake( photographMutex, portMAX_DELAY );
		int ret = CameraCapture( photograph );
		xSemaphoreGive( photographMutex );

		if ( ret == 0 )
		{
			xSemaphoreGive( photographSemaphore );
			xSemaphoreTake( displaySemaphore, portMAX_DELAY );
		}
	}
}

static void ShutterTask( void *arg )
{
	while ( 1 )
	{
		xSemaphoreTake( shutterButtonSemaphore, portMAX_DELAY );

		vTaskDelay( pdMS_TO_TICKS( 10 ) );
		if ( HAL_GPIO_ReadPin( SHUTTER_GPIO_Port, SHUTTER_Pin ) == GPIO_PIN_SET ) continue;
		if ( viewing || autonomous ) continue;

		xSemaphoreTake( photographMutex, portMAX_DELAY );
		memcpy( savedPhotograph, processedPhotograph, sizeof savedPhotograph );
		photographSaved = 1;
		xSemaphoreGive( photographMutex );

		xSemaphoreTake( shutterButtonSemaphore, 0 );
	}
}

static void ViewTask( void *arg )
{
	while ( 1 )
	{
		xSemaphoreTake( viewButtonSemaphore, portMAX_DELAY );

		vTaskDelay( pdMS_TO_TICKS( 10 ) );
		if ( HAL_GPIO_ReadPin( VIEW_GPIO_Port, VIEW_Pin ) == GPIO_PIN_SET ) continue;
		if ( autonomous && !viewing ) continue;

		xSemaphoreTake( photographMutex, portMAX_DELAY );
		if ( photographSaved ) xSemaphoreGive( viewSemaphore );
		xSemaphoreGive( photographMutex );

		xSemaphoreTake( viewButtonSemaphore, 0 );
	}
}

static void ModeTask( void *arg )
{
	while ( 1 )
	{
		xSemaphoreTake( modeButtonSemaphore, portMAX_DELAY );

		vTaskDelay( pdMS_TO_TICKS( 10 ) );
		if ( HAL_GPIO_ReadPin( MODE_GPIO_Port, MODE_Pin ) == GPIO_PIN_SET ) continue;
		if ( viewing ) continue;

		xSemaphoreTake( photographMutex, portMAX_DELAY );
		autonomous = !autonomous;
		MotionReset();
		HAL_GPIO_WritePin( MOTION_LED_GPIO_Port, MOTION_LED_Pin, GPIO_PIN_RESET );
		xSemaphoreGive( photographMutex );

		xSemaphoreTake( modeButtonSemaphore, 0 );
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
		if ( autonomous )
		{
			if ( MotionDetect( processedPhotograph ) )
				HAL_GPIO_WritePin( MOTION_LED_GPIO_Port, MOTION_LED_Pin, GPIO_PIN_SET );
			else
				HAL_GPIO_WritePin( MOTION_LED_GPIO_Port, MOTION_LED_Pin, GPIO_PIN_RESET );
		}
		xSemaphoreGive( photographMutex );

		ScreenDisplay( processedPhotograph );

		xSemaphoreGive( displaySemaphore );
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
	viewButtonSemaphore = xSemaphoreCreateBinary();
	modeButtonSemaphore = xSemaphoreCreateBinary();
	viewSemaphore = xSemaphoreCreateBinary();
	photographSemaphore = xSemaphoreCreateBinary();
	displaySemaphore = xSemaphoreCreateBinary();
	photographMutex = xSemaphoreCreateMutex();

	xTaskCreate( ShutterTask, "shutter", configMINIMAL_STACK_SIZE + 128, NULL, tskIDLE_PRIORITY + 3, NULL);
	xTaskCreate( ViewTask, "view", configMINIMAL_STACK_SIZE + 128, NULL, tskIDLE_PRIORITY + 3, NULL);
	xTaskCreate( ModeTask, "mode", configMINIMAL_STACK_SIZE + 128, NULL, tskIDLE_PRIORITY + 3, NULL);
	xTaskCreate( CaptureTask, "capture", configMINIMAL_STACK_SIZE + 128, NULL, tskIDLE_PRIORITY + 2, NULL);
	xTaskCreate( DisplayTask, "display", configMINIMAL_STACK_SIZE + 128, NULL, tskIDLE_PRIORITY + 1, NULL);

	vTaskStartScheduler();

	while(1);
}
