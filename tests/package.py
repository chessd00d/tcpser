# SPDX-License-Identifier: GPL-2.0-or-later
"""Make a local r7 development archive after both disconnected VM checks."""
from pathlib import Path
import hashlib, os, subprocess, zipfile

os.chdir(Path(__file__).resolve().parents[1])
if not __debug__:
    raise SystemExit("Run with assertions enabled")
def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

for row in Path('results/inputs.sha256').read_text().splitlines():
    h,name=row.split('  ',1)
    assert digest(Path(name))==h,name
apk=Path('build/tcpser.apk')
log=Path('results/build.log').read_text()
vm=Path('results/vm.log').read_text()
binary=digest(Path('build/tcpser'))
assert digest(apk) in log and binary in log and binary in vm
repeat = Path('results/repeat.txt').read_text()
for name in ('build/tcpser.apk', 'build/tcpser', 'results/inputs.sha256'):
    assert digest(Path(name))+'  '+name in repeat.splitlines(), name
for marker in ('LOCAL SMOKE', 'OWNERSHIP', 'TTY STATUS', 'IP232 COUNTERS', 'REDIAL', 'WINDOWS DIAGNOSTICS', 'STATUS', 'STATUS DISABLED', 'KILOBAUD VM'):
    assert marker+' PASS' in vm.splitlines()
assert '1.1.6_beta1-r7' in log
# Restrict the archive to tracked source, documentation and named evidence.
# A scratch log, a saved profile or an unrelated binary must never slip in.
paths = ['Makefile', 'Makefile.ip232', 'Makefile.solaris', 'README.md', 'COPYING',
         'CHECKPOINT.md', 'CHANGES', 'man/tcpser.1', 'config/modem.conf',
         'src/*.c', 'src/*.h', 'docs/*.md', 'tests/*.py', 'tests/*.c', 'tests/*.sh',
         'results/build.log', 'results/vm.log', 'results/dtr-before.txt',
         'results/inputs.sha256', 'results/lab.sha256', 'results/repeat.txt']
tracked = subprocess.check_output(['git', 'ls-files', '-z', '--', *paths])
files = [Path(os.fsdecode(name)) for name in tracked.split(b'\0') if name]
assert all(p.is_file() and not p.is_symlink() for p in files)
items = {p.as_posix(): p.read_bytes() for p in files}
for row in Path('results/inputs.sha256').read_text().splitlines():
    h, name = row.split('  ', 1)
    assert hashlib.sha256(items[name]).hexdigest() == h, name
required = {'COPYING', 'README.md', 'CHANGES', 'man/tcpser.1', 'docs/upstream-README.md',
            'docs/AT-chart-r7.md', 'docs/AT-reference-r7.md', 'docs/AT-basic-r7.md',
            'docs/AT-registers-r7.md', 'docs/AT-profiles-r7.md', 'docs/status.md',
            'docs/configuration.md', 'tests/package.py', 'tests/smoke.sh'}
missing = required - items.keys()
assert not missing, f'Missing release files: {sorted(missing)}'
items['tcpser-1.1.6_beta1-r7.apk']=apk.read_bytes()
items['SHA256SUMS']=''.join(hashlib.sha256(data).hexdigest()+'  '+key+'\n'
                            for key,data in sorted(items.items())).encode()
out=Path('dist/KiloBaud-Modem-r7-vm.zip')
out.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(out,'w') as z:
    for name,data in sorted(items.items()):
        info=zipfile.ZipInfo('KiloBaud-Modem/'+name,(2026,12,29,0,0,0))
        info.create_system=3
        info.external_attr=0o100644 << 16
        z.writestr(info,data,compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
with zipfile.ZipFile(out) as z:
    assert z.testzip() is None and len(z.namelist())==len(items)
    for name,data in items.items():
        assert z.read('KiloBaud-Modem/'+name)==data
out.with_suffix('.zip.sha256').write_text(digest(out)+'  '+out.name+'\n',newline='\n')
print(len(items),'files',digest(out),out)
