# TechQuest repository instructions

- Develop using VS Code and PlatformIO; do not use Arduino IDE or root-level .ino sketches.
- Use the ESP32 Arduino framework through PlatformIO, targeting the board defined in platformio.ini.
- Place C++ sources in src/ and shared headers in include/.
- Use pio run for compilation, pio run -t upload for flashing, and pio device monitor at 115200 baud for serial debugging.
- Add dependencies and build settings to platformio.ini; do not commit generated .pio output or local caches.
- Format C/C++ with the repository .clang-format and keep application logic non-blocking.
- Follow docs/PROJECT_PLAN.md and the official competition rulebook; verify hardware and official configuration before use.
- Never upload without confirming the target board and intended firmware.
