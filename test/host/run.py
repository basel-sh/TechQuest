"""Run production FSM and OLED rendering against host hardware stubs (not bench evidence)."""
import pathlib
import subprocess
import struct
import zlib

# Find the project and keep generated test files in the ignored .pio folder.
root = pathlib.Path(__file__).resolve().parents[2]
out = root / '.pio' / 'host-tests'
out.mkdir(parents=True, exist_ok=True)
exe = out / 'checks.exe'
bench_exe = out / 'bench-checks.exe'
# Build the real firmware logic with fake hardware so it can run on this PC.
subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-Itest/host', '-Iinclude', 'test/host/bench_check.cpp', '-o', str(bench_exe)], cwd=root, check=True)
subprocess.run([str(bench_exe)], cwd=root, check=True)
subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-Itest/host', '-Iinclude', 'test/host/check.cpp', '-o', str(exe)], cwd=root, check=True)
# Run each scenario separately; any failed check stops the script.
for case in ['final-power-save-open', 'final-power-restore-open', 'final-power-save-alarm', 'final-power-restore-alarm', 'final-power-save-attempts', 'final-power-restore-attempts', 'final-startup-retry', 'final-store', 'final-store-corrupt', 'final-store-readback', 'final-recover-open', 'final-recover-fault', 'final-recover-alarm', 'final-recover-ack', 'final-pin-lockout', 'final-shock', 'final-tilt', 'final-deadline', 'final-fault-recovery', 'final-success-resets-tier', 'unlock-relock', 'already-covered', 'lockout', 'restore-lockout', 'restore-alarm', 'delete', 'timeout', 'wire-cut', 'i2c-cut', 'oled-cut', 'storage-fail', 'debounce', 'corrupt-storage', 'boot-rail-fault', 'manual-lock', 'chords', 'cancel-factor', 'wraparound', 'diagnostics-once', 'diagnostics-alarm', 'diagnostics-missing-imu', 'diagnostics-rail', 'imu-address69', 'imu-who70', 'imu-unknown-id', 'imu-config-mismatch', 'imu6500-unlock-tamper', 'imu6500-saved-alarm', 'imu6500-filter-mismatch', 'imu-bus70', 'imu-short-read', 'imu-reset-fail', 'imu-transient-id', 'imu-ambiguous', 'imu-startup-timing', 'imu-runtime-cut', 'imu-burst-read-fail', 'ldr-measured', 'ldr-midband', 'ldr-release', 'ldr-fault-dwell', 'ldr-boot-covered', 'preview']:
    subprocess.run([str(exe), case], cwd=root, check=True)
# Contact sheet from the exact 128x64 production framebuffer, enlarged 4x.
w, h = 3*528+16, 3*272+16
rows = [bytearray([25, 32, 38] * w) for _ in range(h)]
for i in range(9):
    data = (out / f'screen-{i}.bin').read_bytes()
    ox, oy = 16+(i%3)*528, 16+(i//3)*272
    for y in range(64):
        for x in range(128):
            rgb = bytes((218, 233, 239) if data[x+(y//8)*128] & (1<<(y%8)) else (5, 16, 22))
            for yy in range(4):
                rows[oy+y*4+yy][(ox+x*4)*3:(ox+x*4+4)*3] = rgb*4

# Package image bytes into the standard PNG file format.
def chunk(kind, data):
    return struct.pack('>I', len(data))+kind+data+struct.pack('>I', zlib.crc32(kind+data))
image = b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))+chunk(b'IDAT', zlib.compress(b''.join(b'\0'+r for r in rows)))+chunk(b'IEND', b'')
# Save a preview of the nine screens produced by the real OLED drawing code.
(out/'oled-preview.png').write_bytes(image)
print('Host checks passed. Preview:', out/'oled-preview.png')
