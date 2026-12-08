# Xbox Controller — EECE 2160 Spider

This branch adds a new Linux executable, `spider_xbox`, while preserving the existing 18 leg PWM addresses, servo calibration, and gait. The optional GPIO_0 auxiliary servo requires the new FPGA source to be compiled. Do not run the original spider executable at the same time. Keep a physical power cutoff accessible: disabling PWM can cause the spider to collapse. Support it before the first powered test.

## Build on the board

Use the same Linux system and working FPGA configuration you used for the RC version (the FPGA must be programmed with the matching bitstream before running motors).

```sh
git clone -b xbox-controller https://github.com/awangg1030/EECE2160-Final-Project.git XboxController
cd XboxController
make xbox
cd StupidSpider
```

If git is unavailable on the board, clone or download the branch on a computer, copy the files via SFTP to a writable board directory, then run the build there. The executable must be built for the board's Linux ARM architecture, not Windows. The old FPGA image is sufficient for walking only. For LT/RT servo operation, follow the Quartus build instructions below.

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
| D-pad up | Increase walking speed setting by 5 percentage points |
| D-pad down | Decrease walking speed setting by 5 percentage points |
| LT | Move auxiliary servo left |
| RT | Move auxiliary servo right |
| Both triggers released | Hold auxiliary servo position |
| B or Menu | Emergency software stop; disable servo PWM and exit |
| Ctrl+C | Stop and disable servo PWM |
| Sticks released | Finish current gait step and idle |

Stick dead zone is 25%. The gait uses fixed-size steps. D-pad speed starts at 100%, bounded to 50–200%, and changes once per press. The setting now changes the actual FPGA leg-servo adjustment-speed register (1525 at 100%, 2288 at 150%, 3050 at 200%) and the post-ready gait delay (250 ms at 100%, 167 ms at 150%, 125 ms at 200%). The next step applies both together; stand-up/reset keep the original slew and delays. Joint angles and ready checks remain unchanged. Actual mechanical speed depends on servo capability and load. Increase gradually on a supported robot and stop if it becomes unstable. A/B/Menu are intentionally used instead of the RC arm channel. Releasing sticks does not disable motors; a stop may drop the body, so support it. USB disconnect, relay disconnect, servo-ready timeout and normal signal shutdown stop the motors through the existing Spider destructor. A software stop is not a hardware emergency stop and cannot protect against a kernel freeze or power/control hardware failure.

## Troubleshooting

- No controller detected: try a known data cable, check USB host support and the xpad driver, or use the Windows relay.
- FPGA mapping failed: verify board setup, FPGA image, and root access.
- Relay cannot connect: verify both IPs, private network connectivity, and TCP port 21600.
- If the controller responds but the spider does not move: check the existing FPGA configuration and motor power before changing any angles.
- Do not attempt live testing on the floor until the controller-only tests and supported-robot emergency stop tests pass.

Hardware compatibility and actual motion must be verified on your board. The original RC code remains available on main and in this branch.

## Auxiliary servo (LT / RT)

LT and RT move the optional auxiliary servo in opposite directions at up to 30 degrees/second; releasing them holds the last position. Travel is initially limited to +/-60 degrees around neutral. Both equal trigger pressures cancel. Trigger control works during gait waits and in USB and Windows relay modes. The servo stops receiving PWM on normal shutdown. The relay frame has changed to six bytes, so update both the board executable and the laptop script together.

**New FPGA source:** `soc_system.qsys` now adds PWM18 at lightweight bridge offset `0x220`, using the existing TERASIC_PWM_EX core. `DE10_NANO_SPIDER.v` routes PWM18 to `GPIO_0[0]` (JP1 pin 1), replacing the old RC input on that pin. Disconnect the RC receiver before programming or connecting the servo. The 18 leg outputs on GPIO_1 are unchanged. The original checked-in `.sof` and `.sopcinfo` are old generated artifacts; you must generate HDL and compile a new SOF. The existing `hps_0.h` can now be used to build the Xbox program because the auxiliary register address is defined by this Qsys design and guarded by a runtime system-ID check (216018). Regenerating the header is still recommended to keep the full project in sync. Keep any beam source physically disconnected; this is servo-only control.

### Quartus 18.1 build

1. Open your existing working Quartus project (the repo does not contain all QPF/QSF/IP source files). Back it up. Replace its `soc_system.qsys` and `DE10_NANO_SPIDER.v` with the branch versions, retaining the existing IP catalog and board pin constraints. In Pin Planner check GPIO_0[0] = PIN_V12, I/O standard 3.3-V LVTTL (the included aux_servo_pins.qsf is a fragment for the existing .qsf, not a replacement).
2. In Platform Designer, open `soc_system.qsys` and verify `pwm18` is connected to the lightweight HPS master, clock, reset, and exported as `pwm18_conduit_end`, with address `0x220`. Verify sysid ID 216018. Generate HDL.
3. Compile in Quartus and program the newly generated SOF, not the old checked-in one. Rebuild `make -B xbox` on the board with the updated C++ files. Header regeneration is optional for this executable; if you regenerate with the new .sopcinfo, verify `PWM18_BASE 0x220` and `SYSID_QSYS_ID 216018`. The old SOF cannot activate the auxiliary servo.
4. With the servo disconnected, use an oscilloscope to check JP1 GPIO_0[0] and ground for a 20 ms period and approximately 1.5 ms neutral pulse after arming, with LT/RT changing pulse width. Connect the servo only after confirming the signal, direction and mechanical limits.

### Three-wire servo wiring

- Signal (typically yellow/orange/white) to JP1 pin 1 / GPIO_0[0] (3.3 V PWM); verify that your servo accepts 3.3 V logic.
- Red to a separate regulated servo supply of the voltage specified by the servo (often 5 V). Never connect power to a GPIO signal pin.
- Brown/black to supply ground and board ground (JP1 pin 12 is GND). Power off before wiring. Verify the pin-1 marking on your board; never power the servo from the FPGA I/O pin.

The old generated FPGA artifacts are deliberately retained for backup. No Quartus compilation or physical verification was performed in this environment.

## Windows PowerShell relay (no Python)

Download `StupidSpider/xbox_relay.ps1` and run it from Windows PowerShell after starting the board listener: `& .\xbox_relay.ps1 -BoardIP 192.168.1.113` (use your board address). If script execution is restricted by lab policy, ask lab staff or paste the script body as an interactive block. Update both the board executable and Windows relay for D-pad support. The six-byte packet size and prior button flags are unchanged; the new bits 8 and 16 carry up/down. Old relay clients work without speed adjustment. Stop the programs before updating files. `make -B xbox` rebuilds the executable; `make test-xbox` tests the speed adjustment and auxiliary servo math. No FPGA regeneration is required for walking speed.
