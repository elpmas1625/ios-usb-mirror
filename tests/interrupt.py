"""Synthetic Windows console integration. Never broadcast to the caller's console."""
import ctypes
import json
from pathlib import Path
import subprocess
import sys
import tempfile

kernel = ctypes.WinDLL("kernel32", use_last_error=True)
kernel.FreeConsole()
if not kernel.AllocConsole():
    raise ctypes.WinError(ctypes.get_last_error())

launcher, child = sys.argv[1:]
with tempfile.TemporaryDirectory() as work:
    report = Path(work) / "partial.json"
    cmd = [launcher, "--player", child, "--backend", child,
           "--benchmark", "--duration", "30", "--output", str(report)]
    with subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT) as proc:
        try:
            # Both children have started and the launcher has installed its handler.
            if proc.stdout.readline().strip() != b"MOCK_READY":
                raise RuntimeError("pipeline did not start")
            # AllocConsole resets handlers. Ignore only in the sender after spawn.
            if not kernel.SetConsoleCtrlHandler(None, True):
                raise ctypes.WinError(ctypes.get_last_error())
            if not kernel.GenerateConsoleCtrlEvent(0, 0):
                raise ctypes.WinError(ctypes.get_last_error())
            output, _ = proc.communicate(timeout=10)
            if proc.returncode != 130 or b"MOCK_PIPE_OK" not in output:
                raise RuntimeError((proc.returncode, output))
            if json.loads(report.read_text())["completed"] is not False:
                raise RuntimeError("interrupted report marked complete")
        finally:
            if proc.poll() is None:
                proc.kill()
