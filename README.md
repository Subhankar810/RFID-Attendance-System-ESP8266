# RFID Based Attendance System using ESP8266

##  Project Overview
This project implements a contactless attendance system using an ESP8266 (NodeMCU) and RC522 RFID reader. The system scans 13.56 MHz RFID cards and reads unique card IDs for automated attendance tracking.

##  Components Used
- ESP8266 NodeMCU
- RC522 RFID Reader (13.56 MHz)
- RFID Cards
- Jumper Wires
- Breadboard

##  Pin Connections
| RC522 | ESP8266 |
|-----|---------|
| SDA | D4 |
| SCK | D5 |
| MOSI | D7 |
| MISO | D6 |
| RST | D3 |
| VCC | 3.3V |
| GND | GND |

##  Working
- ESP8266 initializes SPI communication
- RC522 scans RFID card
- UID is displayed on Serial Monitor
- System enables automated attendance recording

##  Applications
- Student attendance system
- Office employee attendance
- Access control systems

## Skills Gained
- ESP8266 programming
- RFID interfacing
- SPI communication
- Embedded C
- IoT fundamentals
