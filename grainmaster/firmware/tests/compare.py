import sys,numpy as np
d=sys.argv[1];a=np.fromfile(d+'/js.f32','f4').reshape(-1,2);b=np.fromfile(d+'/cpp.f32','f4').reshape(-1,2);k=0;print('%-16s %8s %8s %9s %10s'%('','simul.','firmware','ressembl.','ecart dB'))
for q in open(d+'/noms.txt'):
    n,s=q.rstrip('\n').split('\t');m=int(s)*48000;x,y=a[k:k+m],b[k:k+m];k+=m;r=lambda z:float(np.sqrt((z.astype('f8')**2).mean()))
    e=r(x-y);print('%-16s %8.4f %8.4f %9.4f %10.1f'%(n,r(x),r(y),float((x*y).sum()/(1e-12+np.sqrt(float((x**2).sum())*float((y**2).sum())))),20*np.log10((e+1e-9)/(r(x)+1e-9))))
