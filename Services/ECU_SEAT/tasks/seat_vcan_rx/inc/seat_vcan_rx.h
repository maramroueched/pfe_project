/**
  ******************************************************************************
  * @file    : seat_vcan_rx.h
  * @brief   : SEAT Virtual CAN Rx Task — reception via DataBus
  ******************************************************************************
  */
 
#ifndef SEAT_VCAN_RX_H
#define SEAT_VCAN_RX_H
 
#include "cmsis_os2.h"
 
osStatus_t   seat_vcan_rx_init(void);
osStatus_t   seat_vcan_rx_start(void);
osStatus_t   seat_vcan_rx_stop(void);
void         seat_vcan_rx_task(void *argument);
 
#endif /* SEAT_VCAN_RX_H */
