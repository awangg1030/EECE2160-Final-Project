"""Windows Xbox controller relay for the Spider. Python 3, no pip packages."""
import argparse
import ctypes
import socket
import time
from ctypes import wintypes

class Gamepad(ctypes.Structure):
    _fields_ = [("buttons", wintypes.WORD), ("lt", ctypes.c_ubyte),
                ("rt", ctypes.c_ubyte), ("lx", ctypes.c_short),
                ("ly", ctypes.c_short), ("rx", ctypes.c_short),
                ("ry", ctypes.c_short)]

class State(ctypes.Structure):
    _fields_ = [("packet", wintypes.DWORD), ("pad", Gamepad)]

def get_xinput():
    for dll in ("xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"):
        try:
            get = ctypes.WinDLL(dll).XInputGetState
            get.argtypes = [wintypes.DWORD, ctypes.POINTER(State)]
            get.restype = wintypes.DWORD
            return get
        except OSError:
            pass
    raise RuntimeError("Windows XInput DLL not available")

def axis(value):
    return max(0, min(200, round(100 + 100 * value / 32767)))

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("board_ip", help="DE10/DE1-SoC IPv4 address")
    parser.add_argument("--index", type=int, choices=range(4), default=0)
    args = parser.parse_args()
    get = get_xinput()
    state = State()
    if get(args.index, ctypes.byref(state)):
        raise RuntimeError("Controller not connected. Pair it in Windows first.")
    with socket.create_connection((args.board_ip, 21600), timeout=5) as sock:
        sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        sock.settimeout(0.15)
        print("Connected. Press A to arm; B/Menu or Ctrl+C to stop.")
        try:
            while True:
                if get(args.index, ctypes.byref(state)):
                    raise RuntimeError("Xbox controller disconnected")
                p = state.pad
                arm = bool(p.buttons & 0x1000)
                stop = bool(p.buttons & (0x2000 | 0x0010))
                reset = bool(p.buttons & 0x4000)
                flags = (int(arm) | (int(stop) << 1) | (int(reset) << 2)
                         | (8 if p.buttons & 0x0001 else 0)
                         | (16 if p.buttons & 0x0002 else 0))
                sock.sendall(bytes((0x59, axis(p.ly), axis(p.rx), flags, p.lt, p.rt)))
                if stop:
                    break
                time.sleep(0.02)
        finally:
            try:
                sock.sendall(bytes((0x59, 100, 100, 2, 0, 0)))
            except OSError:
                pass
    print("Relay stopped.")

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nRelay stopped.")
    except (OSError, RuntimeError) as error:
        raise SystemExit(str(error))
