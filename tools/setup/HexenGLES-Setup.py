"""Hexen GLES Setup: one window, one button. HexenGLES-Setup --build hexen.wad folder does it without the window."""
import multiprocessing,os,sys
HERE=os.path.dirname(os.path.abspath(__file__));sys.path[:0]=[HERE]+([] if getattr(sys,'frozen',0) else [HERE+'/..',HERE+'/../pvrtc'])
ME=os.path.dirname(os.path.abspath(sys.executable if getattr(sys,'frozen',0) else __file__))
if sys.stdout is None:sys.stdout=sys.stderr=open(os.devnull,'w')
def find(name):
    """the game file in the places it usually is"""
    import glob
    P=[ME,ME+'/..',ME+'/HexenGLES',os.path.expanduser('~/Downloads'),os.path.expanduser('~/Desktop')];o=[]
    import ctypes
    for d in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ':
        if ctypes.windll.kernel32.GetDriveTypeW(d+':\\')==3:	# the PC's own drives only
            for s in('Program Files (x86)/Steam','Program Files/Steam','SteamLibrary','Steam','Games/Steam'):o+=[d+':/'+s+'/steamapps/common/*exen*/'+x+name for x in('','*/','*/*/')]
            for s in('GOG Games','Program Files (x86)/GOG Galaxy/Games','Games'):o+=[d+':/'+s+'/*exen*/'+x+name for x in('','*/')]
    for g in[x+'/'+name for x in P]+o:
        for p in glob.glob(g):yield os.path.normpath(p)
def window():
    import threading,queue,tkinter as tk
    from tkinter import ttk,filedialog,messagebox
    import build
    try:
        import ctypes;ctypes.windll.shcore.SetProcessDpiAwareness(1)
    except Exception:pass
    R=tk.Tk();R.title('Hexen GLES Setup');R.resizable(False,False);ico=os.path.join(HERE,'icon.ico');os.path.exists(ico) and R.iconbitmap(ico);z=max(1,R.winfo_fpixels('1i')/96);px=lambda n:int(n*z);Q=queue.Queue();ST={'dk':None,'found':[]}
    game=os.path.join(ME,'HexenGLES');F=ttk.Frame(R,padding=px(22));F.grid();wide=px(500)
    def text(s,r,size=10,bold=False,**k):
        l=ttk.Label(F,text=s,font=('Segoe UI',size,'bold' if bold else 'normal'),wraplength=wide,justify='left',**k);l.grid(row=r,column=0,columnspan=2,sticky='w',pady=(0,px(8)));return l
    text('Hexen GLES Setup',0,17,True);text('This gets the game ready for your Axim X50v or X51v, with music, 3D models, skies and textures.',1)
    text('1.  Choose hexen.wad from your own copy of Hexen',2,11,True)
    wad=tk.StringVar();ttk.Entry(F,textvariable=wad,width=58,state='readonly').grid(row=3,column=0,sticky='we');note=text('',4)
    def take(p):
        e=build.checkwad(p) if p else ''
        if e:wad.set('');note['text']=e;note['foreground']='#b00020'
        else:
            wad.set(p);near=[x for x in(os.path.join(os.path.dirname(p),'hexdd.wad'),) if os.path.exists(x)]+ST['found'];ST['dk']=near[0] if p and near else None
            note['text']=('Found: the full game.'+('  Deathkings of the Dark Citadel too.' if ST['dk'] else '')) if p else "It is in the folder where Hexen is installed, or on its CD.";note['foreground']='#1b6e20' if p else '#444444'
        go['state']='normal' if wad.get() else 'disabled'
    def pick():
        p=filedialog.askopenfilename(title='Choose hexen.wad',filetypes=[('Hexen game file','*.wad'),('All files','*.*')])
        if p:take(os.path.normpath(p))
    ch=ttk.Button(F,text='Choose...',command=pick);ch.grid(row=3,column=1,padx=(px(8),0))
    text('2.  Press Build',5,11,True)
    st=ttk.Style();st.configure('Big.TButton',font=('Segoe UI',13,'bold'),padding=px(9));go=ttk.Button(F,text='Build',style='Big.TButton');go.grid(row=6,column=0,columnspan=2,sticky='we')
    bar=ttk.Progressbar(F,maximum=1000);bar.grid(row=7,column=0,columnspan=2,sticky='we',pady=(px(12),px(4)));now=text('It takes a few minutes and downloads about 50 MB.',8)
    text("The music, skies and textures are by Kokak and come from Kokak's own page. The 3D models are from XARP. This program fetches them from where their makers put them.",9,8,foreground='#666666')
    def run(zip_=None):
        go['state']=ch['state']='disabled'
        def work():
            try:Q.put(('end',build.build(wad.get(),game,lambda s,f:Q.put(('say',s,f)),zip_=zip_,dk=ST['dk'])))
            except build.NoPack as x:Q.put(('nopack',str(x)))
            except build.Stop as x:Q.put(('stop',str(x)))
            except PermissionError:Q.put(('stop','A file is in use or this folder cannot be written to. Move the whole folder to your Desktop and try again.'))
            except Exception as x:
                import traceback;open(os.path.join(ME,'setup-error.txt'),'w').write(traceback.format_exc());Q.put(('stop','Something went wrong: %s\n\nThe file setup-error.txt says more. Please send it with a bug report.'%x))
        threading.Thread(target=work,daemon=True).start()
    go['command']=run
    def done(left):
        go['text']='Open the finished folder';go['state']='normal';go['command']=lambda:os.startfile(game)
        now['text']="Finished! Now copy the whole folder HexenGLES to your Axim's memory card and open HexenGLES.exe there."+(''.join('\n\n'+x for x in left));now['font']=('Segoe UI',10,'bold')
    def tick():
        try:
            while True:
                m=Q.get_nowait()
                if m[0]=='say':bar['value']=m[2]*1000;now['text']=m[1]+'...'
                elif m[0]=='end':done(m[1])
                elif m[0]=='found':
                    if not wad.get():take(m[1])
                    if os.environ.get('HX_AUTO'):go.invoke()	# tests
                else:
                    go['state']=ch['state']='normal';bar['value']=0;now['text']='Nothing was changed. You can try again.'
                    if m[0]=='stop':messagebox.showerror('Hexen GLES Setup',m[1])
                    elif messagebox.askyesno('Hexen GLES Setup',"Kokak's page did not give the pack:\n%s\n\nCheck that you are online and press Build again. Or, if you already have the file _hexen_PVR.zip: choose it now?"%m[1]):
                        p=filedialog.askopenfilename(title='Choose _hexen_PVR.zip',filetypes=[('Zip file','*.zip')])
                        if p:run(p)
        except queue.Empty:pass
        R.after(100,tick)
    def look():	# after the window is there: a slow drive must not hold it up
        ST['found']=list(find('hexdd.wad'));f=next((p for p in find('hexen.wad') if not build.checkwad(p)),None)
        if f:Q.put(('found',f))
    take('');tick();threading.Thread(target=look,daemon=True).start()
    R.mainloop()
def main():
    if '--build' in sys.argv:
        import build;i=sys.argv.index('--build');a=sys.argv[i+1:];L=open(a[2],'w') if len(a)>2 else sys.stdout
        def say(s,f):print('%3d%% %s'%(f*100,s),file=L,flush=True)
        try:print('left out:',build.build(a[0],a[1],say,dk=os.environ.get('HX_DK')),file=L,flush=True)
        except BaseException:
            import traceback;traceback.print_exc(file=L);L.flush();raise SystemExit(1)
    else:window()
if __name__=='__main__':multiprocessing.freeze_support();main()
