// node test.js : checks the app's maths and packet reading, and compares scores with the firmware.
const BL = require('./logic.js'), { execFileSync } = require('child_process'), fs = require('fs'), os = require('os'), path = require('path');
let bad = 0; const ok = (c, n) => { if (!c) bad++; console.log(c ? '  pass ' : '  FAIL ', n); };
let seed = 7; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
const spec = () => ({ f515: 100 + rnd() * 900 | 0, f555: 100 + rnd() * 900 | 0, f630: rnd() * 900 | 0, f680: rnd() * 600 | 0 });
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'bl-')), S = Array.from({ length: 200 }, spec), m = { bias: -1.7, w1: 2.4, w2: .6, ref: .31 };
fs.writeFileSync(dir + '/p.cpp', `#include "${path.resolve(__dirname, '../firmware/BristleLite/brush_core.h')}"
#include <stdio.h>
int main(){bl::Model m;uint8_t b[20];for(int i=0;i<20;i++){int v;if(scanf("%d",&v)!=1)return 1;b[i]=v;}if(!bl::unpackModel(b,20,m))return 2;bl::Spectrum s;while(scanf("%f %f %f %f",&s.f515,&s.f555,&s.f630,&s.f680)==4)printf("%f\\n",bl::plaqueScore(s,m));
bl::Core c;bl::In in;in.ms=1;in.pressureN=1.23f;c.tick(in);uint8_t q[bl::STATUS_LEN];bl::packStatus(q,c,in,-90,40);for(int v:q)printf("%d ",v);}`);
execFileSync('c++', ['-std=c++17', dir + '/p.cpp', '-o', dir + '/p']);
const out = execFileSync(dir + '/p', { input: [...BL.packModel(m)].join(' ') + '\n' + S.map(s => [s.f515, s.f555, s.f630, s.f680].join(' ')).join('\n') }).toString().trim().split('\n');
fs.rmSync(dir, { recursive: true });
ok(S.every((s, i) => Math.abs(BL.score(s, m) - out[i]) < .05), 'app and firmware give the same score for 200 readings');
const st = BL.parseStatus(new DataView(Uint8Array.from(out[200].trim().split(' ').map(Number)).buffer));
ok(st.state === 'idle' && st.pressure === 1.23 && st.roll === -90 && st.pitch === 40 && Math.abs(st.volts - 3.9) < .002, 'app reads a status packet the firmware made');
const g = () => (rnd() + rnd() + rnd() + rnd() - 2) * 1.2, make = (n, gap) => Array.from({ length: n }, (_, i) => ({ y: i % 2, x: [(i % 2) * gap + g() * .4, (i % 2) * .3 + g() * .3] }));
ok(BL.crossCheck(make(80, 1.5)).accuracy > .9, 'training separates clearly different readings');
const coin = BL.crossCheck(make(200, 0).map(s => ({ ...s, x: [g(), g()] }))).accuracy; ok(coin > .35 && coin < .65, `meaningless readings score like a coin toss (${Math.round(coin * 100)}%)`);
ok(BL.grade(10) === 'A' && BL.grade(60) === 'D' && BL.grade(null) === '–', 'grades');
ok(BL.advice(Array(12).fill(null), []).length === 1 && BL.advice([90, ...Array(11).fill(10)], []).some(t => /upper left, outside/.test(t)), 'tips name the worst zone');
process.exit(bad ? 1 : 0);
