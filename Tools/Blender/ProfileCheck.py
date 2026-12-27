"""Validate approximate position streams without importing them into the game.
Arguments: current centreline TSV, 2024 qualifying car 1 JSON, car 16 JSON.
"""
from pathlib import Path
import sys, numpy as np, json
p=np.loadtxt(sys.argv[1])
road=p[:,1]+1j*p[:,2]
def stream(path):
    a=np.array([[o['x'],o['y'],o['z']] for o in json.load(open(path,encoding='utf8'))])/10.
    raw=-a[:,0]+1j*a[:,1]
    valid=(np.abs(raw-np.roll(raw,1))>2)&(np.abs(raw)>3)&(a[:,2]>5.)
    return raw[valid],a[valid,2]
v,h=stream(sys.argv[2])
# construct initial alignment from the two hairpins and Turn 2.
def fit(x,y):
    return np.linalg.lstsq(np.stack([x,np.ones_like(x)],axis=1),y,rcond=None)[0]
def idx(z,ref):
    return np.concatenate([np.abs(q[:,None]-ref[None,:]).argmin(axis=1) for q in np.array_split(z,len(z)//160+1)])
c,b=fit(np.array([666+370j,535-104j,-536-318j]),road[[1580,790,4796]])
for k in range(34):
    stride=7 if k<23 else 2
    z=c*v[::5]+b
    ii=idx(z,road[::stride])*stride
    mask=np.abs(z-road[ii])<max(14,80-k*3.)
    c,b=fit(v[::5][mask],road[ii[mask]])
out=[p[:,0],p[:,4]]
for path in sys.argv[2:]:
    v,h=stream(path)
    z=c*v+b
    s=idx(z,road)
    err=np.abs(z-road[s])
    lifted=np.median(h[(err<8.)&(s>15.)&(s<255.)])
    def median(i):
        val=h[(err<8.)&(np.abs((s-i+2725)%5451-2725)<=20)]
        return np.median(val)-lifted if len(val)>3 else np.nan
    observations=np.array([median(i) for i in range(0,5451,10)])
    estimate=p[::10,4]
    error=np.abs(observations-estimate)
    select=(p[::10,0]>=240.)&(p[::10,0]<5050.)&np.isfinite(error)
    print(Path(path).name,'accepted',np.sum(err<8.),'bins',sum(select),'relative Z errors',np.percentile(error[select],[50,90]),'crest',10*np.nanargmax(observations))
    out.append(np.interp(p[:,0],p[::10,0],observations))
np.savetxt(Path(sys.argv[1]).parent/'report.tsv',np.transpose(out),fmt='%.3f',delimiter='\t')
