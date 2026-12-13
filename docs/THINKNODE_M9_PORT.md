# Experimental ThinkNode M9 proxy port

Base: GDFU Proxy v2026.12.1. This is a standalone proxy, not a MeshCore companion or dual boot image. Do not flash until the driver and hardware tests are complete.

## Hardware
ESP32-S3, LR1110, 16 MiB flash. Radio NSS 39, IRQ 42, RESET 45, BUSY 41, SCK 40, MOSI 47, MISO 38. Peripheral enable GPIO18 active low. LCD CS 16 and SD CS 48 must be held inactive high before SPI initialization; LCD backlight GPIO17 active low. TCXO 3.3 V. Radio DIO5/DIO6 RF switch: standby 00, RX 10, TX 11, TX_HP 01, TX_HF/GNSS/WIFI 00.

Sources:
- https://github.com/meshcore-dev/MeshCore/tree/main/variants/thinknode_m9
- https://www.elecrow.com/wiki/ThinkNode_M9_MeshCore_Communication_Terminal_with_Full_Keyboard.html

## Implementation requirements
Use a pinned RadioLib LR1110 backend. Match GDFU GFSK 80 kbps, deviation 28 kHz, RX bandwidth 187.2 kHz, 32-bit preamble, sync 13 37, BT 0.5, variable length, CRC16 and whitening. Verify CRC polynomial, initial value, whitening seed and preamble detection against SX1262 target. Default to 915 MHz for US hardware; do not enable unsupported bands without validation. Preserve asynchronous TX and RX semantics and translate LR1110 interrupt/status flags into proxy interface. Do not update LR1110 internal firmware as part of this port. Disable unrelated OLED and standby button logic until M9-specific implementation. Verify power and shared bus behavior before transmission.

## Acceptance
Host tests, PlatformIO build, flash layout inspection, full existing flash backup and verified recovery path, BLE discovery, radio initialization, passive target discovery, controlled firmware transfer to physically accessible target, successful target reboot. LCD and dual boot are separate future work.

GDFU RF is unauthenticated; use only with owned targets in a controlled environment.
