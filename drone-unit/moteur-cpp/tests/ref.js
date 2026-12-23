let x=0x12345678|0;Math.random=()=>{x^=x<<13;x^=x>>>17;x^=x<<5;return (x>>>8)*5.9604644775390625e-8};
const N=require('../../simulateur/dsp.js'),fs=require('fs'),V=require('./vs.json');const [,,m,sec,out]=process.argv;const n=new N(48000);n.msg({t:'all',v:V[m]});
const o=new Float32Array(sec*96000),l=new Float32Array(48),r=new Float32Array(48),P=[[.2,.5],[.5,.7],[.8,.9]];
for(let b=0;b<sec*1000;b++){if(b==sec*500)n.msg({t:'touch',p:P});if(b==sec*750)n.msg({t:'touch',p:[]});n.process(l,r,48);for(let i=0;i<48;i++){o[(b*48+i)*2]=l[i];o[(b*48+i)*2+1]=r[i]}}
fs.writeFileSync(out,Buffer.from(o.buffer));
