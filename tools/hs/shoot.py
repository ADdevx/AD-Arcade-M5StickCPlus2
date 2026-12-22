# python shoot.py <exe> <script> <sortie> jeu:image,image ... : lance les captures en parallele et colle une planche
import sys,os,subprocess
from PIL import Image
exe,scr,out=sys.argv[1:4]; rows=[(int(a.split(':')[0]),a.split(':')[1].split(',')) for a in sys.argv[4:]]
P=[]
for g,_ in rows:
    os.makedirs(f'{out}/{g}',exist_ok=True); P.append(subprocess.Popen([os.path.abspath(exe),scr,f'{out}/{g}'],env=dict(os.environ,SEL=str(g)),stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL))
print([p.wait() for p in P]); [p.wait() for p in [subprocess.Popen([sys.executable,'render.py',f'{out}/{g}']) for g,_ in rows]]
n=max(len(r) for _,r in rows); im=Image.new('RGB',(490*n,280*len(rows)))
for j,(g,r) in enumerate(rows):
    for i,t in enumerate(r): im.paste(Image.open(f'{out}/{g}/s{t}.png').resize((480,270),Image.NEAREST if 0 else Image.LANCZOS),(i*490,j*280))
im.save(out+'/all.png')
