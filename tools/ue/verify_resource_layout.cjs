const fs = require('node:fs');
const path = require('node:path');
const root = path.resolve(process.argv[2] || path.join(__dirname, '../..'));
const layout = JSON.parse(fs.readFileSync(path.join(root, 'tools/ue/resource-layout.json'), 'utf8'));
const content = path.join(root, layout.diskRoot);
function requireCondition(value, message) { if (!value) throw new Error(message); }
requireCondition(layout.schema === 'snooker-ue-resource-layout-v1' && layout.engineVersion === '5.8.4', 'Unexpected layout/engine contract');
for (const folder of layout.sourceRoots) requireCondition(fs.statSync(path.join(root, folder)).isDirectory(), `Missing source root: ${folder}`);
for (const folder of Object.keys(layout.folders)) {
  requireCondition(fs.statSync(path.join(content, folder)).isDirectory(), `Missing folder: ${folder}`);
}
let packages = 0;
function walk(folder) {
  for (const entry of fs.readdirSync(folder, { withFileTypes: true })) {
    const full = path.join(folder, entry.name);
    if (entry.isDirectory()) { walk(full); continue; }
    requireCondition(!/\.(?:c|cc|cpp|cxx|h|hh|hpp|hxx|inl|cs)$/i.test(entry.name), `Source code must not be placed in Content: ${full}`);
    if (!/\.(?:uasset|umap)$/i.test(entry.name)) continue;
    const relative = path.relative(content, full).split(path.sep);
    requireCondition(relative.length >= 2 && layout.folders[relative[0]], `Resource outside the eight folders: ${full}`);
    requireCondition(layout.folders[relative[0]].some(prefix => entry.name.startsWith(prefix)), `Invalid asset prefix: ${full}`);
    const fd = fs.openSync(full, 'r');
    const magic = Buffer.alloc(4);
    try { requireCondition(fs.readSync(fd, magic, 0, 4, 0) === 4 && magic.readUInt32LE(0) === 0x9e2a83c1, `Not a real Unreal package (check Git LFS recovery): ${full}`); }
    finally { fs.closeSync(fd); }
    packages++;
  }
}
walk(content);
for (const entry of layout.examples) {
  requireCondition(fs.statSync(path.join(content, entry.file)).size > 128, `Empty example package: ${entry.file}`);
  if (entry.source) requireCondition(fs.statSync(path.join(content, entry.source)).isFile(), `Missing repository import source: ${entry.source}`);
}
for (const entry of fs.readdirSync(path.join(root, 'UnrealProject/Content'))) {
  requireCondition(!/\.(?:uasset|umap)$/i.test(entry), `Resource scattered in Content root: ${entry}`);
}
console.log(`PASS resource layout: ${Object.keys(layout.folders).length} folders, ${packages} real packages, ${layout.examples.length} required examples, no Content source code`);
