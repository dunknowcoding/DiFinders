# Gravity URM09 I2C (DFRobot SEN0304)

Identify the [SEN0304 I2C carrier](https://wiki.dfrobot.com/sen0304/) and
its V1.0 or V3.0 marking before use. The four labels are VCC, GND, C
(SCL) and D (SDA). Supply rating is 3.3–5.5 V. Use 3.3 V supply and
pull-ups on 3.3 V controllers. The analog and trigger/echo URM09 variants
use different interfaces.

Open URM09_BasicRead. Start Wire before calling begin(). Select
`URM09::Revision::V1` or `URM09::Revision::V3` explicitly. Do not use the
part name or the I2C address to infer a revision. Both [register
tables](https://wiki.dfrobot.com/sen0304/docs/19741) list 0x01 for product
ID and 0x10 for version. Check the board marking or supplier documentation.

The default 7-bit address is 0x11. To select another bus or an address
already programmed on the sensor, use `sonar.begin(revision, Wire, address)`.
The driver checks product ID before writing register 0x07. It selects
passive mode with a 500 cm range on V1 and leaves the V3 range bits clear
because V3 removed that setting. It does not change the address.

Each read triggers once, waits 100 ms as in the [manufacturer's example](https://wiki.dfrobot.com/sen0304/docs/19743),
then reads the big-endian centimetre value at 0x03. Only consume distanceMm
when valid() returns true. The supported interval is 20–5000 mm in 10 mm
steps. rawValue retains the centimetre count. A failed transfer returns
Error. Before a successful begin(), read() returns NotReady.

Bench validation is pending on each revision. Check the logic levels,
address and command sequence with an analyzer, then compare flat targets
at several known distances and verify missing echoes and unplug recovery.
