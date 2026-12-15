param(
    [string]$BoardIP = "192.168.1.113",
    [ValidateRange(0,3)][int]$Index = 0
)
$ErrorActionPreference = "Stop"

if (-not ("SpiderXboxRelay" -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public class SpiderXboxRelay {
    [StructLayout(LayoutKind.Sequential)]
    public struct Gamepad {
        public ushort Buttons;
        public byte LT, RT;
        public short LX, LY, RX, RY;
    }
    [StructLayout(LayoutKind.Sequential)]
    public struct State {
        public uint Packet;
        public Gamepad Pad;
    }
    [DllImport("xinput1_4.dll")]
    public static extern uint XInputGetState(uint index, out State state);
}
'@
}

$s = New-Object SpiderXboxRelay+State
if ([SpiderXboxRelay]::XInputGetState($Index,[ref]$s) -ne 0) {
    throw "Xbox controller not detected. Try another -Index (0 through 3)."
}
$c = New-Object System.Net.Sockets.TcpClient
try {
    $c.Connect($BoardIP,21600)
    $c.NoDelay = $true
    $c.SendTimeout = 150
    $stream = $c.GetStream()
    Write-Host "Connected. A: stand, D-pad: speed, B/Menu: stop."
    while ($true) {
        if ([SpiderXboxRelay]::XInputGetState($Index,[ref]$s) -ne 0) {
            throw "Xbox controller disconnected"
        }
        $p = $s.Pad
        $f = [Math]::Max(0,[Math]::Min(200,[Math]::Round(100+100*$p.LY/32767)))
        $t = [Math]::Max(0,[Math]::Min(200,[Math]::Round(100+100*$p.RX/32767)))
        $flags = 0
        if ($p.Buttons -band 0x1000) { $flags = $flags -bor 1 }
        if ($p.Buttons -band 0x2010) { $flags = $flags -bor 2 }
        if ($p.Buttons -band 0x4000) { $flags = $flags -bor 4 }
        if ($p.Buttons -band 0x0001) { $flags = $flags -bor 8 }
        if ($p.Buttons -band 0x0002) { $flags = $flags -bor 16 }
        [byte[]]$data = @(89,$f,$t,$flags,$p.LT,$p.RT)
        $stream.Write($data,0,6)
        if ($flags -band 2) { break }
        Start-Sleep -Milliseconds 20
    }
}
finally {
    $c.Close()
}
