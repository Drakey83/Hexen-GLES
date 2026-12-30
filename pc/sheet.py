import sys,glob
from PIL import Image
# sheet.py out.png columns name...
c=int(sys.argv[2]);f=[x for n in sys.argv[3:] for x in sorted(glob.glob('out/pc/%s/shot*.ppm'%n))];w,h=480,360
s=Image.new('RGB',(w*c,h*((len(f)+c-1)//c)))
for i,x in enumerate(f):s.paste(Image.open(x).resize((w,h)),(i%c*w,i//c*h))
s.save(sys.argv[1]);print(len(f),[x[7:] for x in f])
