import sys,glob
from PIL import Image
f=sorted(glob.glob(sys.argv[1]+'/shot*.ppm'));I=[Image.open(x).convert('RGB') for x in f]
if I:
    c=min(int(sys.argv[2]) if len(sys.argv)>2 else 2,len(I));w,h=I[0].size;r=(len(I)+c-1)//c;s=Image.new('RGB',(w*c,h*r))
    for k,i in enumerate(I):s.paste(i,(w*(k%c),h*(k//c)))
    s.save(sys.argv[1]+'/sheet.png');print(len(I),'pictures',[x[-9:-4] for x in f])
