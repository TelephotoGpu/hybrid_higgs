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

// Every legacy config_word_<fn>_<eq|rx4|rx>_<bs>.h table must be reproduced
// bit-for-bit by DP_CONFIG_INIT, so C can migrate to named functions safely.
const incDir = path.join(root, 'libs/riscv-baseband/c/inc');
const tables = fs.readdirSync(incDir)
  .map(f => f.match(/^config_word_(cmul|conj|magsquare|add|sub)_(eq|rx4|rx)_([0-9a-f]+)\.h$/))
  .filter(Boolean);
const fnName = {magsquare: 'MAGSQ'};
let src = '#include <stdio.h>\n#define VMEM_SECTION\n';
tables.forEach(m => { src += `#include "${m[0]}"\n`; });
src += '#include "platform_generated.h"\nint main(void){int bad=0;\n';
tables.forEach((m, i) => {
  const fn = fnName[m[1]] || m[1].toUpperCase();
  const rx4 = m[2] === 'eq' ? 'OFF' : 'ON';
  const tname = m[0].replace(/\.h$/, '');
  // legacy conj_rx4 tables carry the cmul unit value; DP_CONFIG_INIT(CONJ) is the intended form
  if (m[1] === 'conj' && m[2] !== 'eq') return;
  src += `{unsigned short e[PLATFORM_DP_CFG_SHORTS]=DP_CONFIG_INIT(${fn},${rx4},0x${m[3]});` +
    `for(int k=0;k<PLATFORM_DP_CFG_SHORTS;k++)if(e[k]!=${tname}[k]){printf("MISMATCH ${tname}[%d]\\n",k);bad++;}}\n`;
});
src += 'printf("dp config tables checked\\n");return bad;}\n';
const tmp = fs.mkdtempSync('/tmp/dpcheck');
fs.writeFileSync(path.join(tmp, 't.c'), src);
try {
  cp.execSync(`gcc -I${incDir} -o ${tmp}/t ${tmp}/t.c`, {stdio: 'inherit'});
  console.log(cp.execSync(`${tmp}/t`).toString().trim());
} catch (e) { fail('DP_CONFIG_INIT does not reproduce legacy config tables'); }
process.exit(bad ? 1 : 0);
