/*
 * main_user.h
 *
 *  Created on: Aug 8, 2022
 *      Author: Andre Hendricks
 */

#ifndef INC_USER_MAIN_USER_H_
#define INC_USER_MAIN_USER_H_

#include <stdio.h>

#include "main.h"
#include "User/util.h"
#include "User/camera.h"
#include "User/screen.h"
#include "User/processing.h"
#include "User/motion.h"

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#define AUTONOMOUS_PERIOD 1000

void main_user();

#endif /* INC_USER_MAIN_USER_H_ */
