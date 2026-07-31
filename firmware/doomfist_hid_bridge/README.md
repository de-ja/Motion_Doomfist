# Doomfist STM32 HID Bridge

The WeAct Studio STM32H750VBT6 is the desk-side main controller. A dedicated
ESP32-C3 receives ESP-NOW packets from the wearable nodes and forwards their
motion and switch data to the STM32. The STM32 processes that data and presents
a USB mouse-and-keyboard HID device to the PC.

```text
Wearable ESP32-C3 nodes
          |
       ESP-NOW
          v
Receiver ESP32-C3 -- UART --> STM32H750 -- USB HID --> PC
```

## ESP32-C3 to STM32 UART wiring

UART uses 3.3 V logic on both boards, so no level shifter is required. UART
transmit and receive signals must be crossed, and the boards must share ground.

| Receiver ESP32-C3 | WeAct board label | STM32 signal | Direction |
| --- | --- | --- | --- |
| `GPIO5` (UART TX) | `D9` | `PD9` / `USART3_RX` | ESP32 to STM32 |
| `GPIO4` (UART RX) | `D8` | `PD8` / `USART3_TX` | STM32 to ESP32 |
| `GND` | `GND` | Ground | Shared reference |

On the WeAct silkscreen, `D8` and `D9` are abbreviated STM32 port names:

- `D8` means GPIO port D pin 8, written `PD8` in the STM32 documentation.
- `D9` means GPIO port D pin 9, written `PD9` in the STM32 documentation.
- They are not Arduino-style generic digital pin numbers 8 and 9.

The WeAct schematic exposes `PD9` and `PD8` as P1 header pins 39 and 40,
respectively. `PD8` is the USART3 transmit pin and `PD9` is the USART3 receive
pin. These pins do not conflict with the board's USB data pins, `PA11` and
`PA12`.

For a one-way first test, connect only ESP32 `GPIO5` to STM32 `D9`, plus the
shared ground. The return line is recommended for acknowledgements,
configuration, and diagnostics.

## Power

During initial testing, power each board through its own USB connector and
connect their grounds. Do not connect the boards' 3.3 V outputs together.

The receiver can later be powered from the desk unit's USB supply to obtain a
single-cable finished device, but that change must use the boards' appropriate
5 V/VIN connections and must be checked against the total USB current demand.
Do not attach two USB power sources while their 5 V rails are connected.

## UART configuration

Both endpoints must use the same baud rate and frame settings. The architecture
target is `921600 8N1`. A lower rate can be used during initial bring-up, but it
may not have enough bandwidth for all final motion streams.

The binary protocol should provide, at minimum, packet framing, payload length,
a packet type or node ID, a sequence number, sensor/button data, and a checksum
or CRC. The exact packet structure remains to be implemented.

## Onboard HID test

The current firmware enumerates as a composite USB keyboard and mouse. The
mouse interface is initialized but does not send movement yet.

The board has only one normal application button: K1 on `PC13`. BOOT0 affects
startup and NRST resets the MCU, so neither is used as an input. K1 behaves as
follows:

1. Hold K1 to hold `A`; release K1 to release `A`.
2. Hold K1 again to hold `D`; release K1 to release `D`.
3. Further presses continue alternating between `A` and `D`.

The blue onboard LED is lit while a key is held. A 25 ms software debounce
prevents a single physical press from creating several transitions.

Because HID output controls the host computer, test first in a text editor or
keyboard tester rather than in a live match. Resetting or unplugging the board
releases control if anything behaves unexpectedly.

### Build and flash

The PlatformIO environment uses the WeAct board definition, enables composite
HID, and limits the image to the STM32H750VB's real 128 KiB internal flash.

```sh
pio run
```

The default upload method is the STM32 ROM USB DFU bootloader, so no external
ST-Link is required. To enter DFU with the board powered, hold BOOT0 and NRST,
release NRST, wait about half a second, and then release BOOT0. Upload with:

```sh
pio run --target upload
```

After the upload, press NRST once without holding BOOT0 to start the HID
firmware. An external ST-Link can still be used by changing `upload_protocol`
in `platformio.ini` to `stlink`.

## Board references

- [WeAct STM32H7xx V1.2 schematic](../../vendor/WeAct/STM32H7xx%20SchDoc%20V12.pdf)
- [ESP32-C3 SuperMini hardware notes](../../docs/hardware/esp32-c3-supermini.md)
