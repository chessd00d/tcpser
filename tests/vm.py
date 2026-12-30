# SPDX-License-Identifier: GPL-2.0-or-later
"""Build and test solely in the disconnected OpenWrt-ISP guests."""
from pathlib import Path
import base64, hashlib, os, subprocess, sys
import shutil

if not __debug__:
    raise SystemExit("Assertions required")
root = Path(__file__).resolve().parents[1]
os.chdir(root)
lab = root.parent / "OpenWrt-ISP"
build = lab / "build"
if not (build / "mkvm.py").is_file():
    raise SystemExit("Optional OpenWrt-ISP lab missing. For a standalone test use make check.")
sys.path.insert(0, str(build))
import mkvm as vm
out = root / "build"
out.mkdir(exist_ok=True)
record = root / "results"
record.mkdir(exist_ok=True)

def sha(p):
    with p.open("rb") as file:
        return hashlib.file_digest(file, 'sha256').hexdigest()

def guest(arm, entry):
    arch, prefix = ("aarch64","arm") if arm else ("x86_64","lab")
    extra = out / (entry+".cpio")
    initrd = out / (entry+".initrd")
    raw = out / (entry+".log")
    vm.add("kb-guest.guard", (entry+"\n").encode("ascii"), 0o100400)
    vm.out(extra)
    vm.entries.clear()
    with initrd.open("wb") as dest:
        for p in (build/(prefix+".cpio"),extra):
            with p.open("rb") as src:
                shutil.copyfileobj(src,dest)
    qemu = build/"qemu"/("qemu-system-"+arch+".exe")
    kernel = build/("openwrt-25.12.7-armsr-armv8-generic-kernel.bin" if arm else "kernel")
    args = [qemu,"-L",build/"qemu/share","-nodefaults","-display","none","-nic","none","-no-reboot"]
    args += ["-machine","virt","-cpu","cortex-a53","-m","512"] if arm else ["-cpu","max","-m","1300"]
    console = "ttyAMA0" if arm else "ttyS0"
    args += ["-kernel",kernel,"-initrd",initrd,"-append",f"console={console} panic=1 quiet rdinit=/{entry}","-serial","file:"+str(raw)]
    subprocess.run(args,timeout=180,check=True)
    initrd.unlink()
    extra.unlink()
    return raw.read_bytes().replace(b"\r\r\n",b"\n").replace(b"\r\n",b"\n").decode("utf8",errors="replace").replace("\r","")

def compile_guest():
    files = [Path("Makefile"), *sorted(Path('src').glob('*.[ch]')),Path('tests/probe.c'),Path('tests/ownership.c'),Path('tests/status-tty.c'),Path('config/modem.conf')]
    for p in files:
        vm.add("work/"+p.as_posix(),p.read_bytes(),0o100644)
    vm.add('kb-build',Path("tests/build.sh").read_bytes())
    vm.add('kb-run',Path("tests/run.sh").read_bytes())
    text = guest(False,'kb-build')
    assert 'GUEST GUARDS PASS' in text, text[-1200:]
    print(text.split('BEGIN-')[0][-1600:])
    for name in ("tcpser.apk","probe","tcpser","ownership","ttycheck"):
        first,sep,chunk = text.partition("BEGIN-"+name+"\n")
        assert sep and "END-"+name in chunk, text[-1200:]
        data,tail = chunk.split("END-"+name,1)
        (out/name).write_bytes(base64.b64decode(''.join(data.split()),validate=True))
        text = first+tail
        assert sha(out/name) in text
    (record/"build.log").write_text(text,encoding='utf8',newline='\n')
    (record/"inputs.sha256").write_text(''.join(sha(p)+'  '+p.as_posix()+'\n' for p in files+[Path('tests/build.sh'),Path('tests/run.sh'),Path('tests/smoke.sh'),Path('tests/vm.py')]),newline='\n')
    print("BUILD PASS",sha(out/"tcpser.apk"))

def run_guest():
    for row in (record/'inputs.sha256').read_text().splitlines():
        h,name = row.split('  ')
        assert sha(Path(name))==h,name
    for name in ('tcpser.apk','probe','ownership','ttycheck'):
        assert sha(out/name) in (record/'build.log').read_text()
        vm.add(name,(out/name).read_bytes())
    vm.add('kbns',(lab/'dual-keyspan/kbns-one').read_bytes())
    vm.add("kb-run",Path("tests/run.sh").read_bytes())
    vm.add("kb-smoke",Path("tests/smoke.sh").read_bytes())
    text = guest(True,'kb-run')
    text = "\n".join(line.rstrip() for line in text.splitlines())+"\n"
    (record/'vm.log').write_text(text,encoding='utf8',newline='\n')
    print(text[-1800:])
    for mark in ("LOCAL SMOKE", "OWNERSHIP", "TTY STATUS", "IP232 COUNTERS", "STATUS", "STATUS DISABLED", "INVALID SETTINGS", "WINDOWS S95 AND RESULT ORDER",
                 "REDIAL", "WINDOWS DIAGNOSTICS", "BINARY ESCAPE RESUME HANGUP", "DTR MODES AND CARRIER", "SHORT DTR PULSE",
                 "SAVE RECALL DISPLAY", "RESTART AND IDENTITY",
                 "DAMAGED PROFILE FALLBACK", "DIAL PAP IPCP PING CLEANUP", "KILOBAUD VM"):
        assert mark+" PASS" in text.splitlines(), mark
    assert sha(out/'tcpser') in text

if __name__=='__main__':
    if sys.argv[1:]!=['--run-only']:
        compile_guest()
    if sys.argv[1:]!=['--build-only']:
        run_guest()
