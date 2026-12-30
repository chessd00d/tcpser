"""Make a private r7 development archive after both disconnected VM checks."""
from pathlib import Path
import hashlib, os, zipfile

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
for marker in ('OWNERSHIP', 'TTY STATUS', 'IP232 COUNTERS', 'REDIAL', 'WINDOWS DIAGNOSTICS', 'STATUS', 'STATUS DISABLED', 'KILOBAUD VM'):
    assert marker+' PASS' in vm.splitlines()
assert '1.1.6_beta1-r7' in log
files=[Path(name) for name in ('Makefile','README.md','COPYING','CHECKPOINT.md','CHANGES')]
for pattern in ('src/*.[ch]','docs/*.md','config/*.conf','tests/*.py','tests/*.c','tests/*.sh',
                'results/*.log','results/*.txt','results/*.sha256'):
    files.extend(Path('.').glob(pattern))
items={p.as_posix():p.read_bytes() for p in files}
items['tcpser-1.1.6_beta1-r7.apk']=apk.read_bytes()
items['SHA256SUMS']=''.join(hashlib.sha256(data).hexdigest()+'  '+key+'\n'
                            for key,data in sorted(items.items())).encode()
out=Path('dist/KiloBaud-Modem-r7-vm.zip')
out.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(out,'w') as z:
    for name,data in sorted(items.items()):
        info=zipfile.ZipInfo('KiloBaud-Modem/'+name,(2026,12,29,0,0,0))
        info.create_system=3
        info.external_attr=(0o100755 if name.endswith('.sh') else 0o100644)<<16
        z.writestr(info,data,compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
with zipfile.ZipFile(out) as z:
    assert z.testzip() is None and len(z.namelist())==len(items)
    for name,data in items.items():
        assert z.read('KiloBaud-Modem/'+name)==data
out.with_suffix('.zip.sha256').write_text(digest(out)+'  '+out.name+'\n',newline='\n')
print(len(items),'files',digest(out),out)
