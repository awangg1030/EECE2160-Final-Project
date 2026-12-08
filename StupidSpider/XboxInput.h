#pragma once
#include <linux/input.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <cmath>
#include <chrono>
#include <stdexcept>
#include <string>
#include <iostream>
#include "Stop.h"
#include "WalkSpeed.h"

struct PadState {
    float forward = 0, turn = 0;
    float lt = 0, rt = 0;
    bool arm = false, stop = false, reset = false;
    int speedDelta = 0;
};

class Pad {
public:
    virtual ~Pad() {}
    virtual bool update(PadState& s) = 0;
};

class USBPad : public Pad {
    int fd = -1;
    input_absinfo ly{}, rx{}, lt{}, rt{};
    bool stopLatched = false;
    SpeedButtons speedButtons;
    bool hatUp = false, hatDown = false;
    bool keyUp = false, keyDown = false;
    static bool bit(const unsigned char* bits, int code) {
        return (bits[code / 8] >> (code % 8)) & 1;
    }
    static float normalized(const input_absinfo& a) {
        double half = (double(a.maximum) - a.minimum) / 2.0;
        if (half <= 0) throw std::runtime_error("Invalid controller axis range");
        double value = (a.value - (a.minimum + half)) / half;
        return value < -1 ? -1 : value > 1 ? 1 : value;
    }
    static float trigger(const input_absinfo& a) {
        double span = double(a.maximum) - a.minimum;
        if (span <= 0) throw std::runtime_error("Invalid trigger axis range");
        double value = (a.value - double(a.minimum)) / span;
        return value < 0 ? 0 : value > 1 ? 1 : value;
    }
    bool compatible(int candidate) {
        unsigned char absBits[(ABS_MAX / 8) + 1] = {};
        unsigned char keyBits[(KEY_MAX / 8) + 1] = {};
        return ioctl(candidate, EVIOCGBIT(EV_ABS, sizeof(absBits)), absBits) >= 0 &&
               ioctl(candidate, EVIOCGBIT(EV_KEY, sizeof(keyBits)), keyBits) >= 0 &&
               bit(absBits, ABS_Y) && bit(absBits, ABS_RX) &&
               bit(absBits, ABS_Z) && bit(absBits, ABS_RZ) &&
               bit(keyBits, BTN_SOUTH) && bit(keyBits, BTN_EAST) &&
               bit(keyBits, BTN_START) && bit(keyBits, BTN_X);
    }
public:
    explicit USBPad(const std::string& path) {
        for (int i = 0; i < (path.empty() ? 64 : 1); ++i) {
            std::string candidate = path.empty() ? "/dev/input/event" + std::to_string(i) : path;
            int f = open(candidate.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
            if (f < 0) continue;
            char name[256] = {};
            ioctl(f, EVIOCGNAME(sizeof(name)), name);
            input_id id{};
            ioctl(f, EVIOCGID, &id);
            std::string n(name);
            bool xbox = id.vendor == 0x045e || n.find("Xbox") != std::string::npos ||
                        n.find("X-Box") != std::string::npos || n.find("XBOX") != std::string::npos;
            if (compatible(f) && (!path.empty() || xbox)) {
                fd = f;
                std::cout << "Controller: " << name << " (" << candidate << ")\n";
                break;
            }
            close(f);
        }
        if (fd < 0) throw std::runtime_error("No compatible Xbox input device. Check lsusb and /dev/input/event*; use --device if needed.");
    }
    ~USBPad() { if (fd >= 0) close(fd); }
    bool update(PadState& s) override {
        pollfd p{fd, POLLIN, 0};
        if (poll(&p, 1, 0) < 0) {
            if (errno == EINTR) return false;
            throw std::runtime_error("Controller poll failed");
        }
        if (p.revents & (POLLERR | POLLHUP | POLLNVAL))
            throw std::runtime_error("Xbox controller disconnected");
        s.speedDelta = 0;
        input_event ev{};
        // Drain queued events; latch stop presses even if released between polls.
        for (int i = 0; i < 256; ++i) {
            ssize_t n = read(fd, &ev, sizeof(ev));
            if (n == sizeof(ev)) {
                if (ev.type == EV_KEY && ev.value &&
                    (ev.code == BTN_EAST || ev.code == BTN_START)) stopLatched = true;
                if (ev.type == EV_ABS && ev.code == ABS_HAT0Y) {
                    hatUp = ev.value < 0;
                    hatDown = ev.value > 0;
                    s.speedDelta += speedButtons.update(hatUp || keyUp, hatDown || keyDown);
                }
                if (ev.type == EV_KEY && (ev.code == BTN_DPAD_UP || ev.code == BTN_DPAD_DOWN)) {
                    if (ev.code == BTN_DPAD_UP) keyUp = ev.value != 0;
                    else keyDown = ev.value != 0;
                    s.speedDelta += speedButtons.update(hatUp || keyUp, hatDown || keyDown);
                }
                if (ev.type == EV_SYN && ev.code == SYN_DROPPED)
                    throw std::runtime_error("Controller input queue overflow");
            } else if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
            else if (n < 0 && errno == EINTR) continue;
            else throw std::runtime_error("Xbox input disconnected or read failed");
            if (i == 255) throw std::runtime_error("Controller input backlog");
        }
        unsigned char keys[(KEY_MAX / 8) + 1] = {};
        if (ioctl(fd, EVIOCGABS(ABS_Y), &ly) < 0 ||
            ioctl(fd, EVIOCGABS(ABS_RX), &rx) < 0 ||
            ioctl(fd, EVIOCGABS(ABS_Z), &lt) < 0 ||
            ioctl(fd, EVIOCGABS(ABS_RZ), &rt) < 0 ||
            ioctl(fd, EVIOCGKEY(sizeof(keys)), keys) < 0)
            throw std::runtime_error("Xbox input unavailable");
        s.forward = -normalized(ly);
        s.turn = normalized(rx);
        s.lt = trigger(lt);
        s.rt = trigger(rt);
        s.arm = bit(keys, BTN_SOUTH);
        s.stop = stopLatched || bit(keys, BTN_EAST) || bit(keys, BTN_START);
        // The USB xpad driver uses the historical BTN_X alias (BTN_NORTH).
        s.reset = bit(keys, BTN_X);
        stopLatched = false;
        return true;
    }
};

// Optional Windows XInput relay: fixed 6-byte frames over a single TCP connection.
// A lost connection or missing heartbeat requires a manual restart and re-arm.
class RelayPad : public Pad {
    int listener = -1, fd = -1;
    unsigned char bytes[6]{};
    int used = 0;
    bool received = false;
    PadState last;
    SpeedButtons speedButtons;
    std::chrono::steady_clock::time_point heartbeat;
public:
    explicit RelayPad(const std::string& peer) {
        in_addr allowed{};
        if (inet_pton(AF_INET, peer.c_str(), &allowed) != 1)
            throw std::runtime_error("Relay requires the Windows laptop IPv4 address");
        listener = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (listener < 0) throw std::runtime_error("Cannot create relay socket");
        try {
            int yes = 1;
            setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
            sockaddr_in local{};
            local.sin_family = AF_INET;
            local.sin_port = htons(21600);
            local.sin_addr.s_addr = htonl(INADDR_ANY);
            if (bind(listener, reinterpret_cast<sockaddr*>(&local), sizeof(local)) < 0 ||
                listen(listener, 1) < 0)
                throw std::runtime_error("Cannot listen on TCP port 21600");
            std::cout << "Waiting for Windows relay at " << peer << ": TCP 21600\n";
            while (fd < 0) {
                CheckStop();
                pollfd p{listener, POLLIN, 0};
                int ready = poll(&p, 1, 100);
                if (ready < 0 && errno != EINTR) throw std::runtime_error("Relay accept poll failed");
                if (ready <= 0) continue;
                sockaddr_in remote{};
                socklen_t len = sizeof(remote);
                int client = accept(listener, reinterpret_cast<sockaddr*>(&remote), &len);
                if (client < 0) continue;
                if (remote.sin_addr.s_addr != allowed.s_addr) { close(client); continue; }
                fd = client;
            }
            close(listener); listener = -1;
            if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0)
                throw std::runtime_error("Cannot set relay nonblocking");
            heartbeat = std::chrono::steady_clock::now();
        } catch (...) {
            if (fd >= 0) close(fd);
            if (listener >= 0) close(listener);
            throw;
        }
    }
    ~RelayPad() { if (fd >= 0) close(fd); if (listener >= 0) close(listener); }
    bool update(PadState& s) override {
        using namespace std::chrono;
        if (steady_clock::now() - heartbeat > milliseconds(300))
            throw std::runtime_error("Controller relay heartbeat lost");
        bool stopSeen = false;
        int speedDelta = 0;
        int frames = 0;
        while (true) {
            ssize_t n = recv(fd, bytes + used, sizeof(bytes) - used, 0);
            if (n == 0) throw std::runtime_error("Windows relay disconnected");
            if (n < 0) {
                if (errno == EINTR) continue;
                if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                throw std::runtime_error("Windows relay read failed");
            }
            used += n;
            if (used != 6) continue;
            if (bytes[0] != 0x59 || bytes[1] > 200 || bytes[2] > 200 || (bytes[3] & ~31u))
                throw std::runtime_error("Invalid relay frame");
            last.forward = (int(bytes[1]) - 100) / 100.0f;
            last.turn = (int(bytes[2]) - 100) / 100.0f;
            last.arm = bytes[3] & 1;
            last.stop = bytes[3] & 2;
            last.reset = bytes[3] & 4;
            speedDelta += speedButtons.update((bytes[3] & 8) != 0, (bytes[3] & 16) != 0);
            last.lt = bytes[4] / 255.0f;
            last.rt = bytes[5] / 255.0f;
            stopSeen = stopSeen || last.stop;
            used = 0;
            received = true;
            heartbeat = steady_clock::now();
            if (++frames > 12) throw std::runtime_error("Relay input backlog");
        }
        if (!received) return false;
        s = last;
        s.stop = s.stop || stopSeen;
        s.speedDelta = speedDelta;
        return true;
    }
};
