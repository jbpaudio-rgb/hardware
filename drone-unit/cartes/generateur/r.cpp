#include <bits/stdc++.h>
using namespace std; int W,H,NN,NT; vector<short> T,V; vector<int> ct,cv; vector<float> hi; struct Tm{int n,l,x,y;}; vector<Tm> tm_;
int id(int l,int y,int x){return (l*H+y)*W+x;}
struct Net{vector<array<int,2>> seg; vector<int> vias; vector<int> st,sv; vector<int> path; bool ok=true;};
int main(){ ifstream f("terms.txt"); f>>W>>H>>NN>>NT; tm_.resize(NT); for(auto&t:tm_)f>>t.n>>t.l>>t.x>>t.y; int C=W*H,N=2*C; T.resize(N);V.resize(N);
 fread(T.data(),2,N,fopen("trk.bin","rb")); fread(V.data(),2,N,fopen("via.bin","rb")); ct.assign(N,0);cv.assign(N,0);hi.assign(N,0);
 vector<Net> R(NN+1); vector<vector<Tm>> P(NN+1); for(auto&t:tm_)P[t.n].push_back(t);
 vector<int> mark(N,0); int stamp=0; auto disk=[&](float r){vector<array<int,2>> d;int k=ceil(r);for(int y=-k;y<=k;y++)for(int x=-k;x<=k;x++)if(x*x+y*y<r*r-1e-4)d.push_back({y,x});return d;};
 auto tt=disk(2.0),tv=disk(2.95),vv=disk(3.9); // unites de 0,2 mm
 auto stampN=[&](Net&r,int s){ for(int c:r.st)ct[c]+=s; for(int c:r.sv)cv[c]+=s; };
 auto build=[&](Net&r){ r.st.clear();r.sv.clear(); auto put=[&](int c,auto&D,vector<int>&o){int l=c/C,y=c%C/W,x=c%C%W;for(auto&d:D){int a=y+d[0],b=x+d[1];if(a<0||b<0||a>=H||b>=W)continue;int k=id(l,a,b);if(mark[k]!=stamp){mark[k]=stamp;o.push_back(k);}}};
  stamp++; for(int c:r.path)put(c,tt,r.st); for(int c:r.vias)for(int l=0;l<2;l++)put(c%C+l*C,tv,r.st); stamp++; for(int c:r.path)put(c,tv,r.sv); for(int c:r.vias)for(int l=0;l<2;l++)put(c%C+l*C,vv,r.sv);};
 vector<float> g(N); vector<int> from(N),seen(N,0); int sn=0; float pres=.6; vector<char> tgt(N,0);
 auto route=[&](int n){ Net&r=R[n]; r=Net(); auto&p=P[n]; if(p.size()<2)return; vector<int> tree; vector<char> done(p.size(),0); auto addp=[&](int i){done[i]=1; for(int l=0;l<2;l++)if(p[i].l==2||p[i].l==l)tree.push_back(id(l,p[i].y,p[i].x));}; addp(0);
  for(size_t k=1;k<p.size();k++){ vector<int> tg; int x1=1e9,x2=-1,y1=1e9,y2=-1; for(size_t i=0;i<p.size();i++)if(!done[i])for(int l=0;l<2;l++)if(p[i].l==2||p[i].l==l){int c=id(l,p[i].y,p[i].x);tgt[c]=1;tg.push_back(c);x1=min(x1,p[i].x);x2=max(x2,p[i].x);y1=min(y1,p[i].y);y2=max(y2,p[i].y);}
   auto h=[&](int c){int y=c%C/W,x=c%C%W;int dx=max({x1-x,x-x2,0}),dy=max({y1-y,y-y2,0});return (float)(max(dx,dy)+.414*min(dx,dy));};
   priority_queue<pair<float,int>,vector<pair<float,int>>,greater<>> q; sn++; for(int c:tree){g[c]=0;from[c]=-1;seen[c]=sn;q.push({h(c),c});} int hit=-1;
   while(!q.empty()){auto [fv,c]=q.top();q.pop(); if(fv>g[c]+h(c)+1e-3)continue; if(tgt[c]){hit=c;break;} int l=c/C,y=c%C/W,x=c%C%W;
    auto rel=[&](int d,float w){ if(seen[d]!=sn||g[c]+w<g[d]-1e-4){seen[d]=sn;g[d]=g[c]+w;from[d]=c;q.push({g[d]+h(d),d});}};
    for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++){if(!a&&!b)continue;int yy=y+a,xx=x+b;if(yy<0||xx<0||yy>=H||xx>=W)continue;int d=id(l,yy,xx);if(T[d]&&T[d]!=n&&!tgt[d])continue; rel(d,(a&&b?1.414f:1.f)*(1+hi[d]+pres*ct[d]));}
    int d=(1-l)*C+c%C; bool ok=true; for(int m:{c,d})if(V[m]&&V[m]!=n)ok=false; if(ok)rel(d,12+4*hi[c]+4*hi[d]+3*pres*(cv[c]+cv[d])); }
   for(int c:tg)tgt[c]=0; if(hit<0){r.ok=false;break;}
   for(size_t i=0;i<p.size();i++)if(!done[i]&&hit%C==p[i].y*W+p[i].x&&(p[i].l==2||p[i].l==hit/C)){addp(i);break;}
   int c=hit; r.path.push_back(c); while(from[c]>=0){int d=from[c]; r.path.push_back(d);tree.push_back(d); if(d%C==c%C)r.vias.push_back(c%C); else r.seg.push_back({d,c}); c=d;} }
  build(r); };
 vector<int> ord; for(int i=1;i<=NN;i++)ord.push_back(i); auto len=[&](int n){int a=1e9,b=0,c=1e9,d=0;for(auto&t:P[n]){a=min(a,t.x);b=max(b,t.x);c=min(c,t.y);d=max(d,t.y);}return b-a+d-c+(int)P[n].size()*100;}; sort(ord.begin(),ord.end(),[&](int a,int b){return len(a)<len(b);});
 set<int> bad(ord.begin(),ord.end());
 for(int it=0;it<240;it++){ for(int n:ord)if(bad.count(n)){stampN(R[n],-1);route(n);stampN(R[n],1);} bad.clear(); int cf=0,fail=0;
  for(int n:ord){auto&r=R[n]; if(!r.ok){fail++;bad.insert(n);} for(int c:r.path)if(ct[c]>1){hi[c]+=.4;cf++;bad.insert(n);} for(int c:r.vias)for(int l=0;l<2;l++)if(cv[c+l*C]>1){hi[c+l*C]+=.4;cf++;bad.insert(n);}}
  printf("%d conflits %d nets %zu echecs %d\n",it,cf,bad.size(),fail); fflush(stdout); if(bad.empty())break; pres=min(pres*1.25f,60.f); if(bad.size()<=6&&it%4==3){ vector<array<int,2>> cc; for(int n:bad)for(int c:R[n].path)if(ct[c]>1)cc.push_back({c%C/W,c%C%W}); int rad=20+(it%20)*3; for(int n:ord)if(!bad.count(n)){bool nr=false;for(int c:R[n].path){int y=c%C/W,x=c%C%W;for(auto&q:cc)if(abs(q[0]-y)<rad&&abs(q[1]-x)<rad){nr=true;break;}if(nr)break;}if(nr)bad.insert(n);} pres=1.5; shuffle(ord.begin(),ord.end(),mt19937(it)); } if(it%20==19){pres=2; for(auto&h:hi)h*=.3f; for(int n:ord)bad.insert(n);} }
 ofstream o("out.txt"); for(int n=1;n<=NN;n++){ if(!R[n].ok)cerr<<"ECHEC net "<<n<<"\n"; for(auto&s:R[n].seg)o<<"s "<<n<<" "<<s[0]/C<<" "<<s[0]%C%W<<" "<<s[0]%C/W<<" "<<s[1]%C%W<<" "<<s[1]%C/W<<"\n"; for(int v:R[n].vias)o<<"v "<<n<<" "<<v%W<<" "<<v/W<<"\n";} }
