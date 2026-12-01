#include <iostream>
#include <poll.h>
#include <cerrno>
#include "Spider.cpp"
using namespace std;
volatile sig_atomic_t stopRequested = 0;
void HandleStop(int sig) { stopRequested = sig; }
void InstallHandlers()
{
    struct sigaction action = {};
    action.sa_handler = HandleStop;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, nullptr) == -1 ||
        sigaction(SIGTERM, &action, nullptr) == -1 ||
        sigaction(SIGHUP, &action, nullptr) == -1)
        throw runtime_error("Cannot install stop handlers");
}
bool ReadChar(char& ch)
{
    struct pollfd input = {STDIN_FILENO, POLLIN, 0};
    while (true)
    {
        CheckStop();
        int result = poll(&input, 1, 100);
        if (result < 0 && errno == EINTR) continue;
        if (result < 0) throw runtime_error("Input error");
        if (result == 0) continue;
        CheckStop();
        ssize_t n = read(STDIN_FILENO, &ch, 1);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) throw runtime_error("Input error");
        return n == 1;
    }
}
int main()
{
    try
    {
        InstallHandlers();
        Spider spider;
        cout << "Support the Spider. Press Enter to reset and stand: " << flush;
        char cmd;
        do { if (!ReadChar(cmd)) return 0; } while (cmd != '\n');
        cout << "Resetting all 18 servos to neutral..." << endl;
        spider.Init();
        cout << "Standing up and testing each leg..." << endl;
        spider.Standup();
        cout << "f: forward, b: backward, l: left, r: right\n"
             << "p: square, h: home, s: stop, Ctrl+C: abort" << endl;
        while (true)
        {
            cout << "Command: " << flush;
            do { if (!ReadChar(cmd)) return 0; }
            while (cmd == '\n' || cmd == '\r' || cmd == ' ' || cmd == '\t');
            CheckStop();
            switch (cmd)
            {
                case 'f': spider.MoveForward(); break;
                case 'b': spider.MoveBackward(); break;
                case 'l': spider.LeftTurn(); break;
                case 'r': spider.RightTurn(); break;
                case 'p': spider.FollowPath(); break;
                case 'h': spider.Reset(); break;
                case 's': spider.StopAll(); return 0;
                default: cout << "Invalid command" << endl;
            }
        }
    }
    catch (const StopRequested&)
    {
        cout << "\nInterrupted. Motor abort cleanup completed if mapped." << endl;
        return 128 + stopRequested;
    }
    catch (const exception& e)
    {
        cerr << e.what() << endl;
        return 1;
    }
}
