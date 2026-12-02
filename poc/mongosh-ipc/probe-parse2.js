(function () {
  const strict = EJSON.parse('{"_id":"t1","i64max":{"$numberLong":"9223372036854775807"},"nested":{"a":[{"$numberInt":"1"},{"three":{"$numberLong":"3"}}]}}', { relaxed: false });
  print('parsed i64max ctor=' + strict.i64max.constructor.name + ' val=' + strict.i64max.toString());
  print('parsed nested.three ctor=' + strict.nested.a[1].three.constructor.name);

  db.probe_types.deleteMany({});
  db.probe_types.insertOne(strict);
  const cur = db.probe_types.find({});
  const doc = cur.next();
  print('cursor.next canonical=' + EJSON.stringify(doc, { relaxed: false }));
  print('cursor.next i64max typeof=' + typeof doc.i64max + ' ctor=' + (doc.i64max && doc.i64max.constructor && doc.i64max.constructor.name));

  const raw = db.runCommand({ find: 'probe_types', filter: {}, limit: 2 });
  print('runCommand find canonical=' + EJSON.stringify(raw.firstBatch[0], { relaxed: false }));
})();
