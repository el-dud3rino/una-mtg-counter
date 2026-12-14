import subprocess, sys, glob, numpy as np
from PIL import Image
N=40
def feat(im):  # im: square RGB of the screen; inner 70%
    w=im.width; m=int(w*0.15)
    return np.asarray(im.crop((m,m,w-m,w-m)).resize((N,N),Image.BILINEAR),np.float32).ravel()
sims=[]
for v in ("vid-duel","vid-four"):
    for p in sorted(glob.glob(f"/i/{v}/f*.png")):
        sims.append((v+"/"+p[-10:-4], feat(Image.open(p).convert("RGB"))))
F=np.stack([f for _,f in sims])
cx,cy,r=1330,541,300
W,H=1920,1080
p=subprocess.Popen(["ffmpeg","-v","error","-i","/o/mana-life-hype.mp4","-f","rawvideo","-pix_fmt","rgb24","-"],stdout=subprocess.PIPE)
i=0
while True:
    b=p.stdout.read(W*H*3)
    if len(b)<W*H*3: break
    im=Image.frombytes("RGB",(W,H),b).crop((cx-r,cy-r,cx+r,cy+r))
    d=np.abs(F-feat(im)).mean(1); k=int(d.argmin())
    print(f"{i/30:.3f} {sims[k][0]} {d[k]:.1f}")
    i+=1
