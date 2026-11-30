const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { spawnSync } = require('node:child_process');

const [source, binary, config, lab, simulate] = process.argv.slice(2);
const output = fs.mkdtempSync(path.join(binary, `debug-options-${config}-`));
const names = ['trajectory', 'collision-points', 'contact-normals', 'sleeping', 'physics-steps'];
const bundle = path.join(source, 'data/bundles/six-pocket-engineering.bundle');
function run(executable, args, expected = 0) {
  const result = spawnSync(executable, args, { encoding: 'utf8' });
  assert.equal(result.error, undefined);
  assert.equal(result.status, expected, `${args.join(' ')}\n${result.stdout}\n${result.stderr}`);
  return result;
}
run(lab, [bundle, path.join(output, 'lab'), 'single-ball']);
const initial = path.join(output, 'lab/single-ball/initial.snapshot');
const shot = path.join(output, 'lab/single-ball/shot.input');
let referenceSnapshot;
let index = 0;
function check(flags, mask, extra = []) {
  const destination = path.join(output, `run-${index++}`);
  run(simulate, [bundle, initial, shot, destination, ...(flags === null ? [] : [`--debug=${flags}`]), ...extra]);
  const actual = JSON.parse(fs.readFileSync(path.join(destination, 'debug.json'), 'utf8'));
  const enabled = names.filter((_, bit) => mask & (1 << bit));
  assert.deepEqual(actual, { schema: 'snooker-debug-v1', mask, enabled, serialized: `snooker-debug-v1 ${enabled.join(',')}` });
  const snapshot = fs.readFileSync(path.join(destination, 'final.snapshot'), 'utf8');
  if (referenceSnapshot === undefined) referenceSnapshot = snapshot;
  assert.equal(snapshot, referenceSnapshot, 'debug settings must not alter physics results');
}
check(null, 0);
for (let mask = 0; mask < 32; ++mask) {
  check(names.filter((_, bit) => mask & (1 << bit)).join(',') || 'none', mask);
}
check('all', 31);
check('paths,contacts,contact-normal,sleeping-state,step-count', 31);
check('ALL,none,trajectory', 1);
check('all', 0, ['--debug=none']);
for (const invalid of ['', 'unknown', 'trajectory,unknown', 'trajectory,,steps', ',trajectory', 'trajectory,', 'trajectory;steps']) {
  const destination = path.join(output, `invalid-${index++}`);
  const result = run(simulate, [bundle, initial, shot, destination, `--debug=${invalid}`], 1);
  assert.match(result.stderr, /FAIL (debug option|unknown debug option)/);
  assert.equal(fs.existsSync(destination), false, 'reject invalid options before writing outputs');
}
console.log('PASS real simulate CLI, all 32 masks, debug.json, aggregate/aliases/invalid options and invariant final snapshot');
