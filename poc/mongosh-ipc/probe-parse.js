const canon = '{"i64max":{"$numberLong":"9223372036854775807"},"three":{"$numberInt":"3"}}';
const relaxed = EJSON.parse(canon);
const strict = EJSON.parse(canon, { relaxed: false });
print('relaxed i64 typeof=' + typeof relaxed.i64max + ' ctor=' + (relaxed.i64max && relaxed.i64max.constructor && relaxed.i64max.constructor.name));
print('strict i64 typeof=' + typeof strict.i64max + ' ctor=' + (strict.i64max && strict.i64max.constructor && strict.i64max.constructor.name));
print('strict stringify=' + EJSON.stringify(strict, { relaxed: false }));
print('relaxed-then-strict stringify=' + EJSON.stringify(relaxed, { relaxed: false }));

db.probe_types.insertOne(strict)
  .then((r) => db.probe_types.findOne({ _id: r.insertedId }))
  .then((back) => {
    print('roundtrip=' + EJSON.stringify(back, { relaxed: false }));
    const cur = db.probe_page.find({}).project({ i: 1, _id: 0 }).sort({ i: 1 }).limit(2);
    print('projected1=' + EJSON.stringify(cur.next(), { relaxed: false }));
    print('projected2=' + EJSON.stringify(cur.next(), { relaxed: false }));
    return db.probe_types.deleteMany({});
  })
  .catch((e) => print('ERR ' + e.message));
