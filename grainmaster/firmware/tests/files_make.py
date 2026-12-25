"""Fabrique une carte FAT32 avec des WAV de toutes sortes. python3 files_make.py carte.img [dossier]"""
import sys,os,struct,math,subprocess,random
img=sys.argv[1];d=sys.argv[2] if len(sys.argv)>2 else '/tmp/wavs';os.makedirs(d,exist_ok=True)
def wav(n,rate,bits,ch,sec,flt=0,ext=0,extra=b'',cut=0):
    N=int(rate*sec);D=bytearray()
    for i in range(N):
        for c in range(ch):
            v=.5*math.sin(2*math.pi*(440 if c==0 else 660 if c==1 else 999)*i/rate)
            if flt:D+=struct.pack('<f',v)
            elif bits==8:D.append(int(round(v*128+128)))
            else:q=int(round(v*(2**(bits-1)-1)));D+=q.to_bytes(bits//8,'little',signed=True)
    a=ch*bits//8;tag=3 if flt else 1;f=struct.pack('<HHIIHH',0xFFFE if ext else tag,ch,rate,rate*a,a,bits)
    if ext:f+=struct.pack('<HHI',22,bits,3)+struct.pack('<H',tag)+bytes.fromhex('000000001000800000aa00389b71')
    b=b'WAVE'+extra+b'fmt '+struct.pack('<I',len(f))+f+b'data'+struct.pack('<I',len(D))+D
    b=b'RIFF'+struct.pack('<I',len(b))+b;open(f'{d}/{n}.wav','wb').write(b[:-cut] if cut else b)
wav('44k 16b',44100,16,2,3);wav('48k 24b avec un tres long nom de fichier',48000,24,2,2);wav('96k 24b ext',96000,24,2,1,ext=1);wav('MONO 44k',44100,16,1,2);wav('MONO 22k 8B',22050,8,1,2);wav('flottant 44k',44100,32,2,2,flt=1)
wav('infos avant',48000,16,2,1,extra=b'LIST'+struct.pack('<I',5)+b'INFOx\0');wav('coupe',48000,16,2,2,cut=20000);wav('été_à MONO',48000,32,1,1);wav('6 canaux',48000,16,6,1);wav('日本 MONO',48000,16,1,1);wav('n'*90+' MONO',48000,16,1,1);wav('192k',192000,16,2,1)
open(f'{d}/mauvais 1.wav','wb').write(b'pas un wav');open(f'{d}/mauvais 2.wav','wb').write(b'RIFF\xff\xff\xff\xffWAVEdata\xff\xff\xff\xff');open(f'{d}/mauvais 3.wav','wb').write(b'RIFF    WAVE'+random.Random(1).randbytes(900));open(f'{d}/mauvais 4.wav','wb').write(b'');open(f'{d}/._44k.wav','wb').write(b'mac');open(f'{d}/note.txt','wb').write(b'x')
if os.path.exists(img):os.remove(img)
subprocess.run(['truncate','-s','160M',img]);subprocess.run(['mkfs.fat','-F','32','-s','1',img],check=True,stdout=subprocess.DEVNULL)
subprocess.run(['mcopy','-i',img]+[f'{d}/{x}' for x in sorted(os.listdir(d))]+['::'],check=True)
