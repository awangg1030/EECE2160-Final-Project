# Xbox Controller — EECE 2160 Spider

This branch adds a new Linux executable, `spider_xbox`, without changing the existing FPGA bitstream, PWM addresses, servo calibration, or gait. Do not run the original spider executable at the same time. Keep a physical power cutoff accessible: disabling PWM can cause the spider to collapse. Support it before the first powered test.

## Build on the board

Use the same Linux system and working FPGA configuration you used for the RC version (the FPGA must be programmed with the matching bitstream before running motors).

```sh
git clone -b xbox-controller https://github.com/awangg1030/EECE2160-Final-Project.git XboxController
cd XboxController
make xbox
cd StupidSpider
```

If git is unavailable on the board, clone or download the branch on a computer, copy the files via SFTP to a writable board directory, then run the build there. The executable must be built for the board's Linux ARM architecture, not Windows. No additional Quartus changes are required for this branch if the current FPGA configuration works.

## Option 1: USB (recommended first)

Connect an Xbox controller using a USB **data** cable and a USB host port. Disconnect the RC receiver with power off if desired.

```sh
lsusb
sudo modprobe xpad
ls /dev/input/
sudo ./spider_xbox
```

If xpad is built into the kernel, modprobe may report that no module exists; check for the input device anyway. If no compatible input device appears, the installed kernel may not support your controller. Use Option 2 instead. The program auto-detects compatible Xbox devices. If necessary use `sudo ./spider_xbox --device /dev/input/eventN` (replace N with the correct event number).

Test mode never accesses FPGA registers. Confirm that left stick up produces positive Forward, down negative; right stick right produces positive Turn, left negative; LT and RT each range from 0 to 1; A, B/Menu, and X show the appropriate flags. The USB path assumes the standard Linux xpad button/axis mapping; do not proceed if the test disagrees.

Exit test mode with Ctrl+C, support the robot, then:
```sh
sudo ./spider_xbox --run
```

Release A and both triggers, center the sticks, then press A. The spider initializes and stands using the existing routines. If using a manually selected device, append the same --device option to --run.

## Option 2: Wireless via Windows laptop

Pair the controller with Windows using Bluetooth or Xbox Wireless, or connect it via USB. The laptop and board must have IP connectivity on a private, trusted local network. The relay protocol is not encrypted/authenticated; the server restricts clients to the specified IPv4 address. Do not expose TCP port 21600 to the internet or an untrusted network.

Find the board IPv4 address using `ip -4 addr` (or `ifconfig`), and the laptop IPv4 address on the matching interface with `ipconfig`. In a board terminal:
```sh
sudo ./spider_xbox --relay LAPTOP_IP
```
In Windows PowerShell in the downloaded branch's StupidSpider directory:
```powershell
py -3 xbox_relay.py BOARD_IP
```
Replace the placeholders with actual IP addresses. Python 3 must be installed; no pip packages needed. Verify the printed input values. Stop both programs (Ctrl+C), then restart on the board with:
```sh
sudo ./spider_xbox --run --relay LAPTOP_IP
```
Restart the Windows command. Release A and press A with centered sticks to stand. Relay sends at about 50 Hz; missing heartbeats for 300 ms or socket failures stop the program. No automatic reconnection or rearming.

## Controls

| Input | Action |
| --- | --- |
| A | Arm and stand once |
| Left stick up/down | Forward/backward |
| Right stick left/right | Turn left/right (turn takes priority) |
| X | Reset to standing pose |
| LT | Move auxiliary servo left |
| RT | Move auxiliary servo right |
| Both triggers released | Hold auxiliary servo position |
| B or Menu | Emergency software stop; disable servo PWM and exit |
| Ctrl+C | Stop and disable servo PWM |
| Sticks released | Finish current gait step and idle |

Stick dead zone is 25%. The existing gait uses fixed-size steps; this is not proportional speed control. A/B/Menu are intentionally used instead of the RC arm channel. Releasing sticks does not disable motors; a stop may drop the body, so support it. USB disconnect, relay disconnect, servo-ready timeout and normal signal shutdown stop the motors through the existing Spider destructor. A software stop is not a hardware emergency stop and cannot protect against a kernel freeze or power/control hardware failure.

## Troubleshooting

- No controller detected: try a known data cable, check USB host support and the xpad driver, or use the Windows relay.
- FPGA mapping failed: verify board setup, FPGA image, and root access.
- Relay cannot connect: verify both IPs, private network connectivity, and TCP port 21600.
- If the controller responds but the spider does not move: check the existing FPGA configuration and motor power before changing any angles.
- Do not attempt live testing on the floor until the controller-only tests and supported-robot emergency stop tests pass.

Hardware compatibility and actual motion must be verified on your board. The original RC code remains available on main and in this branch.

## Auxiliary servo (LT / RT)

LT and RT move the optional auxiliary servo in opposite directions at up to 30 degrees/second; releasing them holds the last position. Travel is initially limited to +/-60 degrees around neutral. Both equal trigger pressures cancel. Trigger control works during gait waits and in USB and Windows relay modes. The servo stops receiving PWM on normal shutdown. The relay frame has changed to six bytes, so update both the board executable and the laptop script together.

**Hardware limitation:** this branch's checked-in `hps_0.h`, Qsys system, and top-level design do not define PWM18 (only motors 0–17). The auxiliary output is deliberately disabled in that configuration; test mode still shows both triggers and walking still works. To enable an additional servo, first obtain the matching, verified FPGA design and generated header that expose PWM18 and a physical servo output, then rebuild. Never invent a register address or reuse a leg motor. Keep any beam source physically disconnected during servo tests; this program does not enable or control a beam. Verify direction and safe mechanical travel with a supported, unpowered-load test before operating.
