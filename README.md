# TM1638 Clock Display

A CH32V003 microcontroller-based clock using a TM1638 LED&KEY module for display and button input.

## Features

- **HH:MM:SS Display**: 8-digit 7-segment display showing time
- **Button Interface**: 6 buttons for time adjustment
- **Button Repeat**: Hold buttons for continuous adjustment

## Hardware Requirements

- CH32V003 microcontroller
- TM1638 LED&KEY module (8 digits, 8 buttons, 8 LEDs)

## Pin Connections

### TM1638 Module
- **CLK**: PD0
- **DIO**: PD3
- **STB**: PD2
- **SWIO**: PD1 (for programming)

## Button Mapping

| Button | Function |
|--------|----------|
| SW1 | Hours -1 |
| SW2 | Hours +1 |
| SW3 | (unused) |
| SW4 | Minutes -1 |
| SW5 | Minutes +1 |
| SW6 | (unused) |
| SW7 | Seconds -1 |
| SW8 | Seconds +1 |

## Display Format

`HH. MM. SS` with decimal points as separators and spaces between digit pairs.

## Building and Flashing

### Prerequisites
- CH32V003FUN development environment
- RISC-V GCC toolchain
- WCH-LinkE or compatible programmer

### Build and Flash
```bash
make flash
```

### Clean Build Files
```bash
make clean
```

## Memory Usage

- **Flash**: ~1.7KB
- **RAM**: 36 bytes

## Notes

The clock uses software delay loops for timekeeping, which relies on the internal RC oscillator. Accuracy is approximately ±3-5% and will drift over time. For better accuracy, consider using a hardware timer interrupt.

## License

This project is open source.

## Author

timdoug
