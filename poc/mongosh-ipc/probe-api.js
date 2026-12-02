function tryCall(label, fn) {
  try { const v = fn(); print(label + ' OK -> ' + EJSON.stringify(v, { relaxed: false }).slice(0, 120)); }
  catch (e) { print(label + ' FAIL -> ' + e.message.slice(0, 90)); }
}

tryCall('find().sort', () => db.probe_page.find({}).sort({ i: -1 }).next());
tryCall('find().skip', () => db.probe_page.find({}).skip(3).next());
tryCall('find().limit', () => db.probe_page.find({}).limit(2).next());
tryCall('find().project', () => db.probe_page.find({}).project({ i: 1, _id: 0 }).next());
tryCall('find(q, projection)', () => db.probe_page.find({}, { i: 1, _id: 0 }).next());
tryCall('find(q, {projection})', () => db.probe_page.find({}, { projection: { i: 1, _id: 0 } }).next());
tryCall('aggregate $sort', () => db.probe_page.aggregate([{ $sort: { i: -1 } }, { $limit: 1 }]).next());
tryCall('aggregate $project', () => db.probe_page.aggregate([{ $project: { i: 1, _id: 0 } }, { $limit: 1 }]).next());
tryCall('aggregate $skip', () => db.probe_page.aggregate([{ $sort: { i: 1 } }, { $skip: 5 }, { $limit: 1 }]).next());
