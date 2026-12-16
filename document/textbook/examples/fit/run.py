"""Build a small FIT, boot it twice, and check the guest's version and uptime."""
import gzip
import os
from pathlib import Path
import re
import select
import subprocess as sp
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
QEMU = ROOT / 'third_party/qemu/build/qemu-system-aarch64'
DTS = ROOT / 'boards/rk3568-atk/sim/rk3568-lite.dts'
CC = os.getenv('CC_ARM64', 'aarch64-linux-gnu-gcc')


def boot(uboot, mark):
    cmd = [QEMU, '-M', 'rk3568-lite', '-smp', '4', '-m', '1G', '-nographic',
           '-no-reboot', '-bios', uboot / 'u-boot.bin', '-dtb', 'lite.dtb',
           '-device', 'loader,file=boot.itb,addr=0x20000000']
    steps = iter([(b'Hit any key', b'\r'), (b'=>', b'version\r'),
                  (b'=>', b'setenv bootargs console=ttyS2,115200 earlycon rdinit=/init panic=-1\r'),
                  (b'=>', b'bootm 0x20000000\r')])
    expect, send = next(steps)
    log = bytearray()
    start = 0
    deadline = time.monotonic() + 90
    with sp.Popen(cmd, stdin=sp.PIPE, stdout=sp.PIPE, stderr=sp.STDOUT) as p:
        try:
            while time.monotonic() < deadline and select.select([p.stdout], [], [], max(0, deadline - time.monotonic()))[0]:
                chunk = os.read(p.stdout.fileno(), 65536)
                if not chunk:
                    break
                log.extend(chunk)
                sys.stdout.buffer.write(chunk)
                sys.stdout.flush()
                if expect and expect in log[start:]:
                    p.stdin.write(send)
                    p.stdin.flush()
                    start = len(log)
                    expect, send = next(steps, (None, None))
                if b'Kernel panic' in log:
                    break
        finally:
            if p.poll() is None:
                p.kill()
    text = log.decode(errors='replace').replace('\r', '')
    for pattern in ['U-Boot 2026.10', 'Loading kernel', 'Starting kernel', 'Linux version',
                    'Run /init', f'rk-forge uptime {mark}', r'读到：\d+\.\d+', r'\d+ 时 \d+ 分 \d+ 秒',
                    'uptime exited successfully', 'collector: signal 9, restarting once',
                    'stats received=1 logged=1', 'collector: new sample after restart, clean stop',
                    'reboot: Power down']:
        if not re.search(pattern, text):
            raise SystemExit('串口记录缺少：' + pattern)
    if 'Kernel panic' in text or p.returncode:
        raise SystemExit('模拟机未正常关机')


def run(*args, **kwargs):
    return sp.run(args, check=True, **kwargs)


def main(linux, uboot):
    pre = run('cpp', '-nostdinc', '-I', linux / 'include', '-undef', '-x',
              'assembler-with-cpp', DTS, stdout=sp.PIPE)
    run('dtc', '-@', '-I', 'dts', '-O', 'dtb', '-o', 'lite.dtb', '-', input=pre.stdout)
    Path('files').write_text('dir /dev 755 0 0\nnod /dev/console 600 0 0 c 5 1\n'
                             'dir /dev/pts 755 0 0\nfile /collector collector 755 0 0\n'
                             'dir /proc 755 0 0\nfile /init init 755 0 0\nfile /uptime uptime 755 0 0\n')
    run(CC, '-static', '-Os', '-s', '-o', 'init', HERE / 'init.c')
    serial = HERE.parent / 'serial'
    run(CC, '-static', '-Os', '-s', '-pthread', '-I', serial, '-o', 'collector',
        HERE.parent / 'statusd/collector.c', serial / 'frame.c')
    source = (HERE.parent / 'uptime/uptime.c').read_text()
    for mark in ('v1', 'v2'):
        Path('uptime.c').write_text(source.replace('读到：', f'rk-forge uptime {mark} 读到：'))
        run(CC, '-static', '-Os', '-s', '-o', 'uptime', 'uptime.c')
        cpio = run(linux / 'usr/gen_init_cpio', 'files', stdout=sp.PIPE)
        Path('initrd.gz').write_bytes(gzip.compress(cpio.stdout))
        run(uboot / 'tools/mkimage', '-f', 'auto', '-A', 'arm64', '-O', 'linux',
            '-T', 'kernel', '-C', 'none', '-a', '0x02000000', '-e', '0x02000000',
            '-d', linux / 'arch/arm64/boot/Image', '-b', 'lite.dtb', '-i', 'initrd.gz', 'boot.itb')
        boot(uboot, mark)


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit('用法：python3 run.py Linux构建目录 U-Boot构建目录')
    paths = [Path(arg).resolve() for arg in sys.argv[1:]]
    with tempfile.TemporaryDirectory() as tmp:
        os.chdir(tmp)
        main(*paths)
