\# ESP32 dashboard node (Node 2) - Arduino



\- Board: ESP32 Dev Module, package "esp32 by Espressif Systems" (Arduino IDE).

\- Open esp32\_node.ino. can\_protocol.h here is a COPY of shared/can\_protocol.h:

&#x20; keep it identical, change it only with the agreement of all three members.

\- All switches are in app\_config.h: self-test mode, fake STM32 sender, fault to inject,

&#x20; LCD address, pins.

\- Self-test: jumper between GPIO17 (TX) and GPIO16 (RX), no bus needed.

\- Real bus: set APP\_SELFTEST\_MODE and APP\_FAKE\_STM32 to 0, SN65HVD230 transceiver, 120 ohm at each end.

\- test\_sketches/: step1 = TWAI self-test, step2 = I2C scan + LCD hello.

