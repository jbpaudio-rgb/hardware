// Fait jouer le simulateur avec un hasard fixe et ecrit le scenario pour compare.cpp
const fs=require('fs');let s=1;Math.random=()=>{s=(Math.imul(s,1664525)+1013904223)>>>0;return (s>>>8)/16777216};
require('../../simulateur/dsp.js');require('../../simulateur/presets.js');
const {X,DEF}=MIET,N=48,SR=48000,out=process.argv[2],n=SR*8,a=new Float32Array(n),b=new Float32Array(n);
for(let i=0;i<n;i++){const t=i/SR,q=t%.5,f=220*2**([0,3,7,10,12,7,3,5][(t*2|0)%8]/12);a[i]=.6*Math.sin(6.28318*f*t)*Math.exp(-4*q);b[i]=.5*Math.sin(6.28318*f*1.5*t)*Math.exp(-3*q)}
const zero=()=>[0,1,2,3].map(()=>Array(40).fill(0)),seg=[];
const tex=T=>{const v=[...DEF],D=zero();for(const k in T[3])v[X[k]]=T[3][k];for(const [m,k,f] of T[6])D[m][X[k]]=f;return{v,D,mr:T[4],ms:T[5],env:T[1],gch:T[2]}};
const base={on:1,vol:.5,touch:-1,by:[0,0,0,0,0],gam:0,mon:0,mono:0,freeze:0,play:1,scat:0,stut:0};
TEX.forEach(T=>seg.push([T[0],1,5,{...base,...tex(T)},0]));
const P=tex(TEX[0]),V=tex(TEX[1]);
seg.push(['STUTTER',1,4,{...base,...P,stut:1},0],['SCATTER',1,4,{...base,...V,scat:1},0],['FREEZE',1,4,{...base,...V,freeze:1},0],['ANNEAU',1,3,{...base,...P,touch:.4},0],['COUPES',1,3,{...base,...V,by:[1,1,1,1,1]},0]);
seg.push(['COUCHE debut',1,3,{...base,...P},1],['COUCHE suite',0,2,{...base,...P},1],['COUCHE rejouee',0,8,{...base,...P},0],['UNDO',0,9,{...base,...P},2],['UNDO encore',0,9,{...base,...P},2],['VIDER',0,1,{...base,...P},3],['PRISE',0,3,{...base,...P},1],['PRISE jouee',0,6,{...base,...P},1]);
const f=[],o=[];const d0=new Float32Array(2*n);for(let i=0;i<n;i++){d0[2*i]=a[i];d0[2*i+1]=b[i]}fs.writeFileSync(out+'/src.f32',Buffer.from(d0.buffer));
let d;const I=new Float32Array(N),J=new Float32Array(N),L=new Float32Array(N),R=new Float32Array(N);let ph=0;
for(const [name,fresh,sec,p,c] of seg){if(fresh){s=1;d=new GrainDSP(SR);d.exec({load:[a,b]})}d.p=p;if(c)d.cmd({c:['','rec','undo','wipe'][c]});
 f.push(...p.v,...p.D.flat(),...p.mr,p.vol,p.touch,...p.ms,...p.by,p.env,p.gch,p.gam,p.mon,p.mono,p.on,p.freeze,p.play,p.scat,p.stut,fresh,sec,c);
 const w=new Float32Array(sec*SR*2);let k=0;for(let q=0;q<sec*1000;q++){for(let i=0;i<N;i++){ph+=330/SR;I[i]=.3*Math.sin(6.2831853*ph);J[i]=.2*Math.sin(6.2831853*ph*1.5)}d.process(I,J,L,R);for(let i=0;i<N;i++){w[k++]=L[i];w[k++]=R[i]}}o.push(Buffer.from(w.buffer))}
fs.writeFileSync(out+'/par.f32',Buffer.from(new Float32Array(f).buffer));fs.writeFileSync(out+'/js.f32',Buffer.concat(o));fs.writeFileSync(out+'/noms.txt',seg.map(q=>q[0]+'\t'+q[2]).join('\n'));
