# ESP32-C3 SuperMini Hardware Notes

The project uses four ESP32-C3 SuperMini development boards: three wearable sensor nodes and one desk receiver. This page records the board-specific information required to reproduce and maintain the project without mirroring vendor files in the repository.

## References

- [Manufacturer product page](https://www.nologo.tech/product/esp32/esp32c3/esp32c3supermini/esp32C3SuperMini.html)
- [ESP32-C3 series datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-c3_datasheet_en.pdf)
- [ESP32-C3 technical reference manual](https://www.espressif.com/sites/default/files/documentation/esp32-c3_technical_reference_manual_en.pdf)

Consult the manufacturer page for the board schematic and graphical pinout. Confirm the pin labels on the physical board before wiring because third-party board revisions may differ.

## Exposed pins

| Board label | Common function shown by vendor |
| --- | --- |
| `5V` | USB/input power rail |
| `G` | Ground |
| `3.3` | Regulated 3.3 V rail |
| `GPIO0` | ADC A0 |
| `GPIO1` | ADC A1 |
| `GPIO2` | ADC A2 |
| `GPIO3` | ADC A3 |
| `GPIO4` | ADC A4 / SPI SCK |
| `GPIO5` | ADC A5 / SPI MISO |
| `GPIO6` | SPI MOSI |
| `GPIO7` | SPI SS |
| `GPIO8` | I2C SDA |
| `GPIO9` | I2C SCL / BOOT |
| `GPIO10` | General-purpose I/O |
| `GPIO20` | UART RX |
| `GPIO21` | UART TX |

These are convenient example assignments from the vendor pinout, not immutable peripheral mappings. ESP32-C3 peripheral signals can generally be routed through the GPIO matrix. Final project assignments belong in the project wiring/pin-assignment document once they are validated.

## Electrical notes

- Power external sensors from the board's `3.3` pin unless a component's datasheet explicitly requires otherwise.
- Use 3.3 V logic on GPIO pins; do not apply 5 V logic directly.
- Connect grounds between boards before connecting signal lines.
- Perform initial breadboard tests from USB power. Introduce the LiPo charging and boost circuitry only after individual modules pass their sanity checks.
- Treat strapping pins, especially `GPIO9`/BOOT, carefully so attached hardware does not prevent startup or flashing.

## Arduino setup and troubleshooting

### COM port does not appear

Put the board into download mode using either method:

1. Hold **BOOT** while powering on the board.
2. Hold **BOOT**, press **RESET**, release **RESET**, and then release **BOOT**.

The board may need to enter download mode again after reconnecting. If the port is unstable, use the operating system's device list or connection sound to confirm detection.

### Program does not run after upload

Press **RESET** once after the upload completes.

### Board appears as `JTAG/serial debug unit`

See the manufacturer's [JTAG/serial debug troubleshooting thread](https://chat.nologo.tech/d/72/3).

### Serial monitor has no output

In the Arduino IDE **Tools** menu, set **USB CDC On Boot** to **Enabled**, upload the sketch again, and open the monitor at the baud rate used by the sketch.

## Sanity-test firmware

- [BLE test](../../firmware/tests/esp32-c3-ble/esp32-c3-ble.ino)
- [Wi-Fi test](../../firmware/tests/esp32-c3-wifi/esp32-c3-wifi.ino)
