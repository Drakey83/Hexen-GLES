import glob
from PIL import Image,ImageChops
F=[(a,a.replace('\\','/').replace('/a','/b',1)) for a in sorted(glob.glob('out/pc/a?/shot*.ppm'))];s=Image.new('RGB',(480*4,360*6))
for i,(a,b) in enumerate(F[:12]):
    A=Image.open(a);B=Image.open(b);d=ImageChops.difference(A,B).convert('L');h=d.histogram();n=sum(h);print(a[-15:],'mean %.2f  over 24: %.1f%%'%(sum(k*v for k,v in enumerate(h))/n,100*sum(h[25:])/n))
    s.paste(A.resize((480,360)),(i%4*480,i//4*720));s.paste(B.resize((480,360)),(i%4*480,i//4*720+360))
s.save('out/pc/cmp.png')
