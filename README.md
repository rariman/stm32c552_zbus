# STM32C552 zbus demo

A Zephyr application for the WeAct STM32C552VET6 board demonstrating message
publication with zbus. The application periodically publishes the logical
state of `sw0` on a Boolean channel. A subscriber pulses `led0` when the
published state is asserted, and a message subscriber logs asserted values.

## Requirements

- Zephyr SDK and a configured Zephyr workspace
- The `weact_stm32c552vet6` board definition available through `BOARD_ROOT`

## Build

From the workspace root, run:

```sh
west build -b weact_stm32c552vet6/stm32c552xx stm32c552_zbus \
  --build-dir stm32c552_zbus/build/weact_stm32c552vet6/stm32c552xx \
  -- -DBOARD_ROOT=zephyr_boards
```

The board devicetree must define the `led0` and `sw0` aliases used by the
application.

## Run

Flash the built application to the board with:

```sh
west flash --build-dir stm32c552_zbus/build/weact_stm32c552vet6/stm32c552xx
```

The switch state is sampled once per second. When it is asserted, the LED
subscriber pulses the LED, and the message subscriber logs the Boolean value.
