# I2S microphone

This project is a **battery-powered audio recorder** built with an **RP2040** microcontroller, an **INMP441 I2S microphone**, and an **SD card** for storage.  
It also includes a **PCF8563 real-time clock (RTC)** powered by an independent coin cell battery.

---

## 📦 Hardware
- **RP2040** (Raspberry Pi Pico) – main processor  
- **INMP441** – I²S digital microphone  
- **SD card reader** – storage for recorded audio  
- **PCF8563** – real-time clock (RTC) with coin cell backup 

---

## ⚙️ Core Functionality
The project implements the **I²S protocol** using the Raspberry Pi Pico’s **Programmable I/O (PIO)** block, defined in [`i2s_microphone.pio`](./i2s_microphone.pio).  

1. The **16 most significant bits** from each microphone sample are stored in the RX FIFO of the PIO state machine.  
2. Data is transferred to `buffer_A` or `buffer_B` via **DMA channels** (`dma_channel_A` and `dma_channel_B`).  
3. When a buffer is full, a flag (`buffer_A_full` or `buffer_B_full`) is raised to notify the processor.  
4. The processor writes the audio data to the **SD card**.  

---

## 💾 Data Storage
- Audio data is saved in **1-minute files**, named according to the **current date and time**.  
- Recording continues **until the battery voltage drops below 3.3 V**.  
- When voltage is too low, the Raspberry Pi Pico enters **sleep mode**.  

---

## 🔋 Power Management
- Battery voltage is monitored through **ADC channel 3**.  
- Once voltage falls below **3.3 V**, recording stops to protect the battery and system integrity.  

---
## Connections
![diagram](PICO.jpg)