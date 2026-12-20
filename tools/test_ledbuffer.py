"""Exercise the firmware frame queue without a board or PlatformIO."""

import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
CXX = os.environ.get("CXX", "c++")


class LEDBufferTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which(CXX), "requires a host C++ compiler")
    def test_frame_queue(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            # Stage the firmware headers so their quoted includes pick up
            # the host doubles instead of loading the ESP32 SDK.
            for header in ("ledbuffer.h", "byte_utils.h", "crgbw.h"):
                shutil.copy(ROOT / "include" / header, build)
            shutil.copy(ROOT / "tools/tests/ledbuffer_stubs.h", build / "globals.h")
            for header in ("gfxbase.h", "pixeltypes.h", "values.h"):
                (build / header).touch()

            binary = build / "test_ledbuffer"
            subprocess.run([
                CXX, "-std=c++20", "-I", str(build), "src/ledbuffer.cpp",
                "tools/tests/ledbuffer.cpp", "-o", str(binary),
            ], cwd=ROOT, check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    unittest.main()
