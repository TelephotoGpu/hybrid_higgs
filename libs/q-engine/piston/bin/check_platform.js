#!/usr/bin/env node
'use strict';
// Verifies that hand-maintained HDL/Scala/C values agree with lib/constants.js.
const fs = require('fs');
const path = require('path');
const cp = require('child_process');
const c = require('../lib/constants');
const root = path.join(__dirname, '../../../..');
let bad = 0;
const fail = m => { console.error('MISMATCH: ' + m); bad++; };

const files = cp.execSync(
  "grep -rlE 'VMEM_DEPTH *= *[0-9]+' fpgas libs/q-engine/hdl --include=*.v --include=*.sv",
  {cwd: root}).toString().split('\n').filter(Boolean);
for (const f of files) {
  const t = fs.readFileSync(path.join(root, f), 'utf8');
  for (const line of t.split('\n')) {
    if (/NOT USED/.test(line)) continue;
    const m = line.match(/VMEM_DEPTH *= *(\d+)/);
    if (!m) continue;
    if (Number(m[1]) !== c.vmemDepth) fail(`${f}: VMEM_DEPTH=${m[1]} expected ${c.vmemDepth}`);
  }
}
const gen = fs.readFileSync(path.join(root, 'libs/riscv-baseband/c/inc/platform_generated.h'), 'utf8');
if (!gen.includes(`PLATFORM_VMEM_DEPTH (${c.vmemDepth})`)) fail('platform_generated.h is stale; rerun gen_platform.js');
console.log(`checked ${files.length} HDL files`);
process.exit(bad ? 1 : 0);
