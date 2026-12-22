# Uses the real Kantus window the way a person does, from a script of clicks, keys and
# recordings (see src/tests/Walkthrough.h), and writes the pictures and the log to a folder.
#
# The program runs on a Windows desktop of its own that is never shown: no window appears on
# your screen and nothing takes the keyboard from the program you are using.
#
# Example:
#   powershell -ExecutionPolicy Bypass -File scripts/walk.ps1 -Script scripts/walks/windows.json -OutDir shots
param(
    [Parameter(Mandatory = $true)]
    [string]$Script,
    [Parameter(Mandatory = $true)]
    [string]$OutDir,
    [string]$Exe = "",
    [int]$TimeoutSeconds = 180
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
if ($Exe -eq "") { $Exe = Join-Path $Root "build-dev\KantusTests_artefacts\RelWithDebInfo\KantusTests.exe" }
if (-not (Test-Path $Exe)) { throw "KantusTests.exe not found at $Exe. Build it with scripts/build.ps1 -Dev." }

$Script = (Resolve-Path $Script).Path
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$Log = Join-Path $OutDir "walk.log"

Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;

public static class HiddenDesktop
{
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct STARTUPINFO
    {
        public int cb; public string lpReserved; public string lpDesktop; public string lpTitle;
        public int dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
        public short wShowWindow, cbReserved2; public IntPtr lpReserved2, hStdInput, hStdOutput, hStdError;
    }

    [StructLayout(LayoutKind.Sequential)]
    struct PROCESS_INFORMATION { public IntPtr hProcess, hThread; public int dwProcessId, dwThreadId; }

    [DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern IntPtr CreateDesktopW(string name, IntPtr device, IntPtr mode, int flags, uint access, IntPtr security);
    [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr desktop);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern bool CreateProcessW(string app, string command, IntPtr processSecurity, IntPtr threadSecurity, bool inherit,
                                      uint flags, IntPtr environment, string folder, ref STARTUPINFO start, out PROCESS_INFORMATION made);
    [DllImport("kernel32.dll")] static extern uint WaitForSingleObject(IntPtr handle, uint milliseconds);
    [DllImport("kernel32.dll")] static extern bool GetExitCodeProcess(IntPtr process, out int code);
    [DllImport("kernel32.dll")] static extern bool TerminateProcess(IntPtr process, uint code);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);

    public static int Run(string command, string folder, string log, int seconds)
    {
        const uint genericAll = 0x10000000, noConsole = 0x08000000, belowNormal = 0x00004000;
        string name = "KantusWalk" + Guid.NewGuid().ToString("N").Substring(0, 8);
        IntPtr desktop = CreateDesktopW(name, IntPtr.Zero, IntPtr.Zero, 0, genericAll, IntPtr.Zero);
        if (desktop == IntPtr.Zero)
            throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error());

        try
        {
            using (var output = new FileStream(log, FileMode.Create, FileAccess.Write, FileShare.ReadWrite | FileShare.Inheritable))
            {
                var start = new STARTUPINFO();
                start.cb = Marshal.SizeOf(typeof(STARTUPINFO));
                start.lpDesktop = "winsta0\\" + name;
                start.dwFlags = 0x100;
                start.hStdOutput = start.hStdError = output.SafeFileHandle.DangerousGetHandle();
                PROCESS_INFORMATION made;
                if (!CreateProcessW(null, command, IntPtr.Zero, IntPtr.Zero, true, noConsole | belowNormal, IntPtr.Zero, folder, ref start, out made))
                    throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error());

                int code;
                if (WaitForSingleObject(made.hProcess, (uint)seconds * 1000) != 0) { TerminateProcess(made.hProcess, 99); code = -1; }
                else GetExitCodeProcess(made.hProcess, out code);
                CloseHandle(made.hThread);
                CloseHandle(made.hProcess);
                return code;
            }
        }
        finally { CloseDesktop(desktop); }
    }
}
'@

$code = [HiddenDesktop]::Run("`"$Exe`" --walk `"$Script`" `"$OutDir`"", $Root, $Log, $TimeoutSeconds)
Get-Content $Log
if ($code -eq -1) { Write-Host "Stopped after $TimeoutSeconds seconds." }
exit $code
