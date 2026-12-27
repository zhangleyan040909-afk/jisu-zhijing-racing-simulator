"""Optional audit. From repository root, pass the sampled Circuit.h centreline TSV."""
import sys
from pathlib import Path
import numpy as np
from AntingPlan import CONTROLS, SCALE, ORIGIN
a=np.loadtxt(Path(sys.argv[1]))[:,1:3]
p=np.asarray(CONTROLS,float)
def sim(u,v):
    z=u[:,0]+1j*u[:,1];r=v[:,0]+1j*v[:,1]
    c,b=np.linalg.lstsq(np.stack([z,np.ones(len(z))]).T,r,rcond=None)[0]
    return c,b
def run(d,coeff):
    c,b=coeff
    z=(d[:,0]+1j*d[:,1])*c+b
    return np.stack([z.real,z.imag],axis=-1)
x=sim(a[[1580,4796]],np.array([[991,944],[2490,1840]]))
for it in range(70):
    proj=run(a,x)
    dist=np.linalg.norm(p[:,None]-proj[None,:],axis=-1)
    idx=dist.argmin(1);err=dist.min(1)
    good=err<max(16,np.quantile(err,.9))
    x=sim(a[idx[good]],p[good])
print(x,'m/px',1/abs(x[0]),'median/p90',np.percentile(err,[50,90])/abs(x[0]))
assert abs(x[0]-SCALE)<.001 and abs(x[1]-ORIGIN)<.5
