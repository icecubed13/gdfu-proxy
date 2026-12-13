#if defined(PROXY_RADIO_LR1110)
#include "lr1110_backend.h"
#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>
#include <algorithm>
namespace {
SX1262Config cfg{};
SPIClass radioSpi(FSPI);
Module module(39, 42, 45, 41, radioSpi, SPISettings(2000000, MSBFIRST, SPI_MODE0));
LR1110 radio(&module);
bool ready = false;
const uint32_t rfPins[Module::RFSWITCH_MAX_PINS] = {RADIOLIB_LR11X0_DIO5, RADIOLIB_LR11X0_DIO6, RADIOLIB_NC, RADIOLIB_NC, RADIOLIB_NC};
const Module::RfSwitchMode_t rfTable[] = {
 {LR11x0::MODE_STBY,{LOW,LOW}}, {LR11x0::MODE_RX,{HIGH,LOW}},
 {LR11x0::MODE_TX,{HIGH,HIGH}}, {LR11x0::MODE_TX_HP,{LOW,HIGH}},
 {LR11x0::MODE_TX_HF,{LOW,LOW}}, {LR11x0::MODE_GNSS,{LOW,LOW}},
 {LR11x0::MODE_WIFI,{LOW,LOW}}, END_OF_MODE_TABLE
};
int status(int16_t s) {
 if (s == RADIOLIB_ERR_NONE) return SX1262_OK;
 if (s == RADIOLIB_ERR_CRC_MISMATCH) return SX1262_ERR_CRC;
 Serial.printf("[LR1110] RadioLib error %d\n", int(s));
 return SX1262_ERR_SPI;
}
}
void lr1110_set_config(const SX1262Config &c) { cfg=c; }
int lr1110_init() {
 ready=false;
 if(cfg.frequency_hz != 915000000u) return SX1262_ERR_PARAM;
 pinMode(16,OUTPUT); digitalWrite(16,HIGH);
 pinMode(48,OUTPUT); digitalWrite(48,HIGH);
 pinMode(17,OUTPUT); digitalWrite(17,HIGH);
 pinMode(18,OUTPUT); digitalWrite(18,LOW); delay(20);
 radioSpi.begin(cfg.pins.sck,cfg.pins.miso,cfg.pins.mosi,cfg.pins.cs);
 int16_t s=radio.beginGFSK(915.0f,80.0f,28.0f,187.2f,cfg.tx_power_dbm,32,3.3f);
 if(s!=RADIOLIB_ERR_NONE) return status(s);
 radio.setRfSwitchTable(rfPins,rfTable);
 uint8_t sync[]={0x13,0x37};
 if((s=radio.setSyncWord(sync,2)) || (s=radio.setDataShaping(RADIOLIB_SHAPING_0_5)) ||
    (s=radio.variablePacketLengthMode(255)) || (s=radio.setCRC(2,0x1D0F,0x1021,false)) ||
    (s=radio.setWhitening(true,0x1FF))) return status(s);
 ready=true;
 return SX1262_OK;
}
int lr1110_sleep(){ if(!ready) return SX1262_ERR_SPI; return status(radio.sleep()); }
int lr1110_send_start(const uint8_t *buf,size_t len){
 if(!ready || !buf || !len || len>255) return SX1262_ERR_PARAM;
 int16_t s=radio.standby(); if(s) return status(s);
 return status(radio.startTransmit(buf,len));
}
int lr1110_send_poll(){
 if(!ready) return SX1262_ERR_SPI;
 uint32_t irq=radio.getIrqStatus();
 if(irq & RADIOLIB_LR11X0_IRQ_TX_DONE) return status(radio.finishTransmit());
 if(irq & RADIOLIB_LR11X0_IRQ_TIMEOUT){radio.finishTransmit(); return SX1262_ERR_TIMEOUT;}
 return SX1262_ERR_BUSY;
}
int lr1110_start_receive(){
 if(!ready) return SX1262_ERR_SPI;
 int16_t s=radio.standby(); if(s) return status(s);
 s=radio.variablePacketLengthMode(255); if(s) return status(s);
 return status(radio.startReceive());
}
int lr1110_poll_irq(uint16_t *irq){
 if(!ready || !irq) return SX1262_ERR_PARAM;
 uint32_t raw=radio.getIrqStatus();
 *irq=0;
 if(raw & RADIOLIB_LR11X0_IRQ_RX_DONE) *irq|=2;
 if(raw & RADIOLIB_LR11X0_IRQ_CRC_ERR) *irq|=0x40;
 if(raw & RADIOLIB_LR11X0_IRQ_TIMEOUT) *irq|=0x200;
 return SX1262_OK;
}
int lr1110_read_received(uint8_t *buf,size_t cap,size_t *out_len,int8_t *out_rssi){
 if(!ready || !buf || !out_len || !out_rssi) return SX1262_ERR_PARAM;
 *out_len=0;
 uint32_t irq=radio.getIrqStatus();
 if(irq & RADIOLIB_LR11X0_IRQ_CRC_ERR){radio.finishReceive();return SX1262_ERR_CRC;}
 if(!(irq & RADIOLIB_LR11X0_IRQ_RX_DONE)){radio.finishReceive();return SX1262_ERR_TIMEOUT;}
 size_t len=radio.getPacketLength();
 if(!len || len>cap){radio.finishReceive();return SX1262_ERR_PARAM;}
 float rssi=radio.getRSSI();
 int16_t s=radio.readData(buf,len);
 radio.finishReceive();
 if(s) return status(s);
 *out_len=len; *out_rssi=static_cast<int8_t>(std::max(-127.0f,std::min(0.0f,rssi)));
 return SX1262_OK;
}
#endif
