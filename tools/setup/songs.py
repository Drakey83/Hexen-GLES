"""MP3 to the game's songs (11025 Hz, one channel, 16 bits) with the MP3 decoder that is part of Windows."""
import ctypes as C,struct
from ctypes import wintypes as W
import numpy as np
class NoDecoder(Exception):pass
class HDR(C.Structure):_fields_=[('cb',W.DWORD),('st',W.DWORD),('user',C.c_size_t),('src',C.c_void_p),('ns',W.DWORD),('used',W.DWORD),('u1',C.c_size_t),('dst',C.c_void_p),('nd',W.DWORD),('made',W.DWORD),('u2',C.c_size_t),('r',W.DWORD*(15 if C.sizeof(C.c_void_p)==8 else 10))]
BR={3:[0,32,40,48,56,64,80,96,112,128,160,192,224,256,320],2:[0,8,16,24,32,40,48,56,64,80,96,112,128,144,160]}
def frame(b,o):
    if o+4>len(b) or b[o]!=255 or b[o+1]&0xe6!=0xe2:return None
    v=b[o+1]>>3&3;i=b[o+2]>>4;r=b[o+2]>>2&3
    if v==1 or i in(0,15) or r==3:return None
    br=BR[3 if v==3 else 2][i];hz=[44100,48000,32000][r]>>(0 if v==3 else 1 if v==2 else 2)
    return (144 if v==3 else 72)*br*1000//hz+(b[o+2]>>1&1),hz,1 if b[o+3]>>6==3 else 2,br
def decode(b):
    o=0
    if b[:3]==b'ID3':o=10+(b[6]<<21|b[7]<<14|b[8]<<7|b[9])
    while o<len(b)-4:	# the first place where three frames follow each other
        f=frame(b,o);g=f and frame(b,o+f[0])
        if g and frame(b,o+f[0]+g[0]):break
        o+=1
    else:raise ValueError('no MP3')
    size,hz,ch,br=f;b=b[o:];A=C.WinDLL('msacm32');bs=max(size,417)
    src=struct.pack('<HHIIHHHHIHHH',0x55,ch,hz,br*125,1,0,12,1,2,bs,1,1393);dst=struct.pack('<HHIIHHH',1,ch,hz,hz*ch*2,ch*2,16,0)
    h=C.c_void_p();A.acmStreamOpen.argtypes=[C.c_void_p,C.c_void_p,C.c_char_p,C.c_char_p,C.c_void_p,C.c_size_t,C.c_size_t,W.DWORD]
    if A.acmStreamOpen(C.byref(h),None,src,dst,None,0,0,4):raise NoDecoder('Windows has no MP3 decoder here')
    P=C.POINTER(HDR);n=1<<16;ib=C.create_string_buffer(n);ob=C.create_string_buffer(1<<21);H=HDR();H.cb=C.sizeof(HDR);H.src=C.addressof(ib);H.ns=n;H.dst=C.addressof(ob);H.nd=1<<21
    for q in(A.acmStreamPrepareHeader,A.acmStreamConvert,A.acmStreamUnprepareHeader):q.argtypes=[C.c_void_p,P,W.DWORD]
    A.acmStreamClose.argtypes=[C.c_void_p,W.DWORD]
    if A.acmStreamPrepareHeader(h,C.byref(H),0):raise NoDecoder('the MP3 decoder does not start')
    out=[];p=0;first=True
    while p<len(b):
        q=b[p:p+n];C.memmove(ib,q,len(q));H.ns=len(q);last=p+len(q)>=len(b)
        if A.acmStreamConvert(h,C.byref(H),(4 if not last else 0)|(16 if first else 0)|(32 if last else 0)):raise NoDecoder('the MP3 decoder stopped')
        first=False;out.append(C.string_at(ob,H.made))
        if not H.used:break
        p+=H.used
    H.ns=n;A.acmStreamUnprepareHeader(h,C.byref(H),0);A.acmStreamClose(h,0)
    a=np.frombuffer(b''.join(out),'<i2').reshape(-1,ch).astype(np.float32).mean(1);return a,hz
def slow(a,hz,to=11025):
    """down to 11025 a second, without what is too high for it"""
    if hz==to:return a
    if hz%to==0:	# 44100 and 22050: one filter, a piece at a time, then every 4th or 2nd
        k=hz//to;h=32*k;j=np.arange(-h,h+1);w=np.sinc(j*.94/k)*.94/k*(.5+.5*np.cos(np.pi*j/(h+1)));N=1<<17;L=(N-2*h)//k*k;W=np.fft.rfft(w,N);a=np.r_[np.zeros(h,np.float32),a,np.zeros(N,np.float32)];o=[]
        for s in range(0,len(a)-N+1,L):o.append(np.fft.irfft(np.fft.rfft(a[s:s+N])*W,N)[2*h:2*h+L:k])
        return np.concatenate(o)[:(len(a)-h-N)//k]
    k=hz/to;n=int(len(a)/k);half=int(24*k);o=np.zeros(n,np.float32);a=np.r_[np.zeros(half,np.float32),a,np.zeros(half+2,np.float32)]
    for s in range(0,n,1<<15):
        t=np.arange(s,min(n,s+(1<<15)))*k;i=t.astype(int);f=(t-i)[:,None];j=np.arange(-half+1,half+1);d=j[None,:]-f
        w=np.sinc(d*.94/k)*.94/k*(.5+.5*np.cos(np.pi*np.clip(d/half,-1,1)));o[s:s+len(t)]=(a[(i[:,None]+j[None,:])+half]*w).sum(1)
    return o
def song(src,dst):	# 840: the decoder starts that much late
    a,hz=decode(open(src,'rb').read());a=np.clip(np.round(slow(a,hz)[840:]),-32768,32767).astype('<i2').tobytes()
    open(dst,'wb').write(b'RIFF'+struct.pack('<I',36+len(a))+b'WAVEfmt '+struct.pack('<IHHIIHH',16,1,1,11025,22050,2,16)+b'data'+struct.pack('<I',len(a))+a)
