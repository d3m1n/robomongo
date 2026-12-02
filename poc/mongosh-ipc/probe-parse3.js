(function () {
  const strict = EJSON.parse('{"_id":"dbg1","i64":{"$numberLong":"9223372036854775807"},"nested":{"three":{"$numberLong":"3"}}}', { relaxed: false });
  print('parsed ctor=' + strict.i64max + ' | i64 ctor=' + strict.i64.constructor.name);

  db.probe_dbg.deleteMany({});
  db.probe_dbg.insertOne(strict);

  // Path A: shell API cursor
  const cur = db.probe_dbg.find({});
  const a = cur.next();
  print('A shell cursor next() i64 ctor=' + (a.i64 && a.i64.constructor.name) + ' canon=' + EJSON.stringify(a, { relaxed: false }));

  // Path B: query.iterator() (what the bridge used)
  const cur2 = db.probe_dbg.find({});
  print('B has iterator()? ' + (typeof cur2.iterator));
  if (typeof cur2.iterator === 'function') {
    const it = cur2.iterator();
    print('B iterator typeof=' + typeof it + ' hasNext=' + typeof it.hasNext);
    if (typeof it.hasNext === 'function' && it.hasNext()) {
      const b = it.next();
      print('B iterator next() i64 ctor=' + (b && b.i64 && b.i64.constructor && b.i64.constructor.name) + ' canon=' + EJSON.stringify(b, { relaxed: false }));
    }
  }

  // Path C: shell findOne
  const c = db.probe_dbg.findOne({});
  print('C findOne i64 ctor=' + (c && c.i64 && c.i64.constructor.name) + ' canon=' + EJSON.stringify(c, { relaxed: false }));
})();
