'use strict';
const fs = require('node:fs');

function read(file) {
  const record = JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
  if (record.schema !== 'snooker-parity-v1' || record.tolerance !== 0 || !Array.isArray(record.fields) || !record.fields.length)
    throw new Error(`${file}: invalid parity schema or nonzero tolerance`);
  const names = new Set();
  for (const row of record.fields) {
    if (!Number.isSafeInteger(row.step) || !Number.isSafeInteger(row.ball) || typeof row.field !== 'string' ||
        !['string', 'number'].includes(typeof row.value) || names.has(row.field) ||
        (typeof row.value === 'number' && !Number.isFinite(row.value)))
      throw new Error(`${file}: invalid/duplicate parity field`);
    names.add(row.field);
  }
  return record;
}

function compare(cli, ue) {
  const length = Math.max(cli.fields.length, ue.fields.length);
  for (let i = 0; i < length; ++i) {
    const a = cli.fields[i], b = ue.fields[i];
    const at = a || b;
    const difference = (field, left, right) => ({step: at.step, ball: at.ball, field,
      CLI: left === undefined ? '<missing>' : left, UE: right === undefined ? '<missing>' : right});
    if (!a || !b) return difference(at.field, a?.value, b?.value);
    if (a.field !== b.field) return difference('fieldOrder', a.field, b.field);
    if (a.step !== b.step) return difference(`${a.field}.step`, a.step, b.step);
    if (a.ball !== b.ball) return difference(`${a.field}.ball`, a.ball, b.ball);
    if (!Object.is(a.value, b.value)) return difference(a.field, a.value, b.value);
  }
  return null;
}

if (require.main === module) {
  try {
    if (process.argv.length !== 4) throw new Error('usage: node compare-parity.cjs <cli-reference.json> <ue.json>');
    const cli = read(process.argv[2]), ue = read(process.argv[3]);
    const difference = compare(cli, ue);
    if (difference) { console.error(`DIFFERENCE ${JSON.stringify(difference)}`); process.exitCode = 1; }
    else console.log(`PASS parity fields=${cli.fields.length} tolerance=0`);
  } catch (error) { console.error(`ERROR ${error.message}`); process.exitCode = 2; }
}
module.exports = {read, compare};
