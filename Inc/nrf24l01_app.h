/*
 * nrf24l01_app.h
 *
 *  Created on: 2026. december 21.
 *      Author: drCsabesz
 */

#ifndef NRF24L01_APP_H_
#define NRF24L01_APP_H_

#include <stdint.h>
#include <stdbool.h>
#include "main.h"
#include "rf_nrf_tx.h"
#include "rf_nrf_rx.h"

#define NRF24L01_APP_ADDR_LEN    5u

typedef enum
{
  NRF24L01_APP_MODE_TX = 0,
  NRF24L01_APP_MODE_RX
} NRF24L01_AppMode_e;

typedef enum
{
  NRF24L01_APP_RATE_250K = 0,
  NRF24L01_APP_RATE_1M,
  NRF24L01_APP_RATE_2M
} NRF24L01_AppDataRate_e;

typedef struct
{
  NRF24L01_AppMode_e     Mode;
  uint8_t                Channel;                          // 0..125
  NRF24L01_AppDataRate_e DataRate;
  uint8_t                PowerLevel;                       // 0 (-18dBm) .. 3 (0dBm)
  bool                   AutoAck;                          // Enhanced ShockBurst auto acknowledge + retransmit
  uint8_t                Address[NRF24L01_APP_ADDR_LEN];   // Same address on both sides
  uint32_t               TxTimeoutMs;
  RF_NRF_TxDoneCb_t      TxDoneCb;                         // Optional
  RF_NRF_RxCb_t          RxCb;                             // Optional
} NRF24L01_AppConfig_t;

typedef struct
{
  NRF24L01_Handler_t*    ptrDrv;
  NRF24L01_AppConfig_t   Config;
  RF_NRF_Tx_t            Tx;
  RF_NRF_Rx_t            Rx;
} NRF24L01_App_t;

#ifdef __cplusplus
extern "C" {
#endif

// Initialise the driver and the selected mode. The handler must be filled as for NRF24L01_Init().
bool NRF24L01_App_Init( NRF24L01_App_t* ptrApp, NRF24L01_Handler_t* ptrDrv, const NRF24L01_AppConfig_t* ptrConfig );
// Reconfigure the radio for another mode
bool NRF24L01_App_SetMode( NRF24L01_App_t* ptrApp, NRF24L01_AppMode_e mode );
// Queue user data for sending (TX mode only)
RF_NRF_Result_e NRF24L01_App_Send( NRF24L01_App_t* ptrApp, const uint8_t* data, uint8_t len );
// Call periodically from the main loop or a task
void NRF24L01_App_Process( NRF24L01_App_t* ptrApp );

#ifdef __cplusplus
}
#endif

#endif /* NRF24L01_APP_H_ */