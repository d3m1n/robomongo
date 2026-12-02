(function () {
  const q = db.probe_page.find({});
  print('has project()? ' + typeof q.project);
  const q2 = q.project({ i: 1, _id: 0 });
  print('project returns typeof=' + typeof q2 + ' ctor=' + (q2 && q2.constructor && q2.constructor.name));
  print('same object? ' + (q === q2));
  let cnt = 0;
  while (cnt < 2 && q2.hasNext()) {
    const d = q2.next();
    print('doc keys=' + Object.keys(d).join(','));
    cnt++;
  }
  print('read pref proto has project? ' + (typeof db.probe_page.find({}).project === 'function'));
})();
