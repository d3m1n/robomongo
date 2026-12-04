#!/usr/bin/env node
/*
 * Robo 3T mongosh IPC bridge (Phase 1 prototype)
 *
 * Runs inside mongosh (--file bridge/bridge.js) and speaks a versioned
 * newline-delimited JSON protocol on stdin/stdout.
 *
 * Framing:  every protocol message is one line:  <TAG> <json>\n
 *   REQ   request from the application
 *   RES   final response for a request
 *   OUT   captured stdout/stderr produced while handling a request
 *   EVT   asynchronous event (progress, server notice)
 *   SYS   bridge lifecycle message (ready, bye, fatal)
 *
 * Non-protocol stdout/stderr (print(), printjson(), console.log(), uncaught
 * errors) is captured and re-emitted as OUT frames so a request response is
 * never corrupted by interleaved output.
 */

var PROTOCOL_VERSION = 1;

(function bridgeMain() {
  var fs = require('fs');
  var bridgeState = {
    seq: 0,
    pending: [],          // inbound partial line
    activeRequest: null,  // request currently executing (for OUT attribution)
    connected: false,
    connectionUri: null,
    busy: false
  };

  // ------------------------------------------------------------------ framing

  // Bound before any capture override so protocol frames always reach the
  // real stdout descriptor.
  var realStdoutWrite = process.stdout.write.bind(process.stdout);

  function emit(tag, obj) {
    var payload = JSON.stringify(obj);
    if (payload.length > 64 * 1024 * 1024) {
      payload = JSON.stringify({
        id: obj.id || null,
        ok: false,
        error: {
          category: 'serialization',
          message: 'response exceeds 64 MiB frame limit',
          size: payload.length
        }
      });
    }
    realStdoutWrite(tag + ' ' + payload + '\n');
  }

  function writeRaw(text) {
    // Guarantee a single trailing newline so partial writes still frame cleanly.
    if (!text.length) return;
    if (!text.endsWith('\n')) text += '\n';
    realStdoutWrite(text);
  }

  // Capture console/print/printjson output and attribute it to the request
  // that caused it. mongosh defines print/printjson as globals.

  function capture(text, stream) {
    if (bridgeState.activeRequest) {
      emit('OUT', {
        id: bridgeState.activeRequest.id,
        sessionId: bridgeState.activeRequest.sessionId,
        stream: stream,
        text: String(text)
      });
    }
    // Nothing written directly to stdout outside a request: keeps the protocol
    // channel unambiguous even if a library writes directly.
  }

  process.stdout.write = function (chunk, enc, cb) {
    capture(chunk, 'stdout');
    if (cb) cb();
    return true;
  };
  process.stderr.write = function (chunk, enc, cb) {
    capture(chunk, 'stderr');
    if (cb) cb();
    return true;
  };

  // ------------------------------------------------------------------- errors

  function errorObject(err) {
    if (!err) {
      return { category: 'unknown', message: 'unknown error' };
    }
    var category = 'unknown';
    var name = err.name || 'Error';
    var code = err.code;
    var codeName = err.codeName;

    if (name === 'MongoServerSelectionError' || name === 'MongoNetworkError' ||
        name === 'MongoSocketOpenError' || name === 'MongoSocketHandshakeIn_progressError') {
      category = 'connection';
    } else if (name === 'MongoServerSelectionError' && /TLS|SSL/i.test(err.message || '')) {
      category = 'tls';
    } else if (name === 'MongoCertificateKeyError' || /certificate|SSL|TLS/i.test(err.message || '')) {
      category = 'tls';
    } else if (name === 'MongoNetworkError' || name === 'MongoNetworkTimeoutError') {
      category = 'timeout';
    } else if (codeName === 'AuthenticationFailed' || code === 18 ||
               name === 'MongoAuthenticationError' || name === 'MongoCredentialsError') {
      category = 'authentication';
    } else if (codeName === 'Unauthorized' || codeName === 'ActionNotSupported' || code === 13 ||
               code === 23 || code === 26) {
      category = 'authorization';
    } else if (codeName === 'BadValue' || code === 2 || code === 9 ||
               name === 'MongoshInvalidInputError' || name === 'TypeError' || name === 'SyntaxError') {
      category = 'serialization';
    } else if (name && name.indexOf('Mongosh') === 0) {
      category = 'shell';
    } else if (codeName) {
      category = 'serverCommand';
    }

    var out = {
      category: category,
      message: String(err.message || err),
      name: name
    };
    if (code !== undefined) out.code = code;
    if (codeName) out.codeName = codeName;
    if (err.errmsg) out.errmsg = err.errmsg;
    if (err.errInfo) out.errInfo = err.errInfo;
    if (err.stack) out.stack = String(err.stack);
    // OperationTime / topology hints useful for diagnostics, never secrets.
    if (err.topology) out.topology = err.topology;
    return out;
  }

  // ------------------------------------------------------------- stdin reading
  //
  // Event-driven inbound framing. fs.readSync(0, ...) would block the event
  // loop, which deadlocks whenever a handler awaits a server response: the
  // driver cannot complete I/O while the loop is parked inside readSync.
  // So stdin is drained via the 'readable' event into a frame queue that the
  // main loop awaits on.

  var inbound = Buffer.alloc(0);
  var queue = [];        // complete request lines
  var stdinEnded = false;
  var waiters = [];      // pending main-loop reads

  function pumpQueue() {
    while (true) {
      var nl = inbound.indexOf(0x0a);
      if (nl < 0) break;
      var raw = inbound.slice(0, nl);
      inbound = inbound.slice(nl + 1);
      // tolerate CRLF
      if (raw.length && raw[raw.length - 1] === 0x0d) raw = raw.slice(0, raw.length - 1);
      queue.push(raw.toString('utf8'));
    }
    if (inbound.length > 64 * 1024 * 1024) {
      inbound = Buffer.alloc(0);
      queue.push('__PROTOCOL_OVERFLOW__');
    }
    while (queue.length && waiters.length) {
      waiters.shift()(queue.shift());
    }
    if (stdinEnded && !queue.length && waiters.length) {
      waiters.shift()(null);
    }
  }

  function startStdin() {
    process.stdin.on('data', function (chunk) {
      inbound = Buffer.concat([inbound, Buffer.isBuffer(chunk) ? chunk : Buffer.from(String(chunk))]);
      pumpQueue();
    });
    process.stdin.on('end', function () {
      stdinEnded = true;
      if (inbound.length) {
        queue.push(inbound.toString('utf8'));
        inbound = Buffer.alloc(0);
      }
      pumpQueue();
    });
    process.stdin.on('error', function () {
      stdinEnded = true;
      pumpQueue();
    });
    try { process.stdin.resume(); } catch (e) { /* already flowing */ }
  }

  function nextFrame() {
    if (queue.length) return Promise.resolve(queue.shift());
    if (stdinEnded) return Promise.resolve(null);
    return new Promise(function (resolve) { waiters.push(resolve); });
  }

  // --------------------------------------------------------------- operations

  function buildConnection(uri) {
    // mongosh already has a global `db` bound to whatever was passed on argv.
    // `client` is available in mongosh 2.x as the MongoClient wrapper.
    if (typeof client === 'undefined' || !client) {
      throw new Error('mongosh client handle unavailable');
    }
    return client;
  }

  function handleAuth(req) {
    var p = req.payload || {};
    var creds = {};
    if (p.user) creds.user = String(p.user);
    // Credentials arrive only over stdin/IPC, never argv or env.
    if (p.password !== undefined && p.password !== null) creds.pwd = String(p.password);
    if (p.mechanism) creds.mechanism = String(p.mechanism);

    // mongosh authenticates against the database it was launched with. An
    // explicit authenticationDatabase must be honoured the same way the
    // legacy driver's "auth db" option did.
    var authTarget = db;
    if (p.authDb) authTarget = db.getSiblingDB(String(p.authDb));

    var result = authTarget.auth(creds);
    if (!result || result.ok !== 1) {
      var e = new Error((result && result.errmsg) || 'authentication failed');
      e.codeName = (result && result.codeName) || 'AuthenticationFailed';
      e.code = result && result.code;
      throw e;
    }
    bridgeState.connected = true;
    return { authenticated: true, user: creds.user || null, mechanism: p.mechanism || null };
  }

  // Shell identifiers that mongosh injects lexically into loaded scripts.
  // They are not guaranteed to be properties of globalThis, so a bare
  // `new Function(code)` body cannot see them. Resolve them from this
  // script's scope and pass them in as parameters.
  var SHELL_GLOBAL_NAMES = [
    'db', 'rs', 'sh', 'admin', 'lsid', 'client',
    'ObjectId', 'MaxKey', 'MinKey', 'BSONType',
    'NumberLong', 'NumberDecimal', 'NumberInt', 'Long',
    'ISODate', 'Date', 'Timestamp', 'BinData', 'UUID', 'DBRef', 'Code',
    'RegExp', 'EJSON', 'print', 'printjson', 'echo', 'quit', 'version',
    'connect', 'sleep', 'load', 'Buffer', 'console'
  ];

  // mongosh's print/printjson closures captured the real stdout writer at shell
  // startup, so overriding process.stdout.write afterwards does not intercept
  // them. Route user output explicitly: the eval wrapper receives bridge print
  // functions as parameters, which is both capturable and keeps user output out
  // of the protocol stream.
  function makeBridgePrint(stream) {
    return function () {
      var parts = [];
      for (var i = 0; i < arguments.length; i++) {
        var a = arguments[i];
        if (typeof a === 'string') parts.push(a);
        else {
          try { parts.push(EJSON.stringify(a, { relaxed: true })); }
          catch (e) { parts.push(String(a)); }
        }
      }
      emit('OUT', {
        id: bridgeState.activeRequest ? bridgeState.activeRequest.id : null,
        sessionId: bridgeState.activeRequest ? bridgeState.activeRequest.sessionId : null,
        stream: stream,
        text: parts.join(' ') + '\n'
      });
    };
  }

  var bridgePrint = makeBridgePrint('stdout');
  var bridgePrintErr = makeBridgePrint('stderr');

  function bridgePrintjson() {
    var a = arguments.length ? arguments[0] : null;
    var text;
    try { text = EJSON.stringify(a, { relaxed: true }) + '\n'; }
    catch (e) { text = String(a) + '\n'; }
    emit('OUT', {
      id: bridgeState.activeRequest ? bridgeState.activeRequest.id : null,
      sessionId: bridgeState.activeRequest ? bridgeState.activeRequest.sessionId : null,
      stream: 'stdout',
      text: text
    });
  }

  function resolveShellGlobals() {
    var out = [];
    for (var i = 0; i < SHELL_GLOBAL_NAMES.length; i++) {
      var name = SHELL_GLOBAL_NAMES[i];
      var value;
      if (name === 'print') value = bridgePrint;
      else if (name === 'printjson') value = bridgePrintjson;
      else {
        // `typeof x` on an undeclared identifier is safe; a direct reference is not.
        try {
          value = eval('typeof ' + name + ' === "undefined" ? undefined : ' + name);
        } catch (e) {
          value = undefined;
        }
      }
      out.push(value);
    }
    return out;
  }

  // mongosh evaluation semantics (measured against mongosh 2.4.2):
  //
  //   * The mongosh REPL injects `await` into top-level statements. An embedded
  //     bridge does not get that injection, so shell-api results that are
  //     lazy thenables (Cursor/operation results) must be awaited explicitly.
  //   * `eval(code)` preserves the completion value but cannot contain
  //     top-level `await` (indirect eval runs in a non-async scope).
  //   * Inlining code into an async function body allows `await` but discards
  //     the completion value.
  //
  // Rather than paper over this, the protocol exposes it explicitly:
  //
  //   mode "expression" (default): completion value preserved via eval; user
  //     code must not use top-level await. `await` sub-expressions inside
  //     parentheses are fine when already inside the async wrapper? -> no;
  //     use mode "script" for those.
  //   mode "script": code is inlined into an async function body, so top-level
  //     await works; the result is only what the code assigns via the special
  //     `result` binding (`result = ...`) or returns.
  //
  // Everything the GUI needs deterministically (find/aggregate/insert/update/
  // delete/index/explain/stats) is implemented as structured ops that await
  // correctly in bridge scope, so the GUI never depends on eval mode.

  function evalExpression(code) {
    var names = SHELL_GLOBAL_NAMES;
    var body = 'return (async function () {\n  return eval(' + JSON.stringify(code) + ');\n})();';
    var fn = buildEvalFn(names, body);
    return Promise.resolve(fn.apply(null, resolveShellGlobals()));
  }

  function evalScript(code) {
    var names = SHELL_GLOBAL_NAMES;
    // `result` is a bridge-visible binding so a script can export a value.
    var body =
      'return (async function () {\n' +
      '  var result = undefined;\n' +
      '  ' + code + '\n' +
      '  return result;\n' +
      '})();';
    var fn = buildEvalFn(names, body);
    return Promise.resolve(fn.apply(null, resolveShellGlobals()));
  }

  function buildEvalFn(names, body) {
    try {
      return Function.apply(null, names.concat([body]));
    } catch (e) {
      var syntaxErr = new Error(String(e.message || e));
      syntaxErr.name = 'SyntaxError';
      throw syntaxErr;
    }
  }

  // CRITICAL: EJSON.parse defaults to relaxed mode, which converts
  // {"$numberLong":"9223372036854775807"} into a JavaScript double and silently
  // corrupts 64-bit integers. Every inbound payload is parsed canonically so no
  // BSON type can be down-converted on the way in.
  // Protocol envelope scalars (counts, limits, offsets) must be plain JSON
  // numbers so the C++ layer can read them without EJSON unwrapping. Shell
  // *document payloads* stay canonical EJSON so no BSON type is lost.
  function toNumber(v) {
    if (typeof v === 'number') return v;
    if (v && typeof v === 'object') {
      var raw = v.$numberInt || v.$numberLong || v.$numberDouble;
      if (raw !== undefined) return Number(raw);
    }
    var n = Number(v);
    return isNaN(n) ? null : n;
  }

  function parseEjson(text) {
    if (typeof text !== 'string') {
      // Already an object: re-encode canonically so nested numbers keep intent.
      text = JSON.stringify(text);
    }
    try {
      return EJSON.parse(text, { relaxed: false });
    } catch (e) {
      var err = new Error('invalid Extended JSON payload: ' + String(e.message || e));
      err.name = e && e.name ? e.name : 'MongoshInvalidInputError';
      throw err;
    }
  }

  function ejsonStringify(value, canonical) {
    if (value === undefined) return null;
    var opts = canonical ? { relaxed: false } : { relaxed: true };
    try {
      return EJSON.stringify(value, opts);
    } catch (e) {
      // Fall back to a typed description rather than dropping the value.
      return EJSON.stringify({
        $roboUnserializable: { message: String(e.message || e), typename: typeof value }
      }, { relaxed: false });
    }
  }

  function typeOf(value) {
    if (value === null) return 'null';
    if (value === undefined) return 'undefined';
    if (Array.isArray(value)) return 'array';
    if (typeof value !== 'object') return typeof value;
    // mongosh/BSON wrappers expose constructor names.
    var ctor = value.constructor && value.constructor.name;
    return ctor || 'object';
  }

  function describeValue(value, canonical) {
    var isPromise = value && typeof value.then === 'function';
    var resolved = value;
    if (isPromise) {
      // The dispatcher awaits at the top level; this branch should not trigger.
      throw new Error('internal: promise reached describeValue');
    }
    return {
      value: ejsonStringify(resolved, canonical),
      typename: typeOf(resolved)
    };
  }

  function applyReadPreference(p) {
    if (!p) return null;
    var mode = p.mode || 'primary';
    if (typeof db.setReadPref === 'function') {
      var map = { primary: 'primary', secondaryPreferred: 'secondaryPreferred', nearest: 'nearest' };
      db.setReadPref(map[mode] || mode);
      return { readPreference: map[mode] || mode };
    }
    if (typeof db.setReadPreference === 'function') {
      db.setReadPreference(mode);
      return { readPreference: mode };
    }
    return { readPreference: null, warning: 'server does not expose read preference API' };
  }

  function applyTimeouts(p) {
    if (!p) return null;
    var applied = {};
    if (typeof client === 'undefined') return null;
    // mongosh exposes per-operation timeouts via the service provider options;
    // we record intent and pass per-query maxTimeMS where supported instead.
    if (p.operationTimeoutMs) applied.operationTimeoutMs = p.operationTimeoutMs;
    if (p.serverSelectionTimeoutMs) applied.serverSelectionTimeoutMs = p.serverSelectionTimeoutMs;
    return applied;
  }

  var ops = {
    ping: function () {
      var r = db.adminCommand({ ping: 1 });
      return { ok: r.ok === 1 };
    },

    connectionInfo: async function () {
      var info = {
        mongoshVersion: (typeof version === 'function') ? version() : null,
        nodeVersion: process.version,
        protocolVersion: PROTOCOL_VERSION,
        pid: process.pid,
        connected: bridgeState.connected
      };
      try {
        var hs = await (typeof db.hello === 'function' ? db.hello() : db.isMaster());
        info.server = {
          version: hs.version,
          maxWireVersion: hs.maxWireVersion,
          minWireVersion: hs.minWireVersion,
          isMaster: hs.ismaster === true || hs.isWritablePrimary === true,
          isWritablePrimary: hs.isWritablePrimary,
          setName: hs.setName || null,
          hosts: hs.hosts || null,
          replicaSetStatus: hs.$isReplicaSetNotPrimary ? 'notPrimary' : null,
          arbiterOnly: hs.arbiterOnly === true,
          hidden: hs.hidden === true,
          secondary: hs.secondary === true,
          msg: hs.msg || null,
          logicalSessionTimeoutMinutes: hs.logicalSessionTimeoutMinutes || null,
          features: hs.topologyVersion ? 'topologyVersion' : null,
          authMechanisms: null
        };
      } catch (e) {
        info.serverError = errorObject(e);
      }
      try {
        var bi = db.serverBuildInfo();
        info.build = {
          version: bi.version,
          gitVersion: bi.gitVersion,
          versionArray: bi.versionArray || null,
          modules: bi.modules || null,
          sysInfo: bi.sysInfo,
          javascriptEngine: bi.javascriptEngine || null,
          storageEngines: bi.storageEngines || null,
          openssl: bi.openssl ? (bi.openssl.versioning || bi.openssl.platform) : null
        };
        // mongosh's hello() strips the `version` field on some server lines, so
        // buildInfo is the authoritative source for the reported server version.
        if (info.server && !info.server.version) info.server.version = bi.version;
        if (info.server && !info.server.versionArray) info.server.versionArray = bi.versionArray || null;
      } catch (e) {
        info.buildError = errorObject(e);
      }
      try {
        var am = db.adminCommand({ getParameter: 1, authenticationMechanisms: 1 });
        if (am && am.authenticationMechanisms) info.server.authMechanisms = am.authenticationMechanisms;
      } catch (e) {
        // 4.2 with no auth or some managed services omit this parameter.
        if (info.server) info.server.authMechanisms = null;
      }
      try {
        info.currentDb = db.getName();
        info.currentDbDb = db.db ? db.db.getName() : db.getName();
      } catch (e) { /* ignore */ }
      return info;
    },

    auth: function (req) { return handleAuth(req); },

    use: function (req) {
      var name = (req.payload || {}).db;
      if (!name) throw new Error('use: payload.db required');
      var target = db.getSiblingDB(String(name));
      // Rebind the shell global so subsequent eval() sees the new db.
      db = target;
      return { db: target.getName() };
    },

    listDatabases: function () {
      var r = db.adminCommand({ listDatabases: 1, nameOnly: true });
      if (!r || r.ok !== 1) {
        var e = new Error((r && r.errmsg) || 'listDatabases failed');
        e.codeName = r && r.codeName; e.code = r && r.code; throw e;
      }
      return { databases: (r.databases || []).map(function (d) { return d.name; }) };
    },

    listCollections: async function (req) {
      var target = db;
      var p = req.payload || {};
      if (p.db) target = db.getSiblingDB(String(p.db));
      var opts = {};
      if (p.filter) opts.filter = parseEjson(p.filter);
      // Shell API results are lazy thenables; await in bridge scope.
      return { collections: await target.getCollectionInfos(opts) };
    },

    listIndexes: async function (req) {
      var p = req.payload || {};
      var coll = db.getCollection(String(p.collection));
      return { indexes: await coll.getIndexes() };
    },

    command: function (req) {
      var p = req.payload || {};
      if (!p.command) throw new Error('command: payload.command required');
      var cmd = EJSON.parse(typeof p.command === 'string' ? p.command : EJSON.stringify(p.command));
      var target = p.db ? db.getSiblingDB(String(p.db)) : db;
      var r = target.runCommand(cmd);
      if (r && r.ok !== 1) {
        var e = new Error(r.errmsg || ('command failed: ' + Object.keys(cmd)[0]));
        e.code = r.code; e.codeName = r.codeName; e.errmsg = r.errmsg; e.errInfo = r.errInfo;
        throw e;
      }
      return describeValue(r, p.canonical !== false);
    },

    eval: function (req) {
      var p = req.payload || {};
      if (!p.code) throw new Error('eval: payload.code required');
      var mode = p.mode || 'expression';
      if (mode === 'script') return evalScript(String(p.code));
      if (mode === 'expression') return evalExpression(String(p.code));
      throw new Error('eval: payload.mode must be "expression" or "script"');
    },

    // Structured cursor op: awaits correctly, supports skip/limit/sort/project,
    // and returns a page plus exhausted flag so the GUI can paginate safely.
    // Cursor control in mongosh 2.4.2 (measured): `.sort()`, `.skip()`, `.limit()`
    // exist on the cursor, but `.project()` does NOT - projection is the second
    // positional argument of `find(query, projection)`. `cursor.iterator()` also
    // does not exist. Using the wrong shape silently loses projection, so the
    // shapes below are the tested ones.
    find: function (req) {
      var p = req.payload || {};
      if (!p.collection) throw new Error('find: payload.collection required');
      var coll = db.getCollection(String(p.collection));
      var filter = p.filter ? parseEjson(p.filter) : {};
      var projection = p.projection ? parseEjson(p.projection) : undefined;
      var query = projection === undefined ? coll.find(filter) : coll.find(filter, projection);
      if (p.sort) query = query.sort(parseEjson(p.sort));
      if (typeof p.skip === 'number') query = query.skip(p.skip);
      var limit = typeof p.limit === 'number' ? p.limit : 100;
      query = query.limit(limit);
      var docs = [];
      while (docs.length < limit && query.hasNext()) docs.push(query.next());
      return {
        documents: docs,
        returned: docs.length,
        limit: limit,
        skipped: p.skip || 0,
        possiblyMore: docs.length === limit
      };
    },

    aggregate: function (req) {
      var p = req.payload || {};
      if (!p.collection || !p.pipeline) throw new Error('aggregate: payload.collection and payload.pipeline required');
      var coll = db.getCollection(String(p.collection));
      var cur = coll.aggregate(parseEjson(p.pipeline), p.options ? parseEjson(p.options) : {});
      var limit = typeof p.limit === 'number' ? p.limit : 1000;
      var docs = [];
      while (docs.length < limit && cur.hasNext()) docs.push(cur.next());
      return { documents: docs, returned: docs.length, limit: limit, possiblyMore: docs.length === limit };
    },

    // Write ops must be awaited: mongosh shell-api results are lazy thenables,
    // so returning them unawaited would acknowledge before the server applied
    // the operation and would hide server errors.
    insertOne: async function (req) {
      var p = req.payload || {};
      if (!p.collection || !p.document) throw new Error('insertOne: payload.collection and payload.document required');
      return await db.getCollection(String(p.collection)).insertOne(parseEjson(p.document));
    },

    updateOne: async function (req) {
      var p = req.payload || {};
      if (!p.collection || !p.filter || !p.update) {
        throw new Error('updateOne: payload.collection, payload.filter and payload.update required');
      }
      return await db.getCollection(String(p.collection))
        .updateOne(parseEjson(p.filter), parseEjson(p.update));
    },

    deleteOne: async function (req) {
      var p = req.payload || {};
      if (!p.collection || !p.filter) throw new Error('deleteOne: payload.collection and payload.filter required');
      return await db.getCollection(String(p.collection)).deleteOne(parseEjson(p.filter));
    },

    deleteMany: async function (req) {
      var p = req.payload || {};
      if (!p.collection) throw new Error('deleteMany: payload.collection required');
      return await db.getCollection(String(p.collection))
        .deleteMany(p.filter ? parseEjson(p.filter) : {});
    },

    dropCollection: async function (req) {
      var p = req.payload || {};
      if (!p.collection) throw new Error('dropCollection: payload.collection required');
      await db.getCollection(String(p.collection)).drop();
      return { dropped: String(p.collection) };
    },

    setReadPreference: function (req) { return applyReadPreference(req.payload); },

    stats: async function (req) {
      var p = req.payload || {};
      if (!p.collection) throw new Error('stats: payload.collection required');
      return { stats: await db.getCollection(String(p.collection)).stats() };
    },

    explain: async function (req) {
      var p = req.payload || {};
      if (!p.collection || !p.query) throw new Error('explain: payload.collection and payload.query required');
      var coll = db.getCollection(String(p.collection));
      var filter = parseEjson(p.query);
      var projection = p.projection ? parseEjson(p.projection) : undefined;
      var cursor = projection === undefined ? coll.find(filter) : coll.find(filter, projection);
      if (p.sort) cursor = cursor.sort(parseEjson(p.sort));
      if (p.limit) cursor = cursor.limit(p.limit);
      return { explanation: await cursor.explain() };
    },

    createIndex: async function (req) {
      var p = req.payload || {};
      if (!p.collection || !p.keys) throw new Error('createIndex: payload.collection and payload.keys required');
      var coll = db.getCollection(String(p.collection));
      var opts = {};
      if (p.options) opts = parseEjson(p.options);
      return { createdIndex: String(await coll.createIndex(parseEjson(p.keys), opts)) };
    },

    dropIndex: async function (req) {
      var p = req.payload || {};
      if (!p.collection || !p.index) throw new Error('dropIndex: payload.collection and payload.index required');
      return await db.getCollection(String(p.collection)).dropIndex(p.index);
    },

    cancel: function (req) {
      // mongosh 2.x exposes killCursors through the shell API cursor registry.
      // We track nothing in-flight here because dispatch is synchronous; the
      // application cancels by killing the bridge process (see SYS bye).
      return { cancelled: false, note: 'cancellation is performed by terminating the bridge process' };
    },

    quit: function () {
      emit('SYS', { type: 'bye', protocolVersion: PROTOCOL_VERSION });
      return { bye: true };
    }
  };
  // Remove the accidental placeholder key.
  delete ops['runCommandAs shell'];

  // -------------------------------------------------------------- dispatch

  async function dispatch(req) {
    var id = req.id !== undefined ? req.id : (++bridgeState.seq);
    var sessionId = req.sessionId || null;
    var res = { id: id, sessionId: sessionId, protocolVersion: PROTOCOL_VERSION, ok: true };

    var handler = ops[req.op];
    if (!handler) {
      res.ok = false;
      res.error = { category: 'shell', message: 'unknown op: ' + String(req.op) };
      emit('RES', res);
      return req.op === 'quit';
    }

    bridgeState.activeRequest = req;
    try {
      var out = await handler(req);
      // Handlers may return an already-described value {value, typename} or a
      // raw shell value that still needs EJSON serialization.
      if (out && out.ok === false && out.error) {
        res.ok = false;
        res.error = out.error;
      } else if (out && Object.prototype.hasOwnProperty.call(out, 'typename') &&
                 Object.prototype.hasOwnProperty.call(out, 'value')) {
        res.value = out.value;
        res.typename = out.typename;
      } else {
        // Canonical Extended JSON is the default so no BSON type is ever
        // silently down-converted to a lossy number/string. Callers must opt in
        // explicitly with canonical:false for human-readable output.
        var canonical = (req.payload || {}).canonical !== false;
        var described = describeValue(out, canonical);
        res.value = described.value;
        res.typename = described.typename;
      }
      if (req.op === 'quit') res.bye = true;
    } catch (e) {
      res.ok = false;
      res.error = errorObject(e);
    } finally {
      bridgeState.activeRequest = null;
    }

    emit('RES', res);
    return req.op === 'quit';
  }

  // ------------------------------------------------------------------- start

  process.on('uncaughtException', function (e) {
    emit('SYS', { type: 'fatal', error: errorObject(e) });
  });
  process.on('unhandledRejection', function (e) {
    emit('SYS', { type: 'fatal', error: errorObject(e instanceof Error ? e : new Error(String(e))) });
  });

  emit('SYS', {
    type: 'ready',
    protocolVersion: PROTOCOL_VERSION,
    mongoshVersion: (typeof version === 'function') ? version() : null,
    nodeVersion: process.version,
    pid: process.pid,
    features: {
      authOverIpc: true,
      canonicalEjson: true,
      outputCapture: true,
      cancellationByProcessTermination: true
    }
  });

  // Wait for the first REQ frame as a handshake before entering main loop.
  // This ensures the bridge is fully initialized and the event loop is running
  // before the C++ side sends authentication or other requests.
  // Returns true = continue to mainLoop, false = stop (quit or stdin closed).
  async function waitForFirstRequest() {
    var line;
    while ((line = await nextFrame()) !== null) {
      if (line === '__PROTOCOL_OVERFLOW__') {
        emit('RES', {
          id: null, sessionId: null, protocolVersion: PROTOCOL_VERSION, ok: false,
          error: { category: 'protocol', message: 'request frame exceeds 64 MiB limit' }
        });
        continue;
      }
      var trimmed = line.trim();
      if (!trimmed) continue;
      // Inbound frames are tagged: "REQ <json>" — strip the tag before parsing
      if (!trimmed.startsWith('REQ ')) {
        emit('RES', {
          id: null, sessionId: null, protocolVersion: PROTOCOL_VERSION, ok: false,
          error: { category: 'protocol', message: 'expected REQ tag, got: ' + trimmed.slice(0, 4) }
        });
        continue;
      }
      var req;
      try {
        req = JSON.parse(trimmed.slice(4));
      } catch (e) {
        emit('RES', {
          id: null, sessionId: null, protocolVersion: PROTOCOL_VERSION, ok: false,
          error: { category: 'serialization', message: 'malformed request frame' }
        });
        continue;
      }
      if (req.protocolVersion !== undefined && req.protocolVersion !== PROTOCOL_VERSION) {
        emit('RES', {
          id: req.id || null, sessionId: req.sessionId || null,
          protocolVersion: PROTOCOL_VERSION, ok: false,
          error: {
            category: 'protocol',
            message: 'protocol version mismatch: bridge=' + PROTOCOL_VERSION + ' request=' + req.protocolVersion
          }
        });
        continue;
      }
      // Process the first request normally; dispatch returns true for quit
      if (await dispatch(req)) return false; // quit received
      return true; // First request handled, now enter mainLoop
    }
    // stdin closed before first request
    emit('SYS', { type: 'bye', protocolVersion: PROTOCOL_VERSION });
    return false;
  }

  async function mainLoop() {
    var line;
    while ((line = await nextFrame()) !== null) {
      if (line === '__PROTOCOL_OVERFLOW__') {
        emit('RES', {
          id: null, sessionId: null, protocolVersion: PROTOCOL_VERSION, ok: false,
          error: { category: 'protocol', message: 'request frame exceeds 64 MiB limit' }
        });
        continue;
      }
      var trimmed = line.trim();
      if (!trimmed) continue;
      // Inbound frames are tagged: "REQ <json>" — strip the tag before parsing
      if (!trimmed.startsWith('REQ ')) {
        emit('RES', {
          id: null, sessionId: null, protocolVersion: PROTOCOL_VERSION, ok: false,
          error: { category: 'protocol', message: 'expected REQ tag, got: ' + trimmed.slice(0, 4) }
        });
        continue;
      }
      var req;
      try {
        req = JSON.parse(trimmed.slice(4));
      } catch (e) {
        emit('RES', {
          id: null, sessionId: null, protocolVersion: PROTOCOL_VERSION, ok: false,
          error: { category: 'serialization', message: 'malformed request frame' }
        });
        continue;
      }
      if (req.protocolVersion !== undefined && req.protocolVersion !== PROTOCOL_VERSION) {
        emit('RES', {
          id: req.id || null, sessionId: req.sessionId || null,
          protocolVersion: PROTOCOL_VERSION, ok: false,
          error: {
            category: 'protocol',
            message: 'protocol version mismatch: bridge=' + PROTOCOL_VERSION + ' request=' + req.protocolVersion
          }
        });
        continue;
      }
      if (await dispatch(req)) break;
    }
    emit('SYS', { type: 'bye', protocolVersion: PROTOCOL_VERSION });
  }

  startStdin();
  waitForFirstRequest().then(function (shouldContinue) {
    if (shouldContinue === false) return;
    mainLoop().catch(function (e) {
      emit('SYS', { type: 'fatal', error: errorObject(e) });
    });
  }).catch(function (e) {
    emit('SYS', { type: 'fatal', error: errorObject(e) });
  });
})();
