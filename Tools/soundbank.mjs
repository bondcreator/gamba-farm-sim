// Rebuild with node Tools/soundbank.mjs. No sample libraries or npm packages.
import { mkdirSync, writeFileSync, readFileSync } from 'node:fs';
import assert from 'node:assert/strict';

const out = new URL('../Content/Audio/', import.meta.url);
mkdirSync(out, {recursive:true});
const rate=24000, tau=2*Math.PI, sin=x=>Math.sin(tau*x);
let seed=0x315de23;
const random=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296);
const range=(lo,hi)=>lo+(hi-lo)*random();
let track, length, total=0, count=0;
function begin(seconds) {
    length=seconds;
    track=new Float64Array(Math.round(seconds*rate));
}
// All voices wrap across the loop boundary. For one-shots, trim long tails.
function render(start,duration,gain,sample,loop=false) {
    const base=Math.round(start*rate);
    const n=Math.round(rate*duration);
    for(let j=0; j<n; j++) {
        const index=base+j;
        if(index>=track.length && !loop) break;
        const x=j/n;
        track[index%track.length]+=gain*sample(j/rate,x);
    }
}
function pitch(start,duration,from,to,gain,decay=5,attack=.003,loop=false) {
    render(start,duration,gain,(t,x)=>sin(t*(from+(to-from)*x*.5))*
      Math.min(1,t/attack,(1-x)*15)*Math.exp(-decay*x),loop);
}
// Low pass minus a second low pass gives a soft band of noise.
function band(low,high) {
    let a=0,b=0;
    const alpha=1-Math.exp(-tau*low/rate), beta=1-Math.exp(-tau*high/rate);
    return ()=>{
        const white=2*random()-1;
        a+=alpha*(white-a);
        b+=beta*(white-b);
        return b-a;
    };
}
function brush(start,duration,low,high,gain,decay=4,attack=.008,loop=false) {
    const noise=band(low,high);
    render(start,duration,gain,(t,x)=>noise()*Math.min(1,t/attack,(1-x)*10)*Math.exp(-decay*x),loop);
}
function scatter(n,duration,fn) {
    for(let i=0;i<n;i++) fn(random()*duration);
}
function save(name,peak=.65) {
    // Remove DC and limit transient peaks gently before PCM conversion.
    let dc=0, top=0, energy=0;
    for(let i=0;i<track.length;i++) {
        dc+=.006*(track[i]-dc);
        const edge=Math.min(i,track.length-1-i);
        track[i]=(track[i]-dc)*Math.min(1,edge/42);
        top=Math.max(top,Math.abs(track[i]));
    }
    const data=Buffer.alloc(44+2*track.length);
    data.write('RIFF',0);
    data.writeUInt32LE(data.length-8,4);
    data.write('WAVEfmt ',8);
    data.writeUInt32LE(16,16);
    data.writeUInt16LE(1,20);
    data.writeUInt16LE(1,22);
    data.writeUInt32LE(rate,24);
    data.writeUInt32LE(rate*2,28);
    data.writeUInt16LE(2,32);
    data.writeUInt16LE(16,34);
    data.write('data',36);
    data.writeUInt32LE(track.length*2,40);
    for(let i=0;i<track.length;i++) {
        const v=peak*Math.tanh(1.35*track[i]/top)/Math.tanh(1.35);
        assert(Number.isFinite(v) && Math.abs(v)<1);
        data.writeInt16LE(Math.round(v*32767),44+2*i);
        energy+=v*v;
    }
    const rms=Math.sqrt(energy/track.length);
    assert(rms>.002 && rms<.315);
    const path=new URL(name+'.wav',out);
    writeFileSync(path,data);
    assert(readFileSync(path).equals(data));
    count++;
    total+=data.length;
    console.log(name, length+'s', (20*Math.log10(rms)).toFixed(1)+' dB RMS');
}

// Boots land heel first, then toe. Earth, wooden flooring and shallow water.
for(const floor of ['step','woodstep','splash']) {
    begin(.38);
    for (const t of [0,.064]) {
        pitch(t,.13,130,51,t===0?.42:.19,6);
        brush(t,.16,50,480,1.5);
    }
    if(floor==='step') {
        brush(.032,.25,440,6700,.35,3,.038);
        scatter(34,.15,t=>brush(t,.028,1300,8000,range(.03,.21)));
    }
    if(floor==='woodstep') {
        for (const f of [178,284,719,1260]) pitch(.005,.25,f,f*.99,52/f,7);
        brush(.001,.11,2400,6500,.42);
    }
    if(floor==='splash') {
        brush(.01,.27,180,4300,1.1,3,.023);
        scatter(38,.25,t=>pitch(t,.072,range(260,1200),range(1200,3000),range(.018,.082)));
    }
    save(floor,.41);
}
begin(.58);
brush(0,.17,450,2500,1.45,1.5,.091);
pitch(.103,.21,146,40,.64);
for(const f of [830,1422,2270]) pitch(.102,.25,f,f*.97,.081);
brush(.115,.35,85,880,2.4,3);
scatter(110,.32,t=>brush(.1+t,.041,400,7200,range(.025,.55)*(1-t*2)));
save('dig');

begin(.42);
brush(.012,.28,850,5800,.4,3,.03);
for(const t of [0,.044,.127]) {
    pitch(t,.095,580,270,.17);
    brush(t,.042,1300,5600,.56);
}
brush(.164,.19,45,550,1.6);
pitch(.17,.19,249,105,.3);
save('plant',.55);

begin(.46);
brush(0,.27,1200,7200,.62,2,.05);
brush(.07,.11,150,1900,1.5);
pitch(.078,.133,235,618,.48);
pitch(.13,.28,660,660,.16);
pitch(.173,.26,988,988,.14);
save('harvest');
for(const name of ['eat','feed']) {
    begin(.75);
    for(const t of [0,.167,.365]) {
        brush(t,.145,80,1670,1);
        scatter(25,.078,d=>brush(t+d,.019,1050,7800,range(.18,.8)));
    }
    pitch(.47,.27,name==='eat'?494:659,name==='eat'?494:659,.12);
    save(name,.52);
}

// A consistent plucked string and chime palette for menus and milestones.
function pluck(t,f,d,gain) {
    for(const [ratio,volume] of [[1,1],[2,.35],[3.002,.17],[4.016,.09]]) {
        pitch(t,d,f*ratio,f*ratio*.999,gain*volume,4+ratio*.5);
    }
    brush(t,.047,400,5000,gain*.44);
}
function motif(name,notes,beat,tail,peak) {
    begin(beat*(notes.length-1)+tail);
    notes.forEach((m,i)=>pluck(i*beat,440*2**((m-69)/12),tail,.64));
    save(name,peak);
}
motif('click',[81],0,.094,.23);
motif('open',[62,69],.052,.23,.36);
motif('close',[69,62],.05,.21,.36);
motif('buy',[86,81,78],.053,.31,.49);
motif('sell',[74,81,86],.071,.42,.54);
motif('ripe',[81,86],.095,.52,.28);
motif('error',[46,45],.095,.18,.41);
motif('start',[50,57,62,66,69,74],.079,.91,.48);
motif('visitor',[76,73,69],.17,.7,.37);
motif('sleep',[69,66,62,57],.21,1.4,.38);
motif('dawn',[62,66,69,76],.19,1.04,.36);
motif('dusk',[57,52,50,46],.29,1.35,.44);
motif('marriage',[62,66,69,74,73,76,81],.148,1.29,.37);
motif('rare',[74,78,81,86,90],.092,1.12,.55);
motif('victory',[50,57,62,66,69,74,76,78,81,78,74],.15,1.86,.58);
motif('death',[50,48,45,38],.35,2.3,.58);
begin(1.56);
for(const t of [0,.28,.75]) {
    pitch(t,.18,410,780,.2,1,.051);
    pitch(t+.18,.16,780,490,.2,2);
}
pluck(.35,1318,.94,.14);
pluck(.74,988,.78,.14);
save('baby',.23);
begin(1.25);
for(const t of [0,.18,.34]) {
    brush(t,.25,80,900,2);
    pitch(t,.18,230,168,.58);
    pitch(t,.15,609,606,.21);
}
pluck(.42,440,.68,.28);
pluck(.53,659,.68,.28);
save('expand');

begin(.67);
for (const t of [0,.21]) {
    pitch(t,.33,112,43,.84);
    brush(t,.18,45,320,2);
}
save('hurt',.49);
for(const name of ['charge','threat']) {
    const fast=name==='charge';
    begin(fast?1.45:3.4);
    for(const f of [145,151,303,433,705,986]) {
        pitch(0,length,f,fast?f*.49:f*.97,125/f,fast?2:4,.016);
    }
    brush(0,length,40,380,2.8,2,.16);
    brush(0,length,730,4200,.27,3);
    save(name,fast?.78:.54);
}

// Seam-safe looping beds. Keep them quiet underneath speech and tools.
begin(13);
const wind=band(52,730);
render(0,length,1,(t,x)=>wind()*(.62+.15*sin(x*2)+.17*sin(x*5)+.05*sin(x*11)));
save('breeze',.075);
begin(15);
for(const t of [.7,4.8,11.3,12.2]) {
    const f=range(1700,2480);
    for(const offset of [0,.13,.3]) {
        pitch(t+offset,.108,f,f*1.45,.24,1,.026);
        pitch(t+offset+.1,.12,f*1.45,f*.89,.19,2);
    }
}
brush(0,length,150,1700,.065,0,.9);
save('day',.063);
begin(12);
for(const f of [3000,3580,4160]) {
    for(let t=0;t<11;t+=range(.52,1.43)) {
        for(let j=0;j<5;j++) pitch(t+j*.053,.04,f,f+200,.19,1,.013);
    }
}
brush(0,length,400,1900,.092,0,.5);
save('night',.064);
begin(9);
const hiss=band(145,7400);
render(0,length,.46,()=>hiss());
scatter(640,9,t=>brush(t,.075,180,range(700,4800),range(.06,.56),6,.001,true));
save('rain',.18);
begin(9);
const rush=band(180,3700);
render(0,length,.44,()=>rush());
scatter(410,9,t=>pitch(t,.092,range(320,1150),range(1250,2480),range(.01,.092),6,.006,true));
save('stream',.14);

begin(14);
const rotor=band(45,630), turbine=band(590,3400);
render(0,length,1,t=>{
    const pulse=(.5+.5*sin(18*t+.22*sin(.53*t)))**5;
    const blades=(rotor()*2.5+.19*sin(54*t)+.17*sin(91*t))*(.28+pulse);
    const distance=Math.min(.05+t/4,1,(14-t)/4);
    const duck=t>=4 && t<10 ? 1-.59*Math.min(1,t-4,10-t) : 1;
    return distance*duck*(blades+.17*turbine()+.047*sin(465*t+sin(t)));
});
save('helicopter',.65);
begin(10);
let phase=0;
render(0,length,1,t=>{
    phase+=(540-193*Math.cos(Math.PI*t))/rate;
    return sin(phase)+.18*sin(phase*2)+.12*sin(phase*3);
});
save('siren',.26);
begin(2);
brush(0,.6,120,8500,.94);
brush(.033,1.96,30,530,4,3);
pitch(.036,1.85,84,24,.86);
scatter(90,1.4,t=>brush(t,.22,150,6200,.9*Math.exp(-2*t)));
save('blast',.93);
begin(1);
for(const t of [0,.103,.214,.35,.452]) {
    brush(t,.142,550,7400,1.4,6,.001);
    pitch(t,.19,165,58,.42);
    brush(t+.016,.47,50,800,1.72);
}
save('shots',.83);
assert(total<10000000);
console.log(count+' sounds, '+total+' bytes');
