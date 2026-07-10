#ifndef HAL_H
#define HAL_H

/*platform include*/
#include "typedefs.h"
#include "Mcu.h"
#include "Port.h"
#include "Dio.h"

void Hal_Init(void);
void Hal_DIO(void);

#endif