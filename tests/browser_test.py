"""Optional Playwright offline DOM integration harness.
The browser is supplied local HTML/CSS/JS; the Python transport talks to a fresh C++ server.
This tests UI interactions and real HTTP API behavior, not direct browser-to-localhost navigation.
Install playwright and its Chromium browser only if you want to run this test.
"""
import os, sys, socket, json, time, subprocess, urllib.request, urllib.error
from pathlib import Path
from playwright.sync_api import sync_playwright, expect
root=Path(__file__).resolve().parents[1]
exe=Path(sys.argv[1] if len(sys.argv)>1 else ('payfix.exe' if sys.platform=='win32' else 'payfix')).resolve()
with socket.socket() as sock:
    sock.bind(('127.0.0.1',0)); port=sock.getsockname()[1]
p=subprocess.Popen([str(exe),str(port)],cwd=root,stdout=subprocess.DEVNULL)
base=f'http://127.0.0.1:{port}'
def transport(path,method,body,headers):
    if not path.startswith('/api/'): raise ValueError('Only local test API paths allowed')
    req=urllib.request.Request(base+path,data=body.encode() if method=='POST' else None,method=method,headers=headers)
    try:
        with urllib.request.urlopen(req,timeout=5) as r:return {'status':r.status,'data':json.load(r)}
    except urllib.error.HTTPError as e:return {'status':e.code,'data':json.load(e)}
try:
    for _ in range(50):
        try:
            with urllib.request.urlopen(base+'/api/state',timeout=1): pass
            break
        except OSError: time.sleep(.1)
    else: raise RuntimeError('Test server did not start')
    with sync_playwright() as pw:
        opts={'headless':True}
        if os.environ.get('PAYFIX_CHROMIUM'): opts['executable_path']=os.environ['PAYFIX_CHROMIUM']
        if hasattr(os,'geteuid') and os.geteuid()==0: opts['args']=['--no-sandbox']
        browser=pw.chromium.launch(**opts)
        page=browser.new_page(viewport={'width':1440,'height':960});errors=[];page.on('pageerror',lambda e:(errors.append(str(e)),print('BROWSER ERROR',e,flush=True)))
        page.set_content('<html><head><meta charset="UTF-8"><style>'+(root/'web/styles.css').read_text()+'</style></head><body><div id="app"></div><div id="toast" role="status"></div></body></html>')
        page.expose_function('testTransport',transport)
        page.evaluate('''()=>{const make=()=>{const m=new Map();return {getItem:k=>m.get(k)||null,setItem:(k,v)=>m.set(k,v),removeItem:k=>m.delete(k)}};Object.defineProperty(window,'sessionStorage',{value:make()});Object.defineProperty(window,'localStorage',{value:make()});window.fetch=async(path,opt={})=>{const r=await window.testTransport(path,opt.method||'GET',opt.body?.toString()||'',opt.headers||{});return {ok:r.status>=200&&r.status<300,json:async()=>r.data};};window.confirm=()=>true;window.URL.createObjectURL=b=>{window.exportBlob=b;return 'blob:test'};window.URL.revokeObjectURL=()=>{};HTMLAnchorElement.prototype.click=function(){window.exportName=this.download};}''')
        page.add_script_tag(content=(root/'web/app.js').read_text())
        expect(page.get_by_role('heading',name='Welcome back.')).to_be_visible();page.locator('#user').fill('demo');page.locator('#password').fill('payfix');page.locator('#login-form button').click();expect(page.get_by_role('heading',name='Complaint activity')).to_be_visible();print('PASS login / dashboard',flush=True)
        page.locator('a[href="#register"]').click();page.locator('#customer').fill('Demo Customer');page.locator('#txnId').fill('txn-test');page.locator('#amount').fill('12345.67');page.locator('#issue').select_option('ATM cash not dispensed');page.locator('#urgency').select_option('urgent');page.locator('#register-form button[type=submit]').click();expect(page.locator('.detail-summary')).to_contain_text('PF-1013');expect(page.locator('.detail-grid')).to_contain_text('12,345.67');print('PASS registration / details / PKR',flush=True)
        page.locator('a[href="#complaints"]').click();page.locator('#text-filter').fill('Demo Customer');expect(page.locator('#filtered-table tbody tr')).to_have_count(1);page.locator('#status-filter').select_option('Resolved');expect(page.get_by_role('heading',name='No matching complaints')).to_be_visible();page.get_by_role('button',name='Clear',exact=True).click();expect(page.locator('#filtered-table tbody tr')).to_have_count(13);print('PASS listing / filters',flush=True)
        page.locator('a[href="#queue"]').click();expect(page.locator('.quick-strip')).to_contain_text('PF-1008');page.get_by_role('button',name='Process next',exact=True).click();expect(page.locator('.quick-strip')).to_contain_text('PF-1011');expect(page.locator('[data-queue-id="1008"]')).to_have_count(0);print('PASS urgent-first processing',flush=True)
        page.locator('a[href="#search"]').click();page.locator('#search-id').fill('PF-1008');page.locator('#search-form button').click();expect(page.locator('#search-result')).to_contain_text('Under Review',timeout=8000);expect(page.locator('.tree-node.found')).to_have_attribute('data-node-id','1008');page.get_by_role('button',name='View complaint',exact=True).click();expect(page.locator('#resolve-form')).to_be_visible();page.locator('#note').fill('Simulated refund approved after review.');page.locator('#resolve-form button').click();expect(page.locator('.detail-summary')).to_contain_text('Resolved');page.get_by_role('button',name='Undo',exact=True).click();expect(page.locator('.detail-summary')).to_contain_text('Under Review');page.get_by_role('button',name='Undo',exact=True).click();expect(page.locator('.detail-summary')).to_contain_text('Registered');expect(page.get_by_text('Undo: Under Review to Registered')).to_be_visible();print('PASS BST animation / resolution / two undo actions',flush=True)
        page.locator('a[href="#search"]').click();page.locator('#hash-txn').fill('txn-test');page.locator('#hash-form button').click();expect(page.locator('#hash-result')).to_contain_text('PF-1013');expect(page.locator('.hash-node.hash-match')).to_contain_text('TXN-TEST');page.locator('#hash-txn').fill('missing-ref');page.locator('#hash-form button').click();expect(page.locator('#hash-result')).to_contain_text('No complaint found');print('PASS transaction hash lookup / miss',flush=True)
        page.locator('a[href="#queue"]').click();expect(page.locator('.quick-strip')).to_contain_text('PF-1008');page.locator('a[href="#dsa"]').click();expect(page.locator('.nodes-row .node-box')).to_have_count(13);page.get_by_role('button',name='Binary search tree',exact=True).click();expect(page.locator('.tree-node')).to_have_count(13);page.get_by_role('button',name='FIFO queues',exact=True).click();expect(page.locator('.node-box')).to_have_count(7);page.get_by_role('button',name='Status stack',exact=True).click();page.locator('#stack-id').select_option('1002');expect(page.locator('.stack-block')).to_have_count(2);print('PASS linked list / BST / FIFO / stack views',flush=True)
        page.get_by_role('button',name='Insertion sort',exact=True).click();expect(page.get_by_role('button',name='Next pass')).to_be_enabled();page.get_by_role('button',name='Next pass').click();expect(page.get_by_text('Pass 1 of 12')).to_be_visible();page.get_by_role('button',name='Play',exact=True).click();expect(page.get_by_text('Pass 12 of 12 · Complete')).to_be_visible(timeout=14000);page.get_by_role('button',name='Reset',exact=True).click();expect(page.get_by_text('Pass 0 of 12')).to_be_visible();print('PASS insertion sort play / step / reset',flush=True)
        page.locator('a[href="#reports"]').click();expect(page.locator('#report-body tbody tr')).to_have_count(13);expect(page.locator('#report-body tbody tr').first).to_contain_text('PF-1008');page.get_by_role('button',name='Export CSV').click();assert page.evaluate('window.exportName')=='PayFix-Amount-Report.csv';assert '12345.67' in page.evaluate('window.exportBlob.text()');print('PASS sorted report / CSV content',flush=True)
        page.locator('a[href="#settings"]').click();page.locator('#reduce-motion').check();page.get_by_role('button',name='Reset demonstration').click();expect(page.locator('#toast')).to_contain_text('Sample data restored');page.locator('a[href="#dashboard"]').click();expect(page.locator('.stat-number').first).to_have_text('12');page.get_by_role('button',name='Sign out').click();expect(page.get_by_role('heading',name='Welcome back.')).to_be_visible();print('PASS settings / reset / sign out',flush=True)
        page.set_viewport_size({'width':390,'height':844});page.get_by_role('button',name='Explore with demo account').click();expect(page.get_by_role('heading',name='Complaint activity')).to_be_visible();page.get_by_role('button',name='Open menu').click();expect(page.locator('.sidebar')).to_have_class('sidebar open');page.locator('a[href="#register"]').click();expect(page.locator('#register-form')).to_be_visible();width=page.evaluate('document.documentElement.scrollWidth');assert width<=390,width;print('PASS mobile navigation / no document overflow',flush=True)
        print('JS ERRORS:',errors,flush=True);assert not errors
        browser.close()
finally:
    p.terminate();p.wait(timeout=5)
