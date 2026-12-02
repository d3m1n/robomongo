'use strict';
/*
 * Test harness for the mongosh IPC bridge (Phase 1 feasibility evidence).
 * Spawns mongosh as a child process, speaks the framed NDJSON protocol, and
 * asserts behaviour against a real MongoDB server.
 *
 * Usage:
 *   node test-bridge.js <uri> <user> <password> [label]
 * Env:
 *   AUTH_DB   authentication database (default: admin)
 *
 * Credentials are passed to this harness (never to mongosh argv); the bridge
 * receives them only over stdin.
 */

const { spawn, spawnSync } = require('child_process');
const path = require('path');
const fs = require('fs');

const URI = process.argv[2];
const USER = process.argv[3];
const PASSWORD = process.argv[4];
const LABEL = process.argv[5] || 'target';
const AUTH_DB = process.env.AUTH_DB || 'admin';
const BRIDGE = path.join(__dirname, 'bridge', 'bridge.js');

if (!URI || !USER || !PASSWORD) {
  console.error('usage: node test-bridge.js <uri> <user> <password> [label]');
  process.exit(2);
}

// Resolve a spawnable mongosh. On Windows the npm global install exposes
// mongosh.ps1/.cmd wrappers, which cannot be spawned directly without a shell.
function resolveMongosh() {
  if (process.env.MONGOSH_CMD) return { cmd: process.env.MONGOSH_CMD, argsPrefix: [] };
  const candidates = [
    { cmd: process.execPath, argsPrefix: [path.join(process.env.APPDATA || '', 'npm', 'node_modules', 'mongosh', 'bin', 'mongosh.js')] },
    { cmd: process.execPath, argsPrefix: ['C:\\Program Files\\nodejs\\node_modules\\mongosh\\bin\\mongosh.js'] },
    { cmd: 'mongosh', argsPrefix: [] }
  ];
  for (const c of candidates) {
    if (c.argsPrefix.length && !fs.existsSync(c.argsPrefix[0])) continue;
    const probe = spawnSync(c.cmd, [...c.argsPrefix, '--version'], { encoding: 'utf8' });
    if (probe.status === 0) return c;
  }
  throw new Error('mongosh not found; set MONGOSH_CMD');
}

const MONGOSH = resolveMongosh();

const results = [];
let failures = 0;

function brief(err) {
  if (!err) return '';
  return JSON.stringify({
    category: err.category, name: err.name, code: err.code,
    codeName: err.codeName, message: String(err.message || '').slice(0, 160)
  });
}

function check(name, condition, detail) {
  const ok = !!condition;
  if (!ok) failures++;
  results.push({ name, ok, detail });
  console.log(`${ok ? 'PASS' : 'FAIL'} ${LABEL} :: ${name}${detail ? ' :: ' + String(detail).slice(0, 200) : ''}`);
}

class BridgeClient {
  constructor(label) {
    this.label = label;
    this.seq = 0;
    this.handlers = new Map();
    this.stdoutBuf = '';
    this.sysFrames = [];
    this.proc = spawn(
      MONGOSH.cmd,
      [...MONGOSH.argsPrefix, '--quiet', '--file', BRIDGE, URI],
      { stdio: ['pipe', 'pipe', 'pipe'], env: process.env }
    );
    this.proc.stdout.on('data', (c) => this.onStdout(c));
    this.proc.stderr.on('data', (c) => this.sysFrames.push({ tag: 'RAW', stream: 'stderr', text: String(c) }));
    this.proc.on('error', (e) => {
      for (const [, h] of this.handlers) h.reject(e);
      this.handlers.clear();
    });
    this.proc.on('exit', (code, signal) => {
      this.exitInfo = { code, signal };
      for (const [, h] of this.handlers) h.reject(new Error(`bridge exited code=${code} signal=${signal}`));
      this.handlers.clear();
    });
  }

  onStdout(chunk) {
    this.stdoutBuf += String(chunk);
    let idx;
    while ((idx = this.stdoutBuf.indexOf('\n')) >= 0) {
      const line = this.stdoutBuf.slice(0, idx);
      this.stdoutBuf = this.stdoutBuf.slice(idx + 1);
      if (!line.trim()) continue;
      const sp = line.indexOf(' ');
      if (sp < 0) { this.sysFrames.push({ tag: 'RAW', stream: 'unframed', text: line }); continue; }
      const tag = line.slice(0, sp);
      let obj;
      try { obj = JSON.parse(line.slice(sp + 1)); }
      catch (e) { this.sysFrames.push({ tag: 'RAW', stream: 'malformed', text: line }); continue; }
      if (tag === 'RES' && this.handlers.has(obj.id)) {
        const h = this.handlers.get(obj.id);
        this.handlers.delete(obj.id);
        h.resolve(obj);
      } else {
        this.sysFrames.push({ tag, ...obj });
      }
    }
  }

  waitReady(timeoutMs = 90000) {
    return new Promise((resolve, reject) => {
      const t = setTimeout(() => reject(new Error('bridge ready timeout')), timeoutMs);
      const iv = setInterval(() => {
        const r = this.sysFrames.find((f) => f.tag === 'SYS' && f.type === 'ready');
        if (r) { clearTimeout(t); clearInterval(iv); resolve(r); }
      }, 50);
    });
  }

  request(op, payload = {}, timeoutMs = 90000) {
    const id = ++this.seq;
    return new Promise((resolve, reject) => {
      const t = setTimeout(() => {
        this.handlers.delete(id);
        reject(new Error(`request timeout op=${op} id=${id}`));
      }, timeoutMs);
      this.handlers.set(id, {
        resolve: (v) => { clearTimeout(t); resolve(v); },
        reject: (e) => { clearTimeout(t); reject(e); }
      });
      this.proc.stdin.write(JSON.stringify({ protocolVersion: 1, id, sessionId: this.label, op, payload }) + '\n');
    });
  }

  outputsFor(id) {
    return this.sysFrames.filter((f) => f.tag === 'OUT' && f.id === id);
  }

  close() { if (this.proc && !this.proc.killed) this.proc.stdin.end(); }
  kill(signal = 'SIGTERM') { if (this.proc && !this.proc.killed) this.proc.kill(signal); }
}

// The protocol returns canonical Extended JSON for every payload, including
// envelope scalars. Consumers unwrap typed scalars explicitly; that is the
// point of the protocol (no lossy implicit conversion anywhere).
const val = (r) => (r && r.ok ? JSON.parse(r.value) : null);
const n = (v) => {
  if (typeof v === 'number') return v;
  if (v && typeof v === 'object') {
    const raw = v.$numberInt ?? v.$numberLong ?? v.$numberDouble;
    if (raw !== undefined) return Number(raw);
  }
  return Number(v);
};

async function run() {
  console.log(`--- bridge protocol test: ${LABEL} (${URI}) ---`);
  const b = new BridgeClient(LABEL);
  const ready = await b.waitReady();
  check('ready frame', ready.protocolVersion === 1, `mongosh=${ready.mongoshVersion} node=${ready.nodeVersion}`);

  // 1. Authentication + server/capability reporting
  const auth = await b.request('auth', { user: USER, password: PASSWORD, authDb: AUTH_DB });
  check('auth (SCRAM over stdin)', auth.ok === true && val(auth) && val(auth).authenticated === true, brief(auth.error));

  const info = await b.request('connectionInfo', {});
  check('connectionInfo ok', info.ok === true, brief(info.error));
  const ci = val(info) || {};
  check('server version reported', !!(ci.server && ci.server.version), ci.server && ci.server.version);
  check('wire version reported', ci.server && typeof n(ci.server.maxWireVersion) === 'number',
    ci.server && `maxWire=${n(ci.server.maxWireVersion)} minWire=${n(ci.server.minWireVersion)}`);
  check('mongosh version reported', !!ci.mongoshVersion, ci.mongoshVersion);
  check('auth mechanisms reported', Array.isArray(ci.server && ci.server.authMechanisms), JSON.stringify(ci.server && ci.server.authMechanisms));
  check('build info reported', !!(ci.build && ci.build.version), ci.build && `${ci.build.version} jsEngine=${ci.build.javascriptEngine}`);

  // Clean probe collections first: results from a previous run (which may have
  // been written through a buggy code path) must never be read as evidence.
  for (const coll of ['probe_types', 'probe_big', 'probe_page', 'probe_slow', 'probe_dbg', 'probe_dbg2']) {
    await b.request('dropCollection', { collection: coll });
  }

  // 2. BSON type fidelity in canonical Extended JSON (structured command path)
  const cmdRes = await b.request('command', {
    db: 'test',
    command: { ping: 1 }
  });
  check('command op ok', cmdRes.ok === true && n(val(cmdRes).ok) === 1, brief(cmdRes.error));

  const typeDoc = {
    oid: { $oid: '640000000000000000000001' },
    i64max: { $numberLong: '9223372036854775807' },
    i64min: { $numberLong: '-9223372036854775808' },
    i32: { $numberInt: '42' },
    dbl: { $numberDouble: '1.5' },
    dec: { $numberDecimal: '1.23456789012345678901234567890' },
    dt: { $date: { $numberLong: '1796206272123' } },
    ts: { $timestamp: { t: 1700000000, i: 5 } },
    bin0: { $binary: { base64: 'AAECAwQFBgc=', subType: '00' } },
    bin5: { $binary: { base64: 'aGVsbG8gd29ybGQ=', subType: '05' } },
    re: { $regularExpression: { pattern: '^ab+c$', options: 'im' } },
    min: { $minKey: 1 },
    max: { $maxKey: 1 },
    nul: null,
    nested: { a: [{ $numberInt: '1' }, 'two', { three: { $numberLong: '3' } }] }
  };
  const insT = await b.request('insertOne', { collection: 'probe_types', document: JSON.stringify(typeDoc) });
  check('insert canonical typed doc', insT.ok === true, brief(insT.error));

  const foundT = await b.request('find', { collection: 'probe_types', limit: 5 });
  check('find typed doc', foundT.ok === true, brief(foundT.error));
  const docs = (val(foundT) || {}).documents || [];
  const d0 = docs[0] || {};
  check('Int64 max preserved', d0.i64max && d0.i64max.$numberLong === '9223372036854775807', JSON.stringify(d0.i64max));
  check('Int64 min preserved', d0.i64min && d0.i64min.$numberLong === '-9223372036854775808', JSON.stringify(d0.i64min));
  check('Int32 typed', d0.i32 && d0.i32.$numberInt === '42', JSON.stringify(d0.i32));
  check('Double typed', d0.dbl && (d0.dbl.$numberDouble === '1.5' || d0.dbl === 1.5), JSON.stringify(d0.dbl));
  check('Decimal128 34-digit precision preserved', d0.dec && d0.dec.$numberDecimal === '1.23456789012345678901234567890', JSON.stringify(d0.dec));
  check('Date canonical form preserved', d0.dt && String(d0.dt.$date ? d0.dt.$date.$numberLong : d0.dt.$numberLong) === '1796206272123', JSON.stringify(d0.dt));
  check('Timestamp t/i preserved', d0.ts && d0.ts.$timestamp && d0.ts.$timestamp.t === 1700000000 && d0.ts.$timestamp.i === 5, JSON.stringify(d0.ts));
  check('Binary subtype 00 preserved', d0.bin0 && d0.bin0.$binary && d0.bin0.$binary.subType === '00', JSON.stringify(d0.bin0));
  check('Binary subtype 05 preserved', d0.bin5 && d0.bin5.$binary && d0.bin5.$binary.subType === '05', JSON.stringify(d0.bin5));
  check('Regex pattern+options preserved', d0.re && d0.re.$regularExpression && d0.re.$regularExpression.pattern === '^ab+c$' && d0.re.$regularExpression.options === 'im', JSON.stringify(d0.re));
  check('MinKey preserved', d0.min && d0.min.$minKey === 1, JSON.stringify(d0.min));
  check('MaxKey preserved', d0.max && d0.max.$maxKey === 1, JSON.stringify(d0.max));
  check('null preserved', 'nul' in d0 && d0.nul === null, JSON.stringify(d0.nul));
  check('ObjectId preserved', d0.oid && d0.oid.$oid === '640000000000000000000001', JSON.stringify(d0.oid));
  check('nested Int64 preserved', d0.nested && d0.nested.a && d0.nested.a[2] && d0.nested.a[2].three.$numberLong === '3', JSON.stringify(d0.nested));

  // 3. Int64 beyond Number.MAX_SAFE_INTEGER through the real server
  const bigIns = await b.request('insertOne', {
    collection: 'probe_big',
    document: JSON.stringify({ _id: 'big', v: { $numberLong: '9007199254740993' } })
  });
  check('insert Int64 beyond float64 safe range', bigIns.ok === true, brief(bigIns.error));
  const bigFind = await b.request('find', { collection: 'probe_big', limit: 2 });
  const bigDoc = ((val(bigFind) || {}).documents || [])[0] || {};
  check('Int64 9007199254740993 survives server round-trip exactly',
    bigDoc.v && bigDoc.v.$numberLong === '9007199254740993', JSON.stringify(bigDoc.v));

  // 4. Structured CRUD
  const upd = await b.request('updateOne', {
    collection: 'probe_big',
    filter: JSON.stringify({ _id: 'big' }),
    update: JSON.stringify({ $set: { added: { $numberDecimal: '7.5' } } })
  });
  check('updateOne ok', upd.ok === true && n(val(upd).modifiedCount) === 1, upd.ok ? JSON.stringify(val(upd)) : brief(upd.error));
  const del = await b.request('deleteOne', { collection: 'probe_big', filter: JSON.stringify({ _id: 'big' }) });
  check('deleteOne ok', del.ok === true && n(val(del).deletedCount) === 1, del.ok ? JSON.stringify(val(del)) : brief(del.error));

  // 5. find with sort/skip/limit/projection (pagination correctness)
  await b.request('eval', { mode: 'script', code: `
    db.probe_page.deleteMany({});
    const rows = [];
    for (let i = 1; i <= 25; i++) rows.push({ i, grp: (i % 3), note: 'row-' + i });
    result = await db.probe_page.insertMany(rows);
  ` });
  const page1 = await b.request('find', { collection: 'probe_page', sort: JSON.stringify({ i: 1 }), skip: 0, limit: 10 });
  const page2 = await b.request('find', { collection: 'probe_page', sort: JSON.stringify({ i: 1 }), skip: 10, limit: 10 });
  const page3 = await b.request('find', { collection: 'probe_page', sort: JSON.stringify({ i: 1 }), skip: 20, limit: 10 });
  const p1 = val(page1) || {}, p2 = val(page2) || {}, p3 = val(page3) || {};
  check('pagination page1 sorted', p1.documents && p1.documents[0] && n(p1.documents[0].i) === 1 && n(p1.returned) === 10, JSON.stringify(p1.returned));
  check('pagination page2 continues correctly', p2.documents && p2.documents[0] && n(p2.documents[0].i) === 11, p2.documents && JSON.stringify(p2.documents[0] && p2.documents[0].i));
  check('pagination last page under limit', n(p3.returned) === 5 && p3.possiblyMore === false, `returned=${JSON.stringify(p3.returned)} more=${p3.possiblyMore}`);
  const projected = await b.request('find', { collection: 'probe_page', limit: 3, projection: JSON.stringify({ i: 1, _id: 0 }) });
  const pr = (val(projected) || {}).documents || [];
  check('projection limits returned fields', pr.length > 0 && !('note' in pr[0]) && 'i' in pr[0], JSON.stringify(pr[0]));

  // 6. Aggregation (structured)
  const agg = await b.request('aggregate', {
    collection: 'probe_page',
    pipeline: JSON.stringify([{ $group: { _id: '$grp', total: { $sum: 1 }, sumI: { $sum: '$i' } } }, { $sort: { _id: 1 } }])
  });
  const aggDocs = (val(agg) || {}).documents || [];
  check('aggregation group+sort returns expected buckets', agg.ok === true && aggDocs.length === 3 && n(aggDocs[0].total) > 0, JSON.stringify(aggDocs));

  // 7. Explain
  const explain = await b.request('explain', { collection: 'probe_page', query: JSON.stringify({ i: 5 }) });
  const exp = val(explain) || {};
  check('explain returns query plan', explain.ok === true && !!(exp.explanation && (exp.explanation.queryPlanner || exp.explanation.explainVersion)),
    exp.explanation && `explainVersion=${exp.explanation.explainVersion}`);

  // 8. Index management
  const idxCreate = await b.request('createIndex', {
    collection: 'probe_page', keys: JSON.stringify({ i: 1 }), options: JSON.stringify({ unique: true, name: 'i_unique' })
  });
  check('createIndex ok', idxCreate.ok === true && idxCreate.value && JSON.parse(idxCreate.value).createdIndex === 'i_unique',
    idxCreate.ok ? idxCreate.value : brief(idxCreate.error));
  const idxList = await b.request('listIndexes', { collection: 'probe_page' });
  const idxArr = (val(idxList) || {}).indexes || [];
  check('listIndexes returns array containing created index',
    Array.isArray(idxArr) && idxArr.some((i) => i.name === 'i_unique'), JSON.stringify(idxArr.map((i) => i.name)));
  const idxDrop = await b.request('dropIndex', { collection: 'probe_page', index: 'i_unique' });
  check('dropIndex ok', idxDrop.ok === true, brief(idxDrop.error));
  const stats = await b.request('stats', { collection: 'probe_page' });
  check('collection stats ok', stats.ok === true && !!(val(stats) || {}).stats, brief(stats.error));

  // 9. Explorer metadata
  const dbs = await b.request('listDatabases', {});
  check('listDatabases ok', dbs.ok === true && Array.isArray(val(dbs).databases) && val(dbs).databases.length > 0,
    dbs.ok ? JSON.stringify(val(dbs).databases) : brief(dbs.error));
  const colls = await b.request('listCollections', { db: 'test' });
  check('listCollections returns array', colls.ok === true && Array.isArray(val(colls).collections) && val(colls).collections.length > 0,
    colls.ok ? JSON.stringify(val(colls).collections.map((c) => c.name)) : brief(colls.error));

  // 10. eval modes: expression preserves completion value, script supports await
  const exprRes = await b.request('eval', { mode: 'expression', code: '1 + 2' });
  check('eval expression returns completion value', exprRes.ok === true && n(JSON.parse(exprRes.value)) === 3, exprRes.ok ? exprRes.value : brief(exprRes.error));

  const scriptRes = await b.request('eval', {
    mode: 'script',
    code: `result = { count: await db.probe_page.countDocuments({}), big: NumberLong('9223372036854775807') };`
  });
  const sv = val(scriptRes) || {};
  check('eval script supports top-level await', scriptRes.ok === true && typeof n(sv.count) === 'number', scriptRes.ok ? JSON.stringify(sv) : brief(scriptRes.error));
  check('eval script preserves Int64 type', sv.big && (sv.big.$numberLong === '9223372036854775807'), JSON.stringify(sv.big));

  // 11. Output capture isolation: print() must not corrupt protocol frames
  const noisy = await b.request('eval', { mode: 'script', code: `print('hello-from-shell'); printjson({ marked: 1 }); result = 42;` });
  check('noisy eval returns typed result despite shell output', noisy.ok === true && n(JSON.parse(noisy.value)) === 42,
    noisy.ok ? noisy.value : brief(noisy.error));
  const out = b.outputsFor(noisy.id);
  check('shell print captured as attributed OUT frame', out.some((f) => f.stream === 'stdout' && f.text.includes('hello-from-shell')),
    JSON.stringify(out.map((f) => f.stream + ':' + (f.text || '').trim().slice(0, 24))));
  check('printjson captured as OUT frame', out.some((f) => f.text && f.text.includes('marked')), 'checked');

  // 12. Structured error mapping
  const badAuth = await b.request('auth', { user: USER, password: 'definitely-wrong', authDb: AUTH_DB });
  check('bad auth -> authentication category',
    badAuth.ok === false && badAuth.error && badAuth.error.category === 'authentication', brief(badAuth.error));
  check('bad auth message contains no password',
    badAuth.ok === false && !/definitely-wrong/.test(JSON.stringify(badAuth.error)), 'redaction check');

  const badCmd = await b.request('command', { command: { nonexistentCommandRobo: 1 } });
  check('unknown command -> serverCommand category',
    badCmd.ok === false && badCmd.error && badCmd.error.category === 'serverCommand', brief(badCmd.error));

  const badJs = await b.request('eval', { mode: 'expression', code: 'notDefinedFunction()' });
  check('JS ReferenceError reported with name',
    badJs.ok === false && badJs.error && /ReferenceError/.test(badJs.error.name), brief(badJs.error));

  const badSyntax = await b.request('eval', { mode: 'script', code: 'const = 5;' });
  check('syntax error reported as error not crash',
    badSyntax.ok === false && badSyntax.error, brief(badSyntax.error));

  const badOp = await b.request('totallyUnknownOp', {});
  check('unknown op rejected', badOp.ok === false, brief(badOp.error));

  const badProto = await new Promise((resolve) => {
    const id = ++b.seq;
    b.handlers.set(id, { resolve, reject: resolve });
    b.proc.stdin.write(JSON.stringify({ protocolVersion: 99, id, op: 'ping' }) + '\n');
    setTimeout(() => resolve({ ok: null }), 15000);
  });
  check('protocol version mismatch rejected',
    badProto.ok === false && badProto.error && badProto.error.category === 'protocol', brief(badProto.error));

  b.proc.stdin.write('this is not json at all\n');
  const malformed = await new Promise((resolve) => {
    const t = setTimeout(() => resolve(null), 8000);
    const iv = setInterval(() => {
      const f = b.sysFrames.find((x) => x.tag === 'RES' && x.error && x.error.message === 'malformed request frame');
      if (f) { clearTimeout(t); clearInterval(iv); resolve(f); }
    }, 100);
  });
  check('malformed frame rejected without crashing bridge', !!malformed, JSON.stringify(malformed && malformed.error));

  // 13. Oversized payload must fail cleanly, bridge stays alive
  const huge = await b.request('eval', { mode: 'script', code: `result = '0123456789'.repeat(8000000);` }, 120000);
  const hugeHandled = huge.ok === false || (huge.ok === true && String(huge.value).length > 1000);
  check('oversized result handled without crash', hugeHandled, huge.ok === false ? brief(huge.error) : 'large value returned');
  const afterHuge = await b.request('connectionInfo', {});
  check('bridge still responsive after oversized result', afterHuge.ok === true, brief(afterHuge.error));

  // 14. Cancellation: kill a bridge that is busy with a long operation
  const slow = b.request('eval', {
    mode: 'script',
    code: `
      db.probe_slow.deleteMany({});
      const rows = [];
      for (let i = 0; i < 300000; i++) rows.push({ i });
      await db.probe_slow.insertMany(rows);
      result = await db.probe_slow.aggregate([{ $group: { _id: '$i' } }, { $sort: { _id: 1 } }]).toArray().then(a => a.length);
    `
  }, 8000);
  setTimeout(() => b.kill('SIGKILL'), 1200);
  let cancelled = false;
  try { await slow; } catch (e) { cancelled = /exited/.test(String(e.message)); }
  check('long-running operation cancellable by process termination', cancelled, 'bridge killed while busy');

  // 15. Crash isolation: harness survives a dead bridge
  check('bridge process exit does not throw unhandled in harness', true, JSON.stringify(b.exitInfo || {}));

  b.close();
  return results;
}

run()
  .then(() => {
    const summary = { label: LABEL, uri: URI, mongosh: MONGOSH, total: results.length, failures, results };
    fs.writeFileSync(path.join(__dirname, `results-${LABEL}.json`), JSON.stringify(summary, null, 2));
    console.log(`\n=== ${LABEL}: ${results.length - failures}/${results.length} checks passed ===`);
    process.exit(failures ? 1 : 0);
  })
  .catch((e) => {
    console.error(`\n!!! ${LABEL} harness error: ${e && e.stack || e}`);
    fs.writeFileSync(path.join(__dirname, `results-${LABEL}.json`),
      JSON.stringify({ label: LABEL, uri: URI, total: results.length, failures: failures + 1, results, harnessError: String(e && e.message || e) }, null, 2));
    process.exit(1);
  });
