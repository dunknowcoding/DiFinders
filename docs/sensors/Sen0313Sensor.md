# DFRobot SEN0313 A01NYUB

Use the SEN0313 sketch type for the [DFRobot UART module](https://wiki.dfrobot.com/sen0313/).
A01NYUB remains a generic compatibility alias. The opt-in profile checks
280–7500 mm for flat targets. Its 350 ms default timeout covers the
[documented processed response](https://wiki.dfrobot.com/sen0313/docs/20019)
of 150–300 ms. This profile does not change the SEN0311 or DYP aliases.

Supply rating is 3.3–5 V. Use a 3.3 V supply for a 3.3 V host, share ground
and check the TX level before connecting it to host RX. The module's RX
is a mode input. Leave it floating for processed output or hold it low
for real-time output. Do not drive it with the host UART TX. Use 9600 8N1.
The four bytes are FF, distance high, distance low and the low byte of
the sum of the preceding bytes.

Open A01NYUB_BasicRead. The dedicated ports below leave the ST-LINK
monitor independent. Pins are from the [STM32duino 3.1.0 variants](https://github.com/stm32duino/Arduino_Core_STM32/tree/3.1.0/variants)
and PeripheralPins.c. The TX pin is reserved by the constructor.

| Nucleo | Module TX to MCU RX | MCU TX left disconnected | Peripheral |
|---|---|---|---|
| F303RE, G071RB, F446RE | D2 PA10 | D8 PA9 | USART1 |
| F767ZI | D0 PG9 | D1 PG14 | USART6 |

Check the actual carrier marking, response interval and logic level on a
bench. Compare 0.28 m and 7.5 m targets, a blind-zone target and a missing
echo. A parser test cannot establish acoustic performance.

### Recovery after an interruption

Check `read().valid()` before using the distance. Starting with 0.2.1,
the shared A02YYUW parser expires partial frames after more than 350 ms
between consumed bytes, or the configured timeout if longer. A short
poll can still leave a partial frame for the next call. For a known
disconnect, use `flushRx()` to discard pending bytes before reconnecting
or call `begin(newStream)` when replacing a stream. The parser cannot
date bytes already buffered by the UART or interrupt a blocking Stream
implementation. A zero timeout still requests an indefinite wait.
