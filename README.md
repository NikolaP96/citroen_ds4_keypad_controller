# Citroën DS4 OEM Infotainment Keypad Retrofit

An Arduino-based retrofit that makes the original Citroën DS5 infotainment keypad work in a 2012 Citroën DS4. The project reuses the factory-fit location in the DS4 centre console and translates keypad operations into CAN messages understood by the existing infotainment system.
Pictures of PCB, connectors and actual design available in /pictures

> **Status:** Working implementation installed and tested in the vehicle. This is an independent retrofit, not an official Citroën modification.

## Background and objective

The 2012 Citroën DS4 has a small storage/ashtray compartment behind the gear selector. In some equipment versions, the contemporary Citroën DS5 has an infotainment keypad in the corresponding location. The DS5 keypad physically fits the DS4 location, providing an OEM-style installation.

On the DS5, the keypad communicates with the infotainment control unit (FMUX) over LIN. The corresponding connector is present in the DS4, but the required LIN connection is not populated. The goal was therefore to retain the original DS5 keypad and factory appearance while providing an alternative communication path to the DS4 infotainment system.

The engine specification is not relevant to this retrofit.

## Solution overview

An Arduino Nano (ATmega328P) reads the individual keypad switches and rotary encoder. An MCP2515 CAN controller connects the Arduino to the vehicle CAN network.

Instead of implementing the DS5 keypad's original LIN interface, the Arduino generates the relevant FMUX CAN message when a keypad event occurs. The infotainment system responds to the observed change in the corresponding message bit.

The original infotainment unit and its firmware remain unchanged.

## Hardware

| Component | Description |
|---|---|
| Vehicle | Citroën DS4, 2012 |
| Donor component | Original Citroën DS5 infotainment keypad |
| Microcontroller | Arduino Nano (ATmega328P) |
| CAN interface | MCP2515 module, 8 MHz oscillator |
| Keypad inputs | Individual active-LOW switch signals from the keypad PCB |
| Encoder input | Two-channel rotary encoder |
| Wiring | Soldered wires; no custom PCB |

The keypad PCB is wired to Arduino inputs. The Arduino and MCP2515 electronics are integrated into the keypad housing. Vehicle power and CAN connections are taken from the connector behind the infotainment control panel.

## CAN investigation

CAN traffic was monitored with **CANhacker**. By observing the network while operating the original infotainment controls, the relevant FMUX message and the payload bits associated with individual controls were identified. The public [PSA CAN documentation](https://autowp.github.io/) was also used as a reference; message 0x122 is identified there as an FMUX-originated message.
This CAN message is transmitted on CAN-INFO network. High and low CAN lines for this CAN network can be found on a 12 pin blue connector located behind infotainment buttons on actual FMUX ECU.
CAN-INFO high -> pin 7
CAN-INFO low -> pin 8

### CAN parameters

| Parameter | Value |
|---|---|
| CAN identifier | 0x122 |
| Bitrate | 125 kbit/s |
| MCP2515 oscillator | 8 MHz |
| Payload length | 8 bytes |
| Periodic FMUX message interval | Approximately 200 ms |
| Arduino transmission strategy | Event-triggered |

### Button event generation

The FMUX periodically transmits message 0x122. For the button signals investigated, the infotainment system responds to a transition of the relevant payload bit from 0 to 1.

When a keypad button is pressed, the Arduino transmits a frame with the corresponding bit set. The next periodic FMUX frame returns that bit to its normal 0 state. The observed sequence is therefore:

```text
FMUX:     button bit = 0
FMUX:     button bit = 0
Arduino:  button bit = 1   <- keypad event
FMUX:     button bit = 0
```

This is an event-based transmission approach: the Arduino sends a frame in response to a keypad event rather than continuously transmitting button states.

### Preserving the two infotainment encoder values

The same FMUX message also contains two bytes representing the values of the infotainment's original rotary encoders:

- Volume control
- Navigation map zoom

Each encoder step changes its corresponding byte by one: clockwise/right increments the value, while counter-clockwise/left decrements it.

When constructing a keypad-event frame, the Arduino copies the latest received values for these two bytes into the outgoing payload (bytes 6 and 7). This is important because the Arduino transmits the same CAN identifier and message structure. Preserving the current values avoids introducing an unintended volume or map-zoom change when sending an unrelated keypad event.

## Firmware

The firmware is written for the Arduino Nano / ATmega328P and uses:

- Arduino SPI library
- MCP2515 CAN library
- TaskScheduler
- AVR watchdog timer (avr/wdt.h)

The implementation reads active-LOW keypad inputs using internal pull-ups, detects rotary encoder activity using an interrupt on the ENC_RIGHT falling edge, receives the FMUX message to keep the two encoder values current, and sends the corresponding CAN frame when a keypad event is detected.

### Arduino Nano pin assignment

| Keypad signal | Arduino pin |
|---|---:|
| UP | A5 |
| TRAFFIC | A4 |
| SETUP | A3 |
| ESC | A2 |
| OK | A1 |
| DOWN | A0 |
| MEDIA | D9 |
| NAV | D8 |
| PHONE | D7 |
| RADIO | D6 |
| LEFT | D5 |
| RIGHT | D4 |
| Encoder LEFT | D3 |
| Encoder RIGHT | D2 |
| GREEN | D1 |
| RED | D0 |
| MCP2515 chip select (CS) | D10 |

All keypad switch inputs are configured with INPUT_PULLUP, consistent with the active-LOW signals from the keypad PCB.

## Development process

1. Identified that the DS5 keypad physically fits the unused DS4 centre-console compartment.
2. Investigated the original DS5 LIN connection and confirmed that the corresponding DS4 connector lacks the required LIN line.
3. Connected the keypad's individual active-LOW switch signals to Arduino Nano inputs.
4. Connected an MCP2515 module to the vehicle CAN network.
5. Monitored CAN traffic with CANhacker while pressing the original infotainment controls.
6. Identified the relevant FMUX message and correlated payload-bit changes with individual controls.
7. Implemented event-triggered CAN frame transmission and preservation of the two encoder-value bytes.
8. Soldered the wiring, integrated the electronics into the keypad housing and installed the keypad in the DS4.
9. Verified the resulting functionality in the vehicle.

## Repository contents

The firmware and supporting project documentation are maintained in this repository. Photographs, CANhacker captures and further wiring documentation can be added as project material is organized.

## Disclaimer

This is an independent vehicle retrofit and reverse-engineering project. It is not affiliated with or endorsed by Citroën. CAN networks are vehicle-specific; do not assume that the message identifiers, payload interpretation or timing described here apply to other vehicles or configurations. Test changes carefully and avoid transmitting experimental frames on a vehicle network without understanding their effects.
