/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App (Integration)
 * FileName: J1939_Stack.h
 * Author: Ethan_z
 * CreateDate: 2026-11-08
 * Description: Glue layer between Open-SAE-J1939 and the Manual CanIf (CAN1)
 *-----------------------------------------------------------------------------
 */

#ifndef J1939_STACK_H
#define J1939_STACK_H

#include "typedefs.h"
#include "Open_SAE_J1939.h"

/*Single J1939 instance, bound to CAN1 (FlexCAN_B, 250k). Exposed so the
application can read received data and call the library APIs directly*/
extern J1939 g_j1939;

void J1939_Stack_Init(void);
void J1939_Stack_MainFunction(void);

#endif
