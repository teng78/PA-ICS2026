#!/usr/bin/env python3
"""Run the PA4 API/ISA regressions on the real RV32 NEMU, without OJ access."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import selectors
import subprocess
import time

root = Path(__file__).resolve().parents[3]
parser = argparse.ArgumentParser()
parser.add_argument('--out', type=Path, default=root.parent / 'ics2026-validation')
args = parser.parse_args()
out = args.out.resolve()
out.mkdir(parents=True, exist_ok=True)
env = dict(os.environ, AM_HOME=str(root/'abstract-machine'), NEMU_HOME=str(root/'nemu'),
           NAVY_HOME=str(root/'navy-apps'), SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
flags = ['ARCH=riscv32-nemu', 'CROSS_COMPILE='+env.get('ICS_CROSS_COMPILE', 'riscv64-unknown-elf-'),
         'COMMON_CFLAGS='+env.get('ICS_AM_CFLAGS', '-fno-pic -march=rv32im -mabi=ilp32 -mcmodel=medany -mstrict-align')]
config = (root/'nemu/.config').read_text()
assert 'CONFIG_ISA="riscv32"' in config and '# CONFIG_DIFFTEST is not set' in config
cases = []
def case(label, rel, name, marker, extra=(), mode='finite', timeout=12):
    cases.append(dict(label=label, rel=rel, name=name, marker=marker, extra=list(extra), mode=mode, timeout=timeout))

for op in 'fivwscremh':
    case('oj-isa-'+op+'-final', 'am-kernels/tests/pa4-vme-isa', 'pa4-vme-isa',
         'PA4_VME_ISA_PASS:' if op=='m' else 'PA4_ISA_OPERATION_PASS: '+op, ['mainargs='+op])
for op in 'cvdlu':
    case('oj-api-'+op+'-final', 'am-kernels/tests/pa4-api', 'pa4-api',
         'PA4_API_PASS:' if op in 'cv' else 'Invalid Sv32 page:' if op=='l' else 'Invalid Sv32 directory:',
         ['mainargs='+op], 'finite' if op in 'cv' else 'invalid')
for op in 'svet':
    case('round2-entry-'+op, 'am-kernels/tests/pa4-entry', 'pa4-entry',
         'PA4_ENTRY_PASS:', ['mainargs='+op])
case('goal-sv32-leaf', 'am-kernels/tests/pa4-sv32-leaf', 'pa4-sv32-leaf',
     'PA4_SV32_LEAF_PASS:', ['mainargs=g'])
case('goal-sv32-leaf-invalid', 'am-kernels/tests/pa4-sv32-leaf', 'pa4-sv32-leaf',
     'Misaligned Sv32 megapage:', ['mainargs=b'], 'invalid')
for name in ['context','vme','timer','user','vme-dirty']:
    case('oj-'+name, 'am-kernels/tests/pa4-'+name, 'pa4-'+name,
         {'vme':'PA4_VME_YIELD_PASS:', 'vme-dirty':'PA4_VME_DIRTY_PASS:'}.get(name, 'PA4_'+name.upper()+'_PASS:'))
for app in ['dummy','file-test','cpp-test','pa4-runtime','pa4-brk']:
    case('oj-'+app, 'nanos-lite', 'nanos-lite',
         {'pa4-runtime':'PA4_RUNTIME_PASS', 'pa4-brk':'PA4_BRK_PASS'}.get(app,'HIT GOOD TRAP'),
         ['DEFAULT_PROGRAM=/bin/'+app, 'EXIT_TO_LAUNCHER=0', 'SYSTEM_DEMO=0'], timeout=15)
case('oj-exec-test','nanos-lite','nanos-lite','argv[1] = 20\n',
     ['DEFAULT_PROGRAM=/bin/exec-test','EXIT_TO_LAUNCHER=0','SYSTEM_DEMO=0'], 'exec', 30)
case('oj-yield-os','am-kernels/kernels/yield-os','yield-os','',mode='yield',timeout=3)
case('oj-demo-boot','nanos-lite','nanos-lite','Hello World from Navy-apps',
     ['SYSTEM_DEMO=1','EXIT_TO_LAUNCHER=1'], 'demo', 12)

def run_guest(command, seconds, stop=None):
    p = subprocess.Popen(command, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    chunks, stopped, timed_out = [], False, False
    selector=selectors.DefaultSelector()
    selector.register(p.stdout, selectors.EVENT_READ)
    deadline=time.monotonic()+seconds
    try:
        while p.poll() is None:
            for key,_ in selector.select(0.1):
                data=os.read(key.fd,65536)
                if data: chunks.append(data)
            if stop and stop.encode() in b''.join(chunks):
                stopped=True
                break
            if time.monotonic()>=deadline:
                timed_out=True
                break
    finally:
        if p.poll() is None: p.kill()
        p.wait()
        chunks.append(p.stdout.read())
        selector.close()
        p.stdout.close()
    return p.returncode, b''.join(chunks).decode(errors='replace'), stopped, timed_out

results=[]
for c in cases:
    label=c['label']
    result=dict(c)
    try:
        (root/c['rel']/'build').mkdir(exist_ok=True)
        build=['make','-s','-C',str(root/c['rel']),'-j8',*flags,
               'DST_DIR='+str(out/'objects'/label),*c['extra'],'insert-arg']
        with (out/(label+'.build.log')).open('w') as f:
            p=subprocess.run(build,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=240)
        assert p.returncode==0, 'build failed: '+str(out/(label+'.build.log'))
        binary=root/c['rel']/'build'/(c['name']+'-riscv32-nemu.bin')
        command=['stdbuf','-o0','-e0',str(root/'nemu/build/riscv32-nemu-interpreter'),'-b',str(binary)]
        code,log,stopped,timed_out=run_guest(command,c['timeout'],c['marker'] if c['mode']=='exec' else None)
        (out/(label+'.run.log')).write_text(log)
        result.update(command=command,build_command=build,code=code,stopped_at_marker=stopped,
                      timed_out=timed_out,image_sha256=hashlib.sha256(binary.read_bytes()).hexdigest())
        if c['mode']=='invalid':
            assert code!=0 and not timed_out and 'EXPECT_INVALID_' in log and c['marker'] in log
            assert 'invalid mapping was accepted' not in log
            result['outcome']='expected assertion'
        else:
            assert not any(s in log for s in ['HIT BAD TRAP','ABORT','Assertion fail','Invalid Sv32','invalid opcode'])
            assert c['marker'] in log
            if c['mode']=='finite':
                assert code==0 and not timed_out and 'HIT GOOD TRAP' in log
                result['outcome']='GOOD TRAP'
            elif c['mode']=='exec':
                counts=list(map(int,re.findall(r'argv\[1\] = (\d+)',log)))
                assert stopped and counts[:20]==list(range(1,21))
                result['outcome']='stopped after exec counter 20'
            elif c['mode']=='yield':
                runs=re.findall(r'[AB]{8,}',log)
                assert timed_out and any('A' in run and 'B' in run for run in runs)
                result['outcome']='bounded observation of A/B progress'
            else:
                assert timed_out and log.count('Loaded segment 0: vaddr=0x40000000')==4
                result['outcome']='bounded four-process boot with hello progress'
        result['passed']=True
        print(label, 'PASS', result['outcome'], flush=True)
    except Exception as e:
        result.update(passed=False,error=str(e))
        print(label, 'FAIL', str(e), flush=True)
    (out/(label+'.json')).write_text(json.dumps(result,indent=2))
    results.append(result)
summary=dict(passed=sum(r['passed'] for r in results),total=len(results),results=results)
(out/'oj-regression-summary.json').write_text(json.dumps(summary,indent=2))
assert summary['passed']==summary['total'], 'see oj-regression-summary.json'
print('PA4_REGRESSION_PASS:',summary['passed'],'/',summary['total'],flush=True)
