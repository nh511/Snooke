const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const { execFileSync } = require('node:child_process');
const root = path.resolve(process.argv[2] || path.join(__dirname, '../..'));
const layout = JSON.parse(fs.readFileSync(path.join(root, 'tools/ue/resource-layout.json'), 'utf8'));
for (const entry of layout.examples) {
  const relative = `${layout.diskRoot}/${entry.file}`;
  const pointer = execFileSync('git', ['-C', root, 'show', `HEAD:${relative}`], { encoding: 'utf8' });
  const match = /^version https:\/\/git-lfs.github.com\/spec\/v1\noid sha256:([a-f0-9]{64})\nsize (\d+)\n$/.exec(pointer);
  if (!match) throw new Error(`Committed package must be a Git LFS pointer: ${relative}`);
  const bytes = fs.readFileSync(path.join(root, relative));
  const hash = crypto.createHash('sha256').update(bytes).digest('hex');
  if (bytes.length !== Number(match[2]) || hash !== match[1]) {
    throw new Error(`LFS package missing/corrupt; run git lfs pull: ${relative}`);
  }
}
console.log(`PASS Git LFS recovery: ${layout.examples.length} packages match committed SHA256 and size`);
