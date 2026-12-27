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

//--------------------------------------------------------------------------
//--------------------------------------------------------------------------
bool NRF24L01_App_Init( NRF24L01_App_t* ptrApp, NRF24L01_Handler_t* ptrDrv, const NRF24L01_AppConfig_t* ptrConfig )
{
  bool retval = false;

  if( ptrApp != NULL && ptrDrv != NULL && ptrConfig != NULL && ptrConfig->Channel <= 125u && ptrConfig->PowerLevel <= 3u )
  {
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

    retval = NRF24L01_App_SetMode(ptrApp, ptrConfig->Mode);
  }
  return retval;
}

//--------------------------------------------------------------------------
//--------------------------------------------------------------------------
bool NRF24L01_App_SetMode( NRF24L01_App_t* ptrApp, NRF24L01_AppMode_e mode )
{
  NRF24L01_Handler_t* drv = ptrApp->ptrDrv;
  const NRF24L01_AppConfig_t* cfg = &ptrApp->Config;
  uint8_t value;
  bool retval = false;

  // Standby while configuring
  NRF24L01_WriteCE(drv, GPIO_PIN_RESET);
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_CONFIG, 0u);

  // Pipe 0 is used for both directions; with auto ack the TX side needs the address on pipe 0 too
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_EN_AA, cfg->AutoAck ? 0x01u : 0x00u);
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_EN_RXADDR, 0x01u);
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_SETUP_AW, 0x03u);
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_SETUP_RETR, cfg->AutoAck ? (SETUP_RETR_ARD_1000US | SETUP_RETR_ARC_15) : 0u);
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_RF_CH, cfg->Channel);

  value = (uint8_t)(cfg->PowerLevel << 1u);
  if( cfg->DataRate == NRF24L01_APP_RATE_250K )     
  { 
    value |= RF_SETUP_DR_LOW; 
  }
  else 
  if( cfg->DataRate == NRF24L01_APP_RATE_2M )
  { 
    value |= RF_SETUP_DR_HIGH; 
  }
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_RF_SETUP, value);

  WriteAddress(drv, NRF24L01_REG_TX_ADDR, cfg->Address);
  WriteAddress(drv, NRF24L01_REG_RX_ADDR_P0, cfg->Address);
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_RX_PW_P0, RF_NRF_FRAME_SIZE);
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_DYNPD, 0u);
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_FEATURE, 0u);

  NRF24L01_FlushTx(drv);
  NRF24L01_FlushRx(drv);
  NRF24L01_ClearIRQFlags(drv);

  value = CONFIG_EN_CRC | CONFIG_CRCO | NRF24L01_CONFIG_PWR_UP;
  if( mode == NRF24L01_APP_MODE_RX )
  {
    value |= NRF24L01_CONFIG_PRIM_RX;
  }
  NRF24L01_WriteRegister1Byte(drv, NRF24L01_REG_CONFIG, value);
  HAL_Delay(5u);   // Power down -> standby-I startup time (max 4.5ms)

  // Read back to verify that the chip is present and configured
  if( NRF24L01_ReadRegister1Byte(drv, NRF24L01_REG_CONFIG) == value )
  {
    ptrApp->Config.Mode = mode;
    // CE high: RX mode listens, TX mode transmits as soon as the TX FIFO holds data
    NRF24L01_WriteCE(drv, GPIO_PIN_SET);
    retval = true;
  }
  return retval;
}