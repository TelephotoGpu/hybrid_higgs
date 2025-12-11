#!/usr/bin/env node
'use strict';
// Lists hand-coded "magic" values tagged @@PLATFORM_MAGIC(NAME)@@ and checks
// them against platform_generated.h. NAME is a PLATFORM_<NAME> macro.
// Fails on unknown NAME; reports REVIEW when the macro's value (decimal or
// hex) is not literally on the tagged line (e.g. bit ranges like [15:0]).
// Usage: check_magic.js [repo_root]   (run manually)
const fs = require('fs');
const path = require('path');
const cp = require('child_process');

const root = path.resolve(process.argv[2] || path.join(__dirname, '../../../..'));
const gen = fs.readFileSync(
  path.join(root, 'libs/riscv-baseband/c/inc/platform_generated.h'), 'utf8');
const macros = {};
for (const m of gen.matchAll(/#define PLATFORM_(\w+) \((\w+)\)/g)) {
  macros[m[1]] = Number(m[2]);
}

const out = cp.spawnSync('git', ['grep', '-nI', '@@PLATFORM_MAGIC(',
  '--', ':!libs/q-engine/piston/bin/check_magic.js', ':!doc'],
{ cwd: root, encoding: 'utf8', maxBuffer: 1 << 26 }).stdout || '';

let bad = 0, review = 0, ok = 0;
for (const line of out.split(/\r?\n/).filter(Boolean)) {
  const m = line.match(/^([^:]+):(\d+):([\s\S]*)$/);
  const tag = m[3].match(/@@PLATFORM_MAGIC\((\w+)\)@@/);
  if (!tag) { continue; }
  const name = tag[1];
  if (!(name in macros)) {
    console.log(`BAD    ${m[1]}:${m[2]}: unknown ${name}`);
    bad++;
    continue;
  }
  const v = macros[name];
  const body = m[3].replace(/@@PLATFORM_MAGIC\(\w+\)@@/, '');
  const nums = [...body.matchAll(/0[xX][0-9a-fA-F]+|\d+/g)].map(x => Number(x[0]));
  if (nums.includes(v)) { ok++; } else {
    console.log(`REVIEW ${m[1]}:${m[2]}: ${name}=${v}: ${m[3].trim()}`);
    review++;
  }
}
console.log(`${ok} ok, ${review} to review by hand, ${bad} bad`);
process.exit(bad ? 1 : 0);
