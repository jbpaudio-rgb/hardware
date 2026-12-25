import pcbnew as K,subprocess,re,sys,os
p='grainmaster-principale';b=K.LoadBoard(p+'.kicad_pcb');K.ExportSpecctraDSN(b,p+'.dsn');t=open(p+'.dsn').read()
A=['/AUDIO_IN_L','/AUDIO_IN_R','Net-(J3-Pin_1)','Net-(J4-Pin_1)','/AUDIO_OUT_L','/AUDIO_OUT_R']
i=t.index('(class ');j=t.index('(circuit',i);c=t[i:j];noms=[]
for n in A:
    for q in(f'"{n}"',n):
        k=re.search(r'(?<=[\s])'+re.escape(q)+r'(?=[\s])',c)
        if k:c=c[:k.start()]+c[k.end():];noms.append(q);break
    else:print('absent',n)
via=re.search(r'\(use_via [^)]*\)',t[j:])[0];w=re.search(r'\(width (\d+)\)',t[j:])[1]
t=t[:i]+'(class audio '+' '.join(noms)+f'\n      (circuit\n        {via}\n      )\n      (rule\n        (width {w})\n        (clearance 750)\n      )\n    )\n    '+c+t[j:]
open(p+'.dsn','w').write(t)
if os.path.exists(p+'.ses'):os.remove(p+'.ses')
subprocess.run(['timeout','200','xvfb-run','-a','java','-jar',os.path.expanduser('~/freerouting-1.9.0.jar'),'-de',p+'.dsn','-do',p+'.ses','-mp','25','-mt','0'],stdout=open(p+'.log','w'),stderr=subprocess.STDOUT);print(noms,os.path.exists(p+'.ses'))
