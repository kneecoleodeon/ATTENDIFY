"""Optional integration check. Run python tests/check_streaks.py after building."""
from pathlib import Path
from tempfile import TemporaryDirectory
from datetime import date, timedelta
import csv
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
exe = Path(sys.argv[1]).resolve() if len(sys.argv)>1 else next(
    root/f for f in ['attendify.exe','attendance_tracker','attendance_tracker.exe'] if (root/f).is_file())

with TemporaryDirectory() as temp:
    wd=Path(temp)
    (wd/'data').mkdir()
    (wd/'results').mkdir()
    def run(*args, text=''):
        return subprocess.run([str(exe),*args],cwd=wd,input=text,text=True,capture_output=True,
                              check=True,timeout=60).stdout
    def check_menu(rows, expected):
        (wd/'data/attendance.txt').write_text(rows)
        text=run(text="5\n261-00006\n8\nn\n")
        assert 'Student 261-00006 timeline' in text, text
        assert '  MATCH' in text and 'MISMATCH' not in text, text
        for method in ('Divide and conquer','Greedy'):
            match=re.search(r'^\s*'+method+r'\s+(\d+)\s+(\d+|-)\s+(\d+|-)\s*$',text,re.M)
            assert match and match.groups()==expected, text
    check_menu((root/'data/attendance.txt').read_text(),('2','8','9'))
    for s,answer in [('PAAAPAAAP',('3','1','3')),('PPAAAALP',('4','2','5')),
                     ('PPL',('0','-','-')),('P'*288+'A'*12,('12','288','299'))]:
        rows=['261-00006|Example|ITE14|'+(date(2026,1,1)+timedelta(days=i)).strftime('%Y%m%d')+'|'+v+'\n'
              for i,v in enumerate(s)]
        check_menu(''.join(reversed(rows)),answer)
    print('PASS   Sample, tie, midpoint crossing, no absences and 300 sessions in reverse order')
    same_date_rows = [
        '261-00006|Example|ITE14|20260121|A\n',
        '261-00006|Example|ITE14|20260122|A\n',
        '261-00006|Example|MATH|20260122|P\n',
    ]
    for order in (same_date_rows, reversed(same_date_rows)):
        (wd/'data/attendance.txt').write_text(''.join(order))
        # Menu 3 opens the sorting submenu, where option 4 runs heap sort.
        text = run(text='5\n261-00006\n3\n4\n6\n5\n261-00006\n8\nn\n')
        assert 'heap_sort completed' in text, text
        assert re.findall(r'timeline \(3 sessions\): "([PAL]+)"', text) == ['AAP', 'AAP'], text
        for method in ('Divide and conquer', 'Greedy'):
            assert re.findall(r'^\s*' + method + r'\s+(\d+)\s+(\d+)\s+(\d+)\s*$',
                              text, re.M) == [('2', '0', '1')] * 2, text
        assert text.count('  MATCH') == 2, text
    print('PASS   Same-date streak stays AAP with length 2 at indices 0-1 before and after heap sort')
    run('--bench-streaks')
    with (wd/'results/dc_vs_greedy.csv').open() as f:
        rows=list(csv.DictReader(f))
    with (root/'docs/evidence/dc_vs_greedy.csv').open() as f:
        evidence=list(csv.DictReader(f))
    assert len(rows)==len(evidence)==10
    for row,saved in zip(rows,evidence):
        assert row['pattern']==saved['pattern'] and row['n']==saved['n']
        assert row['match']==saved['match']=='1'
        for suffix in ['max_len','start','end']:
            assert row['dc_'+suffix]==row['greedy_'+suffix]==saved['dc_'+suffix]==saved['greedy_'+suffix]
        assert int(row['dc_max_len'])==int(row['dc_end'])-int(row['dc_start'])+1
    print('PASS   All ten reruns agree on length, start and end with the report evidence')
