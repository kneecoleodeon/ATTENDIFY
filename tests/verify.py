"""Compile and run the six suites and integration checks outside the project."""
from pathlib import Path
from tempfile import TemporaryDirectory
from datetime import datetime, timezone
import os, subprocess, sys, shutil

root=Path(__file__).resolve().parents[1]
if not __debug__ or os.getenv('PYTHONOPTIMIZE'):
    raise SystemExit('Run with Python assertions enabled.')
gcc=shutil.which('gcc')
if not gcc and os.name=='nt':
    for parent in [Path.home(),Path(os.environ.get('ProgramFiles','C:/Program Files'))]:
        path=parent/'CodeBlocks/MinGW/bin/gcc.exe'
        if path.is_file():
            gcc=str(path)
            os.environ['PATH']=str(path.parent)+os.pathsep+os.environ['PATH']
            break
if not gcc:
    raise SystemExit('GCC is required. Add it to PATH.')
(root/'results').mkdir(exist_ok=True)
report=root/'results/test_report.txt'
sources=sorted((root/'src').glob('*.c'))
suitefiles=sorted((root/'tests').glob('test_*.c'))
suffix='.exe' if os.name=='nt' else ''
with TemporaryDirectory() as tmp, report.open('w',encoding='utf-8') as log:
    wd=Path(tmp)
    def record(line):
        print(line)
        print(line,file=log,flush=True)
    def run(*args,quiet=False):
        p=subprocess.run(list(map(str,args)),cwd=wd,text=True,capture_output=True,timeout=180)
        if p.returncode:
            record(p.stdout+p.stderr)
            raise RuntimeError(f'{Path(args[0]).name} exited with {p.returncode}')
        if not quiet and p.stdout: record(p.stdout.rstrip())
        return p.stdout
    def compile_one(name,*src):
        out=wd/(name+suffix)
        run(gcc,*flags,*src,'-o',out)
        return out
    record('ATTENDIFY  |  Automated verification  |  '+datetime.now(timezone.utc).isoformat(timespec='seconds'))
    try:
        record('GCC '+run(gcc,'-dumpfullversion',quiet=True).strip()+'  C99, -O2, -Wall, -Wextra, -Wpedantic, -Werror')
        # Rubric 1 - Compile the C sources with warnings treated as errors.
        flags=['-std=c99','-O2','-Wall','-Wextra','-Wpedantic','-Werror','-I',root/'include']
        units=[]
        for src in sources:
            obj=wd/(src.stem+'.o')
            run(gcc,*flags,'-c',src,'-o',obj)
            if src.stem!='main': units.append(obj)
        app=compile_one('attendify',wd/'main.o',*units)
        assert len(suitefiles)==6
        for test in suitefiles:
            record('\n'+test.stem)
            run(compile_one(test.stem,test,*units))
        record('\nAll six C suites passed. Invalid inputs in test_integration are intentional.')
        run(app,'--test')
        run(app,'--demo')
        check=run(compile_one('report_checks',root/'report_checks.c',*units))
        assert check.strip()==(root/'docs/report_checks.txt').read_text().strip()
        record('PASS  Supplemental verification matches the report evidence.')
        for script in ('check_io.py','check_streaks.py'):
            run(sys.executable,root/'tests'/script,app)
        # Rubric 2 - Audit allocations during the test and demo runs.
        audit=compile_one('audit','-DUSE_MEM_AUDIT',*sources,root/'tests/mem_audit.c')
        for flag in ('--test','--demo'):
            trace=run(audit,flag,quiet=True)
            record(flag+' '+trace.strip().splitlines()[-1])
        record('PASS  All automated checks finished successfully.')
    except Exception as e:
        record('FAIL  '+repr(e))
        raise
