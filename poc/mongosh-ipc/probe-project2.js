(function () {
  const q = db.probe_page.find({}, { projection: { i: 1, _id: 0 }, sort: { i: 1 }, limit: 3, skip: 4 });
  let cnt = 0;
  while (q.hasNext() && cnt < 5) {
    const d = q.next();
    print('doc ' + cnt + ' keys=' + Object.keys(d).join(',') + ' i=' + d.i + ' ctor=' + (d.i && d.i.constructor.name));
    cnt++;
  }
  print('---- runCommand find ----');
  const raw = db.runCommand({ find: 'probe_page', filter: {}, projection: { i: 1, _id: 0 }, sort: { i: 1 }, limit: 2, skip: 4 });
  print('keys=' + Object.keys(raw).join(','));
  print('n=' + EJSON.stringify(raw.n, { relaxed: false }));
  print('firstBatch=' + EJSON.stringify(raw.firstBatch, { relaxed: false }));
  print('---- countDocuments ----');
  print('count=' + EJSON.stringify(db.runCommand({ count: 'probe_page', query: {} }), { relaxed: false }));
})();
