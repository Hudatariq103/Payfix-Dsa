"""Optional smoke test: starts an isolated PayFix server, using only Python stdlib."""
import json
import socket
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
exe = Path(sys.argv[1] if len(sys.argv) > 1 else ('payfix.exe' if sys.platform == 'win32' else 'payfix')).resolve()
with socket.socket() as sock:
    sock.bind(('127.0.0.1', 0))
    port = sock.getsockname()[1]
base = f'http://127.0.0.1:{port}'
server = subprocess.Popen([str(exe), str(port)], cwd=ROOT, stdout=subprocess.DEVNULL)
passed = 0


def request(path, data=None, extra=None, headers=True):
    h = {'X-PayFix-Request': '1', 'Content-Type': 'application/x-www-form-urlencoded'} if headers and data is not None else {}
    h.update(extra or {})
    req = urllib.request.Request(base + path, data=urllib.parse.urlencode(data).encode() if data is not None else None, headers=h)
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status, resp.read(), resp.headers
    except urllib.error.HTTPError as e:
        return e.code, e.read(), e.headers


def api(path, data=None, extra=None, headers=True):
    status, body, _ = request('/api/' + path, data, extra, headers)
    return status, json.loads(body)


def check(condition, title):
    global passed
    assert condition, title
    passed += 1
    print('PASS:', title)


def snapshot():
    status, s = api('state')
    assert status == 200
    return s


def complaint(s, cid):
    return next(c for c in s['complaints'] if c['id'] == cid)


def invariant(s):
    ids = [c['id'] for c in s['complaints']]
    q = s['urgentQueue'] + s['routineQueue']
    registered = [c['id'] for c in s['complaints'] if c['status'] == 'Registered']
    assert len(set(ids)) == len(ids)
    assert sorted(ids) == s['inOrder']
    assert sorted(q) == sorted(registered) and len(q) == len(set(q))
    assert s['urgentQueue'] == sorted(s['urgentQueue']) and s['routineQueue'] == sorted(s['routineQueue'])
    assert all(complaint(s, i)['urgent'] for i in s['urgentQueue'])
    assert all(not complaint(s, i)['urgent'] for i in s['routineQueue'])

try:
    for _ in range(50):
        try:
            s = snapshot()
            break
        except (OSError, urllib.error.URLError):
            time.sleep(.1)
    else:
        raise RuntimeError('Test server did not start')
    check(len(s['complaints']) == 12, 'Seed dataset')
    for path, marker in [('/', b'PayFix'), ('/styles.css', b':root'), ('/app.js', b'function')]:
        status, body, h = request(path)
        check(status == 200 and marker in body and h.get('Content-Security-Policy'), 'Static asset ' + path)
    check(request('/unknown')[0] == 404, 'Static file whitelist')
    check(api('state', extra={'Host':'evil.example'})[0] == 403, 'Non-local Host rejected')
    check(api('process', {}, headers=False)[0] == 403, 'Mutation requires custom request header')
    check(api('process', {}, extra={'Origin':'http://evil.example'})[0] == 403, 'Cross-origin mutation rejected')
    check(api('process')[0] == 404, 'GET cannot process cases')
    invariant(s)
    form = dict(customer='Test Customer', txnId='txn-qa', amount='1250.99', issue='Duplicate charge', urgency='routine')
    check(api('register', {**form, 'amount':'-10'})[0] == 400, 'Negative amount rejected')
    check(api('register', {**form, 'issue':'invalid'})[0] == 400, 'Invalid issue rejected')
    code, r = api('register', form)
    cid = r['id']
    check(code == 201 and cid == 1013 and complaint(snapshot(), cid)['amountPaisa'] == 125099, 'Register exact currency amount and ID')
    # The hash index is an additional lookup, not the BST or a list scan.
    def hash_bucket(key):
        h = 0
        for ch in key.upper():
            h = (h * 31 + ord(ch)) % 101
        return h
    def lookup(key):
        return api('transaction?' + urllib.parse.urlencode({'txnId': key}))
    code, h = lookup('  txn-qa  ')
    check(code == 200 and h['key'] == 'TXN-QA' and h['bucket'] == hash_bucket('TXN-QA') and [c['id'] for c in h['matches']] == [cid], 'Hash lookup normalizes key and indexes new complaint')
    check([c['id'] for c in lookup('TXN-5248')[1]['matches']] == [1008], 'Hash index includes seeded complaints')
    check(lookup('unknown-reference')[1]['matches'] == [], 'Hash lookup miss')
    check(lookup('bad reference')[0] == 400, 'Hash key validation')
    check(api('resolve', {'id':cid,'outcome':'Resolved','note':'Bad transition'})[0] == 400, 'Registered case cannot bypass queue')
    code, r = api('process', {})
    first = r['id']
    check(code == 200 and first == 1008 and complaint(snapshot(), first)['status'] == 'Under Review', 'Process urgent front first')
    _, found = api('search?id=PF-1008')
    check(found['found'] and found['path'][-1] == first and len(found['path']) == found['comparisons'], 'BST actual trace')
    check(not api('search?id=PF-9999')[1]['found'], 'BST search miss')
    check(api('resolve', {'id':first,'outcome':'Resolved','note':' '})[0] == 400, 'Resolution note required')
    check(api('resolve', {'id':first,'outcome':'Resolved','note':'QA simulated approval'})[0] == 200, 'Resolve under review')
    check(api('undo', {'id':first})[0] == 200 and complaint(snapshot(), first)['status'] == 'Under Review', 'Undo resolution')
    check(api('undo', {'id':first})[0] == 200 and snapshot()['urgentQueue'][0] == first, 'Undo returns case to FIFO front')
    check(api('undo', {'id':first})[0] == 400, 'Reject empty stack pop')
    s = snapshot(); invariant(s)
    check(any('Undo:' in e['action'] for e in complaint(s, first)['audit']), 'Audit preserved after undo')
    _, report = api('report?trace=1')
    expected = sorted(s['complaints'], key=lambda c: -c['amountPaisa'])
    check(report['order'] == [c['id'] for c in expected] and report['frames'][-1]['order'] == report['order'], 'Stable report and actual sort snapshots')
    check(snapshot()['inOrder'] == s['inOrder'] and [c['id'] for c in snapshot()['complaints']] == [c['id'] for c in s['complaints']], 'Sorting preserves original structures')
    while snapshot()['urgentQueue'] or snapshot()['routineQueue']:
        st = snapshot(); next_id = (st['urgentQueue'] or st['routineQueue'])[0]
        assert api('process', {})[1]['id'] == next_id
        invariant(snapshot())
    check(api('process', {})[0] == 400, 'Queues drain safely; empty process rejected')
    check(api('reset', {})[0] == 200 and len(snapshot()['complaints']) == 12, 'Demo reset')
    invariant(snapshot())
    collision = next('COLLIDE-'+str(i) for i in range(1000) if hash_bucket('COLLIDE-'+str(i)) == hash_bucket('TXN-QA'))
    first_id = api('register', form)[1]['id']
    other_id = api('register', {**form, 'txnId':collision})[1]['id']
    duplicate_id = api('register', form)[1]['id']
    h = lookup('TXN-QA')[1]
    check({c['id'] for c in h['matches']} == {first_id, duplicate_id} and any(n['id']==other_id and not n['match'] for n in h['chain']) and h['comparisons']==len(h['chain']), 'Separate chaining distinguishes collisions and returns duplicate keys')
    check([c['id'] for c in lookup(collision)[1]['matches']] == [other_id], 'Colliding key remains independently searchable')
    api('reset', {})
    check(lookup('TXN-QA')[1]['matches'] == [] and lookup('TXN-5248')[1]['matches'][0]['id']==1008, 'Reset rebuilds hash index')
    print(f'ALL {passed} HTTP TESTS PASSED')
finally:
    server.terminate()
    server.wait(timeout=5)
