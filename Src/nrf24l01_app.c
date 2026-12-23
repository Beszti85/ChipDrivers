/*
 * nrf24l01_app.h
 *
 *  Created on: 2026. december 21.
 *      Author: drCsabesz
 */

#include <string.h>
#include "main.h"
#include "nrf24l01_hal.h"
#include "nrf24l01_app.h"
#include "rf_nrf_tx.h"
#include "rf_nrf_rx.h"

#define CONFIG_EN_CRC         (uint8_t)0x08   // Enable CRC
#define CONFIG_CRCO           (uint8_t)0x04   // 2 byte CRC
#define FIFO_RX_EMPTY         (uint8_t)0x01
#define FIFO_TX_FULL          (uint8_t)0x20
#define RF_SETUP_DR_LOW       (uint8_t)0x20
#define RF_SETUP_DR_HIGH      (uint8_t)0x08
#define SETUP_RETR_ARD_1000US (uint8_t)0x30   // 1000us delay: enough for 32 byte ack payload at 250k
#define SETUP_RETR_ARC_15     (uint8_t)0x0F

static bool HalLoadPacket( void* ctx, const uint8_t* data, uint8_t len );
static RF_NRF_TxHwStatus_e HalGetTxStatus( void* ctx );
static bool HalReadPacket( void* ctx, uint8_t* data );
static uint32_t HalGetTickMs( void );
static void WriteAddress( NRF24L01_Handler_t* ptrDrv, NRF24L01_RegParam_e regId, const uint8_t* addr );

bool NRF24L01_App_Init( NRF24L01_App_t* ptrApp, NRF24L01_Handler_t* ptrDrv, const NRF24L01_AppConfig_t* ptrConfig )
{
  if( ptrApp == NULL || ptrDrv == NULL || ptrConfig == NULL || ptrConfig->Channel > 125u || ptrConfig->PowerLevel > 3u )
  {
    return false;
  }

  ptrApp->ptrDrv = ptrDrv;
  ptrApp->Config = *ptrConfig;

  RF_NRF_TxHal_t txHal =
  {
    .Ctx = ptrApp,
    .LoadPacket = HalLoadPacket,
    .GetStatus = HalGetTxStatus,
    .GetTickMs = HAL_GetTick
  };
  RF_NRF_RxHal_t rxHal =
  {
    .Ctx = ptrApp,
    .ReadPacket = HalReadPacket
  };
  RF_NRF_Tx_Init(&ptrApp->Tx, &txHal, ptrConfig->TxTimeoutMs, ptrConfig->TxDoneCb);
  RF_NRF_Rx_Init(&ptrApp->Rx, &rxHal, ptrConfig->RxCb);

  NRF24L01_Init(ptrDrv);

  return NRF24L01_App_SetMode(ptrApp, ptrConfig->Mode);
}