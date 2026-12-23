// Compare le moteur C++ au simulateur, avec le meme generateur aleatoire des deux cotes.
const fs=require('fs'),cp=require('child_process');let sd;const rnd=()=>{sd^=sd<<13;sd>>>=0;sd^=sd>>>17;sd^=sd<<5;sd>>>=0;return (sd>>>8)/16777216};
Math.random=rnd;require(require('path').join(__dirname,'../../simulateur/dsp.js'));
const src=fs.readFileSync(require('path').join(__dirname,'../../simulateur/index.html'),'utf8'),F=eval(src.match(/const FACT=(\[\[[\s\S]*?\]\])\n\.map/)[1]);
const cases=[];for(const a of F)cases.push([a[0],{v:a[1],mode:a[2],type:a[3],speed:a[4],slew:a[5],osc2:a[6],wire:a[8],wamt:a[9],mut:a[10],ds:0,kick:0,fz:0}]);
for(let k=0;k<9;k++)cases.push(['accident'+(k+1),{v:[.4,.2,.1,.4,0,.2,.5,.5],mode:0,type:1,speed:.45,slew:.2,osc2:7,wire:0,wamt:.5,mut:0,ds:1<<k,kick:0,fz:0}]);
cases.push(['CLEAN MANUAL',{v:[.36,.18,.12,.55,0,.12,.4,.25],mode:5,type:0,speed:.2,slew:.7,osc2:7,wire:0,wamt:0,mut:0,ds:0,kick:0,fz:0}]);
const N=48000*8,st=(L,R)=>{let e=0,h=0,p=0,w=[],q=0;for(let i=0;i<L.length;i++){e+=L[i]**2;h+=(L[i]-(i?L[i-1]:0))**2;p=Math.max(p,Math.abs(L[i]));q+=L[i]**2;if(i%2400==2399){w.push(Math.sqrt(q/2400));q=0}}
 return [Math.sqrt(e/L.length),h/(e+1e-9),p]};
let bad=0;for(const [n,p] of cases){sd=12345;const d=new ChaosDSP(48000);Object.assign(d.p,p,{on:1,vol:.8});const L=new Float32Array(N),R=new Float32Array(N);d.process(null,null,L,R);
 const b=cp.execFileSync('/tmp/dsp_test',[N,p.mode,p.type,p.speed,p.slew,p.osc2,p.wire,p.wamt,p.mut,p.ds,...p.v].map(String),{maxBuffer:1e9});const C=new Float32Array(b.buffer,b.byteOffset,b.length/4).filter((_,i)=>!(i&1));
 let num=0,a2=0,b2=0;const M=9600;for(let i=0;i<M;i++){num+=L[i]*C[i];a2+=L[i]**2;b2+=C[i]**2}const cor=num/Math.sqrt(a2*b2),A=st(L),B=st(C),dB=20*Math.log10(B[0]/A[0]),br=10*Math.log10(B[1]/A[1]);
 const nan=C.some(x=>x!==x),ok=!nan&&Math.abs(dB)<2&&Math.abs(br)<3&&B[2]<=.85;if(!ok)bad++;console.log(n.padEnd(14),'ressemblance 0,2 s',cor.toFixed(3),' niveau',dB.toFixed(1)+' dB',' brillance',br.toFixed(1)+' dB',' pic',B[2].toFixed(2),ok?'':'  <<<')}
console.log('hors tolerance :',bad)
