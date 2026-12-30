import sys,os,glob,re
from PIL import Image,ImageDraw
# gallery.py out.png columns name...: a sheet of pc/gallery.sh's pictures with the states' names
h=open('src/hhexen-master/include/info.h',encoding='latin1').read();N=re.findall(r'\b(S_\w+)\s*,',h[h.index('S_NULL,'):h.index('NUMSTATES')])
c=int(sys.argv[2]);f=[x for n in sys.argv[3:] for x in sorted(glob.glob('out/pc/%s/shot*.ppm'%n))];w,q=400,230
s=Image.new('RGB',(w*c,q*((len(f)+c-1)//c)));d=ImageDraw.Draw(s)
for i,x in enumerate(f):p=(i%c*w,i//c*q);s.paste(Image.open(x).crop((0,30,640,398)).resize((w,q),Image.LANCZOS),p);d.text((p[0]+4,p[1]+3),N[int(x[-9:-4])][2:],fill=(255,255,0))
s.save(sys.argv[1]);print(len(f))
