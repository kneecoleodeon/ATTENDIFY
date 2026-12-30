"""Run after building. Each scenario uses a private directory."""
from pathlib import Path
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parents[1]/'attendify.exe'
with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    (root/'data').mkdir()
    f = root/'data/attendance.txt'
    def run(keys, success=True):
        out = subprocess.run([str(exe)],cwd=root,input=keys,text=True,capture_output=True,timeout=8)
        assert (out.returncode==0)==success, (out.returncode,out.stdout,out.stderr)
        return out.stdout
    good = b'44|One|ITE14|20260122|A\n'
    run('8\ny\n',False)
    assert not f.exists()
    for bad in [b'45|Two|ITE14|20260229|P',b'45|Two|ITE14|20260201|Aextra',good,
                b'45|Two|ITE14|20260201|A\x00',b'X'*400]:
        f.write_bytes(good+bad)
        run('8\ny\n',False)
        assert f.read_bytes()==good+bad
    print('PASS  Missing file, bad dates, trailing characters, duplicates, NUL and long rows.')
    f.write_text('# empty\n')
    assert 'Loaded 0 attendance' in run('8\ny\n')
    assert len(f.read_text().splitlines())==1
    f.write_bytes(good)
    q = run('1\n2\n44\nOne\nITE14\n20260122\nA\n2\n45\nTwo\nITE14\n20260201\nX\n6\n8\ny\n')
    assert 'Invalid status' in q and 'Cannot add' in q
    assert f.read_text().splitlines()[1:]==[good.decode().strip()]
    print('PASS  Empty roster stays empty. Duplicate and invalid status cannot alter attendance.')
    f.write_bytes(good)
    run('1\n2\n44\nOne\nITE14\n20260123\na\n6\n8\ny\n')
    assert 'MATCH' in run('5\n44\n8\nn\n')
    assert f.read_text().splitlines()[-1].endswith('20260123|A')
    scratch=root/'data/attendance.txt.new'
    scratch.write_text('existing file')
    before=f.read_bytes()
    run('8\ny\n',False)
    assert scratch.read_text()=='existing file' and f.read_bytes()==before
    print('PASS  Lowercase input, save, reload and protection on failed save.')
    scratch.unlink()

    # The target course is second in file order and shares the same student and date.
    math = '44|One|MATH|20260122|P'
    f.write_bytes(good + (math + '\n').encode('ascii'))
    not_found = run('1\n4\n44\n20260122\nOTHER\n6\n8\ny\n')
    assert 'Record not found.' in not_found
    assert f.read_text().splitlines()[1:] == [good.decode().strip(), math]

    rejected = run('1\n3\n44\n20260122\nMATH\n44\nOne\nITE14\n20260122\nL\n6\n8\ny\n')
    assert 'Record missing, invalid or duplicate.' in rejected
    assert f.read_text().splitlines()[1:] == [good.decode().strip(), math]

    updated = run('1\n3\n44\n20260122\nMATH\n44\nOne\nMATH\n20260122\nL\n6\n8\ny\n')
    assert 'Record updated.' in updated
    assert f.read_text().splitlines()[1:] == [good.decode().strip(), '44|One|MATH|20260122|L']

    deleted = run('1\n4\n44\n20260122\nMATH\n6\n8\ny\n')
    assert 'Record deleted.' in deleted
    assert f.read_text().splitlines()[1:] == [good.decode().strip()]
    print('PASS  Same-date course update and delete, missing course, and duplicate update.')

    # Dashed and compact forms share one key. Legacy numeric IDs round-trip above.
    f.write_text('241-00000|First|ITE14|20260122|A\n25100123|Second|ITE14|20260122|P\n')
    added = run('1\n2\n261-006\n261-00006\nThird\nITE14\n20260122\nA\n6\n8\ny\n')
    assert 'Invalid student ID' in added and 'Record added.' in added
    assert f.read_text().splitlines()[1:] == [
        '241-00000|First|ITE14|20260122|A',
        '251-00123|Second|ITE14|20260122|P',
        '261-00006|Third|ITE14|20260122|A',
    ]
    searched = run('2\n2\n241-00000\n3\n25100123\n6\n4\n1\n261-00006\n4\n8\nn\n')
    assert searched.count('Found at index') == 2 and 'Found in' in searched
    assert all(id in searched for id in ('241-00000', '251-00123', '261-00006'))
    edited = run('1\n3\n261-00006\n20260122\nITE14\n26100006\nThird\nITE14\n20260122\nL\n'
                 '4\n261-00006\n20260122\nITE14\n6\n8\ny\n')
    assert 'Record updated.' in edited and 'Record deleted.' in edited
    assert len(f.read_text().splitlines()) == 3
    print('PASS  Dashed IDs support import, save, search, lookup, update and delete.')
