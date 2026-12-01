'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const source = process.argv[2], binary = process.argv[3], configuration = process.argv[4], executable = process.argv[5];
const {read, compare} = require(path.join(source, 'tools/parity/compare-parity.cjs'));
const root = fs.mkdtempSync(path.join(binary, `cor010-parity-${configuration}-`));
function run(args) {
  const result = spawnSync(executable, args, {encoding: 'utf8'});
  assert.equal(result.status, 0, `${result.stdout}\n${result.stderr}`);
}
run(['prepare', path.join(source, 'data/bundles/six-pocket-engineering.bundle'), root, 'all']);
for (const name of ['single-ball', 'multi-ball', 'pocket-pot', 'timeout']) {
  const directory = path.join(root, name);
  run(['run', directory, path.join(directory, 'repeat.json')]);
  const capture = read(path.join(directory, 'reference.json'));
  assert.equal(compare(capture, read(path.join(directory, 'repeat.json'))), null, `${name} exact repeat`);
  const values = new Map(capture.fields.map(row => [row.field, row.value]));
  assert.equal(values.get('beginAccepted'), 1);
  assert.equal(values.get('stepAccepted'), 1);
  if (name === 'timeout') {
    assert.equal(values.get('result'), 'Faulted');
    assert.equal(values.get('isSettled'), 0);
    assert.equal(values.get('fault.code'), 4); // Core PhysicsFaultCode::Timeout, separate from event kinds.
    assert(values.get('parameters.version').endsWith('-cor010-timeout'));
    assert.equal(values.get('initial.parameterVersion'), values.get('parameters.version'));
    assert(values.has('fault.snapshot.serialized'));
    assert(values.get('fault.time') > 0.01);
  } else {
    assert.equal(values.get('result'), 'Settled');
    assert.equal(values.get('isSettled'), 1);
    assert.equal(values.get('fault.code'), 0);
  }
  const count = values.get('eventCount');
  const events = Array.from({length: count}, (_, index) => Object.fromEntries(
    capture.fields.filter(row => row.field.startsWith(`events[${index}].`)).map(row => [row.field.split('].')[1], row.value])));
  if (name === 'multi-ball' || name === 'pocket-pot') {
    const contacts = events.filter(event => event.kind === 1);
    assert(contacts.length > 0, `${name} contains actual ball collision`);
    for (const event of contacts) {
      assert(event.normalRelativeSpeed < 0, 'ball collision has closing signed normal speed');
      assert(event.impulse > 0, 'closing collision has positive response impulse');
      const mass = values.get('final.balls[0].mass');
      // Passive equal-mass contact cannot transfer more than the elastic impulse.
      assert(event.impulse / -event.normalRelativeSpeed <= mass * (1 + 1e-12));
    }
  }
  if (name === 'multi-ball') assert(events.some(event => event.kind === 2), 'actual cushion contact');
  if (name === 'pocket-pot') {
    assert(events.some(event => event.kind === 6 && event.ball === 2), 'struck object ball potted');
    assert.equal(values.get('final.balls[1].pocket.state'), 3);
    assert.equal(values.get('final.balls[1].pocket.potEmitted'), 1);
  }
}
const scene = path.join(root, 'single-ball');
const reference = read(path.join(scene, 'reference.json'));
assert.equal(compare(reference, read(path.join(scene, 'repeat.json'))), null);
const fields = new Map(reference.fields.map(row => [row.field, row.value]));
assert.equal(fields.get('result'), 'Settled');
assert.equal(fields.get('isSettled'), 1);
assert(fields.get('eventCount') >= 3);
// Perturb the actual serialized reference input and rerun the core, not only its report.
const perturbed = path.join(root, 'perturbed-input');
fs.mkdirSync(perturbed);
for (const name of ['parameters.bundle', 'initial.snapshot', 'shot.input'])
  fs.copyFileSync(path.join(scene, name), path.join(perturbed, name));
const tokens = fs.readFileSync(path.join(perturbed, 'shot.input'), 'utf8').trim().split(/\s+/);
assert.equal(tokens.length, 14);
tokens[9] = '0.3';
fs.writeFileSync(path.join(perturbed, 'shot.input'), tokens.join(' '));
run(['run', perturbed, path.join(perturbed, 'reference.json')]);
const inputDifference = compare(reference, read(path.join(perturbed, 'reference.json')));
assert.deepEqual(inputDifference, {step: 0, ball: 1, field: 'input.forwardSpeed', CLI: 0.25, UE: 0.3});
fs.writeFileSync(path.join(root, 'perturbed-input-first-difference.json'), JSON.stringify(inputDifference, null, 2));
for (const field of ['input.forwardSpeed', 'eventCount', 'events[0].sequence', 'events[0].step', 'events[0].time',
                     'events[0].kind', 'events[0].ball', 'events[0].other', 'events[0].point.x',
                     'events[0].normal.x', 'events[0].normalRelativeSpeed', 'events[0].impulse',
                     'final.balls[0].position.x', 'final.balls[0].pocket.state',
                     'final.balls[0].pocket.potEmitted', 'result', 'fault.code']) {
  const altered = structuredClone(reference), row = altered.fields.find(item => item.field === field);
  assert(row, field);
  row.value = typeof row.value === 'number' ? row.value + 1 : row.value + '-changed';
  const difference = compare(reference, altered);
  assert.equal(difference.field, field);
  assert.equal(difference.step, row.step);
  assert.equal(difference.ball, row.ball);
  assert.equal(difference.CLI, fields.get(field));
  assert.equal(difference.UE, row.value);
}
const reordered = structuredClone(reference);
const start = reordered.fields.findIndex(row => row.field === 'events[0].sequence');
[reordered.fields[start], reordered.fields[start+1]] = [reordered.fields[start+1], reordered.fields[start]];
assert.equal(compare(reference, reordered).field, 'fieldOrder');
const eventOrder = structuredClone(reference);
const firstEvent = eventOrder.fields.filter(row => row.field.startsWith('events[0].'));
const nextEvent = eventOrder.fields.filter(row => row.field.startsWith('events[1].'));
assert.equal(firstEvent.length, nextEvent.length);
for (let index = 0; index < firstEvent.length; ++index)
  [firstEvent[index].value, nextEvent[index].value] = [nextEvent[index].value, firstEvent[index].value];
assert.equal(compare(reference, eventOrder).field, 'events[0].sequence');
console.log(`PASS COR010 four-scene exact repeats, collision speed/impulse, object pot, independent timeout and first-difference diagnostics (${reference.fields.length} single-ball fields)`);
