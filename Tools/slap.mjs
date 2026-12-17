// Render one open-palm smack. Run with node Tools/slap.mjs.
import { mkdirSync, writeFileSync, readFileSync } from 'node:fs';
import assert from 'node:assert/strict';

const rate = 24000;
const samples = new Float64Array(rate * .27);
let seed = 946;
function noise() {
    seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
    return seed / 2147483648 - 1;
}
const tau = 2 * Math.PI;
let bass = 0, mid = 0, high = 0;
for (let i = 0; i < samples.length; i++) {
    const t = i / rate;
    const decay = seconds => Math.exp(-t / seconds);
    const x = noise();
    bass += .07 * (x - bass);
    mid += .36 * (x - mid);
    high += .86 * (x - high);
    // Fast skin contact, palm cavity resonance, and a short diffuse room tail.
    const crack = (high - mid) * (1.8 * decay(.006) + .38 * decay(.018));
    const smack = (mid - bass) * (1.46 * decay(.015) + .085 * decay(.056));
    const body = .57 * Math.sin(tau * (176*t + 2.4*(1-decay(.009)))) * decay(.023);
    const pop = .32 * Math.sin(tau * 834*t) * decay(.009);
    const edge = Math.min(1, i/6, (samples.length-1-i)/480);
    samples[i] = edge * Math.tanh(1.7*(crack + smack + body + pop));
}
const data = Buffer.alloc(44 + 2*samples.length);
data.write('RIFF', 0);
data.writeUInt32LE(data.length-8, 4);
data.write('WAVEfmt ', 8);
data.writeUInt32LE(16, 16);
data.writeUInt16LE(1, 20);
data.writeUInt16LE(1, 22);
data.writeUInt32LE(rate, 24);
data.writeUInt32LE(rate*2, 28);
data.writeUInt16LE(2, 32);
data.writeUInt16LE(16, 34);
data.write('data', 36);
data.writeUInt32LE(data.length-44, 40);
const peak = Math.max(...samples.map(Math.abs));
samples.forEach((v,i) => data.writeInt16LE(Math.round(29300*v/peak), 44+2*i));
const dir = new URL('../Content/Audio/', import.meta.url);
mkdirSync(dir, {recursive:true});
const file = new URL('slap.wav', dir);
writeFileSync(file, data);
assert(readFileSync(file).equals(data));
