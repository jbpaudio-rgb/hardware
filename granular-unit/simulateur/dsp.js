// MIETTES v2 : TAPE > GRAIN > RESON > BREAK > SPACE, 40 reglages, 4 modulateurs. Entree, memoire, grains et sortie stereo.
const TAU=Math.PI*2,NV=24,NB=1024,CT=32;
const cl=(x,a=0,b=1)=>x<a?a:x>b?b:x;
const IDS='SPEED START LEN SLICE SHUF STUT WOW MEM SIZE DENS SPRAY PITCH STACK BACK WARP MIX NOTE CHORD DECAY DAMP DETUN CUT RESO RWET DRIVE FOLD CRUSH RATE RING GATE TILT BWET TIME FBACK SHIM ROOM TAIL TONE DUCK SWET'.split(' ');
const X=Object.fromEntries(IDS.map((k,i)=>[k,i]));
const DEF=[.75,0,1,.6,0,0,0,.95, .6,.62,.12,.5,0,0,.5,0, .4,.15,.6,.4,.12,.5,.1,0, 0,0,0,0,0,0,.5,1, .5,.35,0,.4,.5,.6,0,.25];
const SLN=[1,2,3,4,6,8,12,16,24,32];
const GCH=[[12,-12],[7,12,-5],[4,7,12],[3,7,12],[5,7,12]];
const RCH=[[0,0,12,12,-12,24],[0,7,12,19,-12,24],[0,3,7,12,15,-12],[0,4,7,12,16,-12],[0,5,7,12,17,-5],[0,3,7,10,14,-12],[0,4,7,11,14,-12],[0,2,7,9,14,-12],[0,1,6,7,13,-12],[0,6,11,17,22,-13]];
// horloge : divisions en temps (1 = une noire)
const DIVM=[32,16,8,4,3,2,1.5,1,.75,.5,1/3,.25,1/6,.125],DIVT=[1/8,1/6,1/4,1/3,3/8,1/2,2/3,3/4,1,1.5,2],DIVG=[1/8,1/6,1/4,1/3,1/2,1,2];
const pres=(L,x)=>L.reduce((a,b)=>Math.abs(Math.log(b/x))<Math.abs(Math.log(a/x))?b:a);
const at=(L,v)=>L[Math.min(L.length-1,v*L.length|0)];
class GrainDSP{
 constructor(sr){
  this.sr=sr;this.max=Math.floor(sr*60/NB)*NB;for(const k of ['B','C','U','V'])this[k]=new Float32Array(this.max);this.pk=new Float32Array(this.max/NB+1);
  this.len=0;this.st=0;this.w=0;this.u=0;this.uS=0;this.uN=0;this.recG=0;this.next=0;this.lvl=0;this.fade=0;this.g=0;this.dry=0;this.pend=0;
  this.r=0;this.ro=0;this.xf=0;this.sl=-1;this.to=0;this.rep=1;this.sk=null;this.spd=0;this.gm=0;
  this.v=Array.from({length:NV},()=>({on:0}));
  this.e=Float32Array.from(DEF);this.m=[0,0,0,0];this.mp=[0,.3,.6,.1];this.mh=[0,0,0,0];this.mt=[0,0,0,0];this.mx=[.3,.41,.52,.63];this.env=0;this.c=0;this.wp=0;this.wn=0;this.wt=0;
  this.cb=Array.from({length:6},()=>new Float32Array(4096));this.ci=0;this.cd=new Float32Array(6);this.cl=new Float32Array(6);this.f=[0,0,0,0];
  this.hc=1;this.hl=0;this.hr=0;this.rp=0;this.gt=0;this.go=1;this.gs=1;this.tl=[0,0];
  this.dn=Math.ceil(sr*1.3);this.eL=new Float32Array(this.dn);this.eR=new Float32Array(this.dn);this.ei=0;this.et=sr*.3;this.sh=0;this.el=0;this.er=0;
  const k=sr/48000;this.dl=[2473,3109,3677,4421].map(n=>new Float32Array(Math.round(n*k)));this.di=[0,0,0,0];this.df=[0,0,0,0];this.ap=[347,563].map(n=>new Float32Array(Math.round(n*k)));this.ai=[0,0];
  this.bt=0;this.arm=0;this.kp=0;this.kn=0;this.p={sync:0,bpm:120,smod:1,srec:1,tst:0,on:0,vol:.5,v:[...DEF],D:[[],[],[],[]],mr:[.4,.5,.3,.5],ms:[0,3,4,6],by:[0,0,0,0,0],freeze:0,play:1,scat:0,stut:0,touch:-1,env:0,gch:0,gam:0,mute:0};
 }
 cmd(m){if((m.load||m.c==='undo'||m.c==='wipe')&&this.st>1&&this.p.on)this.pend=m;else this.exec(m)}
 exec(m){
  if(m.c==='start'){this.bt=0;this.gn=-1;if(this.st>1){this.u=0;this.sl=-1;if(this.st===2)this.w=0}return}
  if(m.c==='beat'){let d=m.b-this.bt;d-=Math.round(d/4)*4;if(Math.abs(d)>.12)this.bt+=d;else this.bt+=d*.25;if(this.bt<0)this.bt+=4;return}
  // cale sur la mesure : REC attend le prochain premier temps
  if(m.c==='rec'&&!m.now&&this.p.sync&&this.p.srec&&(this.st===0||this.st===1)){this.arm^=1;return}
  if(m.c==='wipe'||m.c==='undo'||m.load)this.arm=0;
  if(m.load){const [a,b]=m.load,n=Math.min(a.length,this.max);this.B.fill(0);this.C.fill(0);this.B.set(a.subarray(0,n));this.C.set((b||a).subarray(0,n));this.len=n;this.st=2;this.w=this.u=this.r=0;this.uN=0;this.seam();this.peaks()}
  else if(m.c==='rec'){
   if(this.st===0){this.len=0;this.w=0;this.pk.fill(0);this.uN=0;this.st=1}else if(this.st===1)this.close();
   else if(this.st===2){this.uS=this.w;this.uN=0;this.st=3}else this.st=2}
  else if(m.c==='undo'){if(this.st===1)return this.wipe();if(this.st===3)this.st=2;this.recG=0;const n=Math.min(this.uN,this.len);for(let i=0,j=this.uS;i<n;i++){let t=this.B[j];this.B[j]=this.U[j];this.U[j]=t;t=this.C[j];this.C[j]=this.V[j];this.V[j]=t;if(++j>=this.len)j=0}if(n)this.peaks()}
  else if(m.c==='wipe')this.wipe()}
 wipe(){this.st=0;this.len=0;this.w=this.u=this.r=0;this.uN=0;this.pk.fill(0);for(const v of this.v)v.on=0}
 close(){this.len=this.w;if(this.len<this.sr*.08)return this.wipe();this.w=0;this.u=this.r=0;this.st=2;this.recG=0;this.seam()}
 seam(){const n=Math.min(240,this.len>>2);for(let i=0;i<n;i++){for(const A of [this.B,this.C]){A[i]*=i/n;A[this.len-1-i]*=i/n}}}
 peaks(){this.pk.fill(0);for(let i=0;i<this.len;i++){const a=Math.max(Math.abs(this.B[i]),Math.abs(this.C[i])),k=i>>10;if(a>this.pk[k])this.pk[k]=a}}
 rd(x){const L=this.len,B=this.B,C=this.C;x%=L;if(x<0)x+=L;const a=x|0,b=a+1>=L?0:a+1,f=x-a;this.yr=C[a]+(C[b]-C[a])*f;return B[a]+(B[b]-B[a])*f}
 // tous les 32 echantillons : modulateurs, puis valeur reelle des 40 reglages
 ctl(){
  const p=this.p,sr=this.sr,R=Math.random;
  for(let i=0;i<4;i++){const f=.02*Math.pow(1500,p.mr[i]);let q,nw=0;if(p.sync&&p.smod){q=this.bt/at(DIVM,p.mr[i]);q-=Math.floor(q);nw=q<this.mp[i]?1:0}else{q=this.mp[i]+f*CT/sr;if(q>=1){q-=1;nw=1}}this.mp[i]=q;const s=p.ms[i];let y;
   if(nw){this.mh[i]=this.mt[i];this.mt[i]=R()*2-1;this.mx[i]=3.93*this.mx[i]*(1-this.mx[i])}
   if(s===0)y=Math.sin(TAU*q);else if(s===1)y=1-2*q;else if(s===2)y=q<.5?1:-1;else if(s===3)y=this.mt[i];
   else if(s===4){const c=.5-.5*Math.cos(Math.PI*q);y=this.mh[i]+(this.mt[i]-this.mh[i])*c}else if(s===5)y=this.mx[i]*2-1;else y=Math.min(1,this.env*3.2);
   this.m[i]=y}
  for(let k=0;k<40;k++){let t=p.v[k];for(let i=0;i<4;i++){const d=p.D[i][k];if(d)t+=d*this.m[i]*.6}t=cl(t);this.e[k]+=(t-this.e[k])*.3}
  const e=this.e;let b=e[X.PITCH]-.5,s=b*48;const g=p.gam;if(g===0)s=Math.round(s);else if(g===1){const o=Math.floor(s/12)*12,z=s-o;s=o+(z<3.5?0:z<9.5?7:12)}else if(g===2)s=Math.round(s/12)*12;this.semi=s;
  // detentes : -1, 0 et +1 restent justes
  const d=(e[X.SPEED]-.5)*4;this.sp=Math.abs(d-1)<.05?1:Math.abs(d+1)<.05?-1:Math.abs(d)<.05?0:d;
  this.wt+=(this.wn-this.wt)*.02;if(R()<.01)this.wn=R()*2-1;this.wp+=CT/sr*TAU*5.3;const w=e[X.WOW]*e[X.WOW];this.wow=1+w*(.35*this.wt+.06*Math.sin(this.wp));
  this.size=sr*.006*Math.pow(110,e[X.SIZE]);const ov=.12*Math.pow(100,e[X.DENS]);this.gap=this.size/ov;this.gq=0;if(p.sync&&!p.scat){const z=this.gap/sr*p.bpm/60;if(z>.09){this.gq=pres(DIVG,z);this.gap=Math.max(32,this.gq*60/p.bpm*sr)}}if(p.scat)this.gap=Math.min(this.gap,sr*.012);this.gG=p.scat?.6:ov<2?1:Math.pow(2/ov,.6);
  if(!this.gq&&this.next>1e8)this.next=0;const n=24+Math.round(e[X.NOTE]*48),C=at(RCH,e[X.CHORD]);this.cg=Math.pow(.001,1/(.6+Math.pow(e[X.DECAY],2)*40));
  for(let j=0;j<6;j++){const f=440*Math.pow(2,(n+12+C[j]-69+(j%2?1:-1)*e[X.DETUN]*e[X.DETUN]*(.2+j*.12))/12);this.cd[j]+=(cl(sr/f,8,4000)-this.cd[j])*(this.cd[j]?.25:1)}
  this.dmp=.04+.9*Math.pow(1-e[X.DAMP],1.5);const cu=e[X.CUT]-.5;this.hp=cu>.02;this.ff=2*Math.sin(Math.PI*Math.min(.16,(cu>0?20*Math.pow(300,cu*2):Math.abs(cu)<.02?9000:9000*Math.pow(.008,-cu*2))/sr));this.fq=1-.93*e[X.RESO];
  this.lv=Math.pow(2,1+15*Math.pow(1-e[X.CRUSH],1.6));this.hz=1+Math.pow(e[X.RATE],2)*60;this.rf=e[X.RING]<.01?0:12*Math.pow(300,e[X.RING])/sr;
  if((this.gt-=CT)<=0){this.gt=sr*(.03+R()*.12);this.go=R()<e[X.GATE]*.85?0:1}
  this.eT=sr*.008*Math.pow(150,e[X.TIME]);if(p.sync&&this.eT>sr*.045){const q=60/p.bpm*sr;let d=pres(DIVT,this.eT/q)*q;while(d>sr*1.25)d/=2;this.eT=d}this.fb=.55+.44*e[X.TAIL];this.tc=1-Math.exp(-TAU*(250*Math.pow(60,e[X.TONE]))/sr)}
 grain(){
  const p=this.p,e=this.e,v=this.v.find(q=>!q.on),R=Math.random;if(!v)return;const L=this.len;
  let s=this.semi,spr=Math.pow(e[X.SPRAY],2.5)*L*.5,pan=(R()*2-1)*cl(e[X.SPRAY]*1.6+e[X.STACK]*.5),n=this.size*(1+(R()-.5)*e[X.SPRAY]),d=R()<e[X.BACK]?-1:1,wr=(e[X.WARP]-.5)*2;
  if(R()<e[X.STACK]*.85){const c=GCH[p.gch];s+=c[R()*c.length|0]}
  if(p.freeze||p.touch>=0||Math.abs(this.sp)<.25)spr=Math.max(spr,this.sr*.012);
  if(p.scat){spr=L*.5;pan=R()*2-1;n*=.1+R();s+=[0,0,12,-12,7,24,-24,31][R()*8|0];if(R()<.45)d=-d;wr+=(R()-.5)*1.4}
  if(Math.abs(wr)<.04)wr=0;n=Math.max(48,n|0);
  v.on=1;v.x=this.r+(R()*2-1)*spr;v.d=d*Math.pow(2,s/12);v.k=Math.pow(2,wr*2.5/n);v.i=0;v.n=n;v.gl=Math.cos((pan+1)*Math.PI/4)*1.414;v.gr=Math.sin((pan+1)*Math.PI/4)*1.414;v.s=s;v.e=p.env;v.y=R()}
 process(I,J,OL,OR){
  const p=this.p,N=OL.length,sr=this.sr,B=this.B,C=this.C,sat=y=>Math.abs(y)<.9?y:Math.sign(y)*(.9+.1*Math.tanh((Math.abs(y)-.9)*10)),e=this.e,by=p.by;let mx=0;
  for(let k=0;k<N;k++){
   const x=I?I[k]:0,x2=p.mono||!J?x:J[k];this.g+=((p.on?p.vol*p.vol*1.7:0)-this.g)*.001;
   if(!p.on&&this.g<1e-5){OL[k]=OR[k]=0;continue}
   if(p.sync){const o=this.bt;this.bt+=p.bpm/60/sr;const n=Math.floor(this.bt);
    if(n!==Math.floor(o)){if(n%4===0&&this.arm){this.arm=0;this.exec({c:'rec',now:1});if(this.st===1)this.u=0}if(n>=256)this.bt-=256;this.kp=1;this.kf=0}
    if(this.gq){const g=Math.floor(this.bt/this.gq);if(g!==this.gn){this.gn=g;this.next=0}}}else this.arm=0;
   if(--this.c<=0){this.c=CT;this.ctl()}
   // --- enregistrement
   if(this.st===1){this.recG+=(1-this.recG)*.004;B[this.w]=x*this.recG;C[this.w]=x2*this.recG;const a=Math.max(Math.abs(x),Math.abs(x2)),q=this.w>>10;if(a>this.pk[q])this.pk[q]=a;if(++this.w>=this.max)this.close()}
   else if(this.st>1){const tg=this.st===3?1:0;this.recG+=(tg-this.recG)*.004;
    if(this.recG>1e-3){const w=this.w;if(this.uN<this.len){this.U[w]=B[w];this.V[w]=C[w];this.uN++}
     const kp=1-(1-e[X.MEM])*this.recG;B[w]=sat(B[w]*kp+x*this.recG);C[w]=sat(C[w]*kp+x2*this.recG);
     const q=w>>10;if(!(w&1023))this.pk[q]=0;const a=Math.max(Math.abs(B[w]),Math.abs(C[w]));if(a>this.pk[q])this.pk[q]=a}
    if(++this.w>=this.len)this.w=0}
   let l=0,r=0;const go=this.st>1&&p.play&&!this.pend;this.fade+=((go?1:0)-this.fade)*(this.pend?.012:.002);if(this.pend&&this.fade<.004){const c=this.pend;this.pend=0;this.exec(c)}
   if(this.st>1){
    // --- TAPE : tranches melangees, begaiement, pleurage
    const L=this.len,wL=Math.max(256,(.002+.998*Math.pow(e[X.LEN],2))*L),wA=e[X.START]*.999*L;
    this.spd+=((p.freeze||!p.play?0:(by[0]?1:this.sp*this.wow))-this.spd)*.0012;let nr;
    if(p.touch>=0){nr=this.r+(p.touch*L-this.r)*.0012;this.u=(((nr-wA)%L)+L)%L%wL;this.sl=-1;this.sk=null}
    else{
     this.u+=this.spd;if(this.u>=wL||this.u<0)this.u=((this.u%wL)+wL)%wL;
     const n=by[0]?1:at(SLN,e[X.SLICE]),z=wL/n,s=Math.min(n-1,this.u/z|0);
     if(s!==this.sl){this.sl=s;const R=Math.random;this.to=R()<e[X.SHUF]&&!by[0]?(R()*n|0)-s:0;this.rep=R()<e[X.STUT]&&!by[0]?[2,3,4,8,16][R()*5|0]:1}
     let q=this.u-s*z;if(this.rep>1)q%=z/this.rep;nr=wA+(s+this.to)*z+q;
     if(p.stut){const K=this.sk||(this.sk={o:this.r,q:0,n:0,L:p.sync?sr*30/p.bpm:Math.max(sr*.03,Math.min(sr*.5,wL/8))});nr=K.o+K.q;K.q+=this.spd<0?-1:1;if(Math.abs(K.q)>=K.L){K.q=0;if(++K.n%4===0)K.L=Math.max(sr*.012,K.L/2)}}else this.sk=null;
     if(Math.abs(nr-this.r-this.spd)>48){this.ro=this.r;this.xf=1}}
    this.r=nr;let t=this.rd(nr),t2=this.yr;if(this.xf>0){this.ro+=this.spd;const z=this.rd(this.ro);t=t*(1-this.xf)+z*this.xf;t2=t2*(1-this.xf)+this.yr*this.xf;this.xf-=1/200}
    const mo=Math.min(1,Math.abs(this.spd)*6);if(p.touch<0){t*=mo;t2*=mo}
    // --- GRAIN
    let gl=0,gr=0;const gw=by[1]&&!p.scat?0:p.scat?1:Math.max(e[X.MIX],p.freeze||p.touch>=0||Math.abs(this.sp)<.1?.85:0);this.gm+=(gw-this.gm)*.002;
    if(go&&--this.next<=0){if(this.gm>.002||gw>0)this.grain();if(this.gq)this.next=1e9;else this.next=this.gap*(1+(Math.random()-.5)*Math.min(1.6,e[X.SPRAY]*2.4+(p.scat?1.4:0)))}
    for(const v of this.v){if(!v.on)continue;const t=v.i/v.n;let a;
     if(v.e===0)a=.5-.5*Math.cos(TAU*t);else if(v.e===1)a=Math.min(1,t*40)*Math.exp(-5*t)*(1-t)*1.5;else if(v.e===2){const u=1-t;a=Math.min(1,u*40)*Math.exp(-5*u)*(1-u)*1.5}else a=Math.min(1,t*16,(1-t)*16)*.7;
     const s=this.rd(v.x)*a;gl+=s*v.gl;gr+=this.yr*a*v.gr;v.x+=v.d;v.d*=v.k;if(++v.i>=v.n)v.on=0}
    const a=Math.cos(this.gm*Math.PI/2),b=Math.sin(this.gm*Math.PI/2)*this.gG;l=(t*a+gl*b)*this.fade;r=(t2*a+gr*b)*this.fade}
   const ab=Math.max(Math.abs(l),Math.abs(r));this.env+=(ab-this.env)*(ab>this.env?.01:.0003);
   // --- RESON : six cordes accordees, puis filtre
   if(!by[2]){
    const wt=e[X.RWET];const q0=.25+.4*(1-this.cg),ml=l*q0,mr=r*q0,i=this.ci;let a=0,b=0;
    if(wt>.003||this.rz>1e-5){let mxr=0;for(let j=0;j<6;j++){const C=this.cb[j],d=this.cd[j],q=i-d+8192,z=q|0,f=q-z,y=C[z&4095]+(C[(z+1)&4095]-C[z&4095])*f;
      const o=this.cl[j]+=(y-this.cl[j])*this.dmp;C[i]=(j&1?mr:ml)*wt+o*Math.pow(this.cg,d/600)+1e-20;if(j&1)b+=y;else a+=y;mxr+=Math.abs(y)}this.rz=mxr;this.ci=(i+1)&4095}
    l=l*(1-wt*.85)+Math.tanh(a*1.3)*wt;r=r*(1-wt*.85)+Math.tanh(b*1.3)*wt;
    if(Math.abs(e[X.CUT]-.5)>.02||e[X.RESO]>.12){const F=this.f,c=this.ff,q=this.fq;for(let h=0;h<2;h++){F[0]+=c*F[1];const hi=l-F[0]-q*F[1];F[1]=cl(F[1]+c*hi,-3,3);const hr=r-F[2]-q*F[3];F[2]+=c*F[3];F[3]=cl(F[3]+c*hr,-3,3);if(h){if(this.hp){l=hi;r=hr}else{l=F[0];r=F[2]}}}}}
   // --- BREAK
   if(!by[3]){
    let a=l,b=r;const dr=e[X.DRIVE],fo=e[X.FOLD];
    if(dr>.005){const g=1+dr*dr*45,n=1/(1+dr*1.6);a=Math.tanh(a*g)*(dr*n+1-dr);b=Math.tanh(b*g)*(dr*n+1-dr)}
    if(fo>.005){const g=1+fo*fo*14;a+=(Math.sin(a*g*1.57)*.7-a)*Math.min(1,fo*4);b+=(Math.sin(b*g*1.57)*.7-b)*Math.min(1,fo*4)}
    if(this.rf){this.rp+=this.rf;if(this.rp>1)this.rp-=1;const s=Math.sin(TAU*this.rp),q=Math.min(1,e[X.RING]*8);a*=1-q+q*s*1.3;b*=1-q+q*s*1.3}
    if(--this.hc<=0){this.hc+=this.hz;this.hl=a;this.hr=b}if(this.hz>1.02){a=this.hl;b=this.hr}
    if(e[X.CRUSH]>.01){a=Math.round(a*this.lv)/this.lv;b=Math.round(b*this.lv)/this.lv}
    this.gs+=(this.go-this.gs)*.01;a*=this.gs;b*=this.gs;
    const T=this.tl;T[0]+=(a-T[0])*.09;T[1]+=(b-T[1])*.09;const t=(e[X.TILT]-.5)*2;if(Math.abs(t)>.03){const lo=t<0?1:1-t,hi=t>0?1+t*.8:1+t;a=T[0]*lo+(a-T[0])*hi;b=T[1]*lo+(b-T[1])*hi}
    const w=e[X.BWET];l+=(a-l)*w;r+=(b-r)*w}
   // --- SPACE : echo croise avec octave dans la boucle, puis reverb
   if(!by[4]){
    this.et+=(this.eT-this.et)*.00015;const n=this.dn,i=this.ei,sm=e[X.SHIM],w=e[X.SWET];
    const E=(A,d)=>{let q=i-d;while(q<0)q+=n;const z=q|0,f=q-z;return A[z]+(A[z+1>=n?0:z+1]-A[z])*f};
    let a=E(this.eL,this.et),b=E(this.eR,Math.min(n-3,this.et*1.02+7));
    if(sm>.01){const W=2400;this.sh=(this.sh+1)%W;const h1=this.sh/W,h2=(h1+.5)%1,g1=.5-.5*Math.cos(TAU*h1),dd=W*(1-h1)+2,de=W*(1-h2)+2,M=n-W-9,o=Math.min(this.et,M);a+=(E(this.eL,o+dd)*g1+E(this.eL,o+de)*(1-g1)-a)*sm;b+=(E(this.eR,o+dd)*g1+E(this.eR,o+de)*(1-g1)-b)*sm}
    this.el+=(a-this.el)*this.tc;this.er+=(b-this.er)*this.tc;a=this.el;b=this.er;
    const fb=e[X.FBACK]*1.06;this.eL[i]=Math.tanh(l+b*fb)+1e-20;this.eR[i]=Math.tanh(r*.8+a*fb)+1e-20;if(++this.ei>=n)this.ei=0;
    const ro=e[X.ROOM];let m=(l+r+a+b)*.35;for(let j=0;j<2;j++){const A=this.ap[j],q=this.ai[j],o=A[q],z=m+o*.6;A[q]=z;m=o-z*.6;this.ai[j]=q+1>=A.length?0:q+1}
    const D=this.dl,di=this.di,df=this.df,a0=D[0][di[0]],a1=D[1][di[1]],a2=D[2][di[2]],a3=D[3][di[3]],s=a0+a1,u=a0-a1,c=a2+a3,d=a2-a3;
    for(let j=0;j<4;j++){const h=(j===0?s+c:j===1?u+d:j===2?s-c:u-d)*.5*this.fb;df[j]+=(h-df[j])*Math.min(.9,this.tc*1.3);D[j][di[j]]=df[j]+m*.6+1e-20;if(++di[j]>=D[j].length)di[j]=0}
    const dk=1-e[X.DUCK]*Math.min(1,this.env*5);l=l*(1-w*w*.8)+(a*(1-ro*.7)+(a0+a2*.7)*ro)*w*dk;r=r*(1-w*w*.8)+(b*(1-ro*.7)+(a1+a3*.7)*ro)*w*dk}
   this.dry+=((p.mute?0:p.mon===1||(this.st&1)&&p.mon!==2?.7:0)-this.dry)*.002;
   l=Math.tanh((l+x*this.dry)*this.g*1.15);r=Math.tanh((r+x2*this.dry)*this.g*1.15);if(p.sync&&p.tst){// boite a rythmes d'essai, dans l'air et jamais dans IN
    this.kp*=.99985;this.kf+=(45+140*Math.pow(this.kp,9))/sr;const h=(this.bt+.5)%1/(p.bpm/60),y=(Math.sin(TAU*this.kf)*this.kp*this.kp*.5+(Math.random()-.5)*Math.exp(-h*70)*.35)*this.g;l+=y;r+=y}
   if(l!==l||r!==r){l=r=0;this.heal()}
   OL[k]=l;OR[k]=r;const a=Math.max(Math.abs(l),Math.abs(r));if(a>mx)mx=a}
  this.lvl=Math.max(mx,this.lvl*.92)}
 heal(){for(const A of [...this.cb,...this.dl,...this.ap,this.eL,this.eR,this.cl,this.f,this.df,this.tl])A.fill(0);this.el=this.er=this.env=0}
 report(){
  const n=this.st===1?this.w:this.len,w=new Float32Array(128),K=Math.max(1,Math.ceil(n/NB)),f=v=>((v/n)%1+1)%1;
  if(n)for(let x=0;x<128;x++){let a=Math.floor(x*K/128),b=Math.max(a+1,Math.floor((x+1)*K/128)),m=0;for(;a<b;a++)if(this.pk[a]>m)m=this.pk[a];w[x]=m}
  return{st:this.st,bt:this.bt,arm:this.arm,t:n/this.sr,r:n?f(this.r):0,w:n?this.w/n:0,lvl:this.lvl,wave:w,e:Array.from(this.e),m:[...this.m],g:this.v.filter(v=>v.on).map(v=>[f(v.x),v.i/v.n,v.s,v.y])}}
}
globalThis.GrainDSP=GrainDSP;const DIVN=['8 MES','4 MES','2 MES','1 MES','3/4','1/2','1/4.','1/4','1/8.','1/8','1/8T','1/16','1/16T','1/32'],tim=(v,b)=>{const t=.008*Math.pow(150,v),q=60/b;if(t<=.045)return'';let d=pres(DIVT,t/q);while(d*q>1.25)d/=2;return['1/32','1/16T','1/16','1/8T','1/16.','1/8','1/4T','1/8.','1/4','1/4.','1/2'][DIVT.indexOf(d)]};
globalThis.MIET={IDS,X,DEF,SLN,DIVN,at,tim};
if(typeof registerProcessor==='function')registerProcessor('miettes',class extends AudioWorkletProcessor{
 constructor(){super();this.d=new GrainDSP(sampleRate);this.n=0;this.port.onmessage=e=>e.data.p?this.d.p=e.data.p:this.d.cmd(e.data)}
 process(i,o){const a=i[0];this.d.process(a&&a[0],a&&a[1],o[0][0],o[0][1]||new Float32Array(128));if((this.n+=128)>1700){this.n=0;this.port.postMessage(this.d.report())}return true}});
