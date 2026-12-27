"""Reproject public latitude/longitude knots onto the actual smoothed circuit.
Run from the repository root with Python and NumPy. Only plain numeric data.
"""
from pathlib import Path
import sys, re, hashlib, zlib
import numpy as np
root=Path(__file__).resolve().parents[2]
work=root/'.local/world100'
work.mkdir(parents=True,exist_ok=True)
axis=np.loadtxt(sys.argv[1])
road=axis[:,1]+1j*axis[:,2]
def fit(x,y):
    return np.linalg.lstsq(np.stack([x,np.ones_like(x)],axis=1),y,rcond=None)[0]
def idx(z,ref):
    return np.concatenate([np.abs(q[:,None]-ref[None,:]).argmin(axis=1) for q in np.array_split(z,len(z)//160+1)])

# Unrotate the engine's forward/right frame into east/south metres.
src=(root/'Source/Shanghai/Sim/ShanghaiCoordinates.inl').read_text(encoding='utf8')
geo=np.array(re.findall(r'\{([0-9.]+),\s*([0-9.]+)\}',src),float)
m=111195.
east=m*np.cos(np.deg2rad(31.34))
points=(geo[:,0]-geo[0,0])*east-1j*(geo[:,1]-geo[0,1])*m
rot=complex(-.975,.222)
origin=-rot*road[385]
for k in range(65):
    j=idx(points,road*rot+origin)
    rot,origin=fit(road[j],points)
res=np.abs(road[j]*rot+origin-points)
print("east/south frame",rot,origin,"median,p95",np.percentile(res,[50,95]))
if np.median(res)>2:raise ValueError("Wrong site/geo frame")

# Region inside 1024x1024 IFD0 tile 8 of Copernicus WorldDEM-30.
# Ranged retrieval avoids loading the 39 MiB source outside the AOI.
# Use the TIFF predictor 3 byte planes. Accumulation resets every scan line.
url='https://copernicus-dem-30m.s3.eu-central-1.amazonaws.com/Copernicus_DSM_COG_10_N31_00_E121_00_DEM/Copernicus_DSM_COG_10_N31_00_E121_00_DEM.tif'
block=work/'block.z'
if not block.exists():
    import urllib.request
    request=urllib.request.Request(url,headers={'Range':'bytes=26743928-30102333'})
    with urllib.request.urlopen(request,timeout=240) as r:
        if r.status!=206:raise ValueError('Expected partial response')
        compressed=r.read()
else:compressed=block.read_bytes()
if hashlib.sha256(compressed).hexdigest()!='45a8b6fc0488d2fe3ee0c18c68ffd4c6b9f8d088d01ec2817dbf821ed7e8bbd3':
    raise ValueError('Different DEM revision. Recheck range, metadata, predictor and tile placement.')
a=np.frombuffer(zlib.decompress(compressed),dtype='u1').reshape(1024,4096).cumsum(axis=1,dtype='u1')
tile=a.reshape(1024,4,1024).transpose(0,2,1).copy().view('>f4')[:,:,0]
def grid(z):
    v=z*rot+origin
    x=(geo[0,0]-121.+v.real/east)*3600.
    y=(32.-geo[0,1]+v.imag/m)*3600.-2048
    if min(x.min(),y.min())<5 or max(x.max(),y.max())>=1019:raise ValueError("Outside DEM")
    return x,y
def bilinear(x,y):
    i=x.astype(int);j=y.astype(int)
    u=x-i;v=y-j
    return (1.-u)*((1.-v)*tile[j,i]+v*tile[j+1,i])+u*((1.-v)*tile[j,i+1]+v*tile[j+1,i+1])
rows,cols=np.mgrid[:97,:97]
world=24.*(cols-48+1j*(rows-38))
x,y=grid(world)
# A local 32nd percentile rejects most stands, pylons and crown peaks.
# No radar heights are used as race-pavement elevations.
samples=np.stack([bilinear(x+i,y+j) for j in range(-2,3) for i in range(-2,3)])
terrain=np.percentile(samples,32,axis=0)
ref=np.median(terrain[30:50,38:58])
delta=np.clip(terrain-ref,-1.7,2.45)
g=np.pad(delta,1,'edge')
smooth=sum(g[i:i+97,j:j+97]*u*v for i,u in enumerate((.25,.5,.25)) for j,v in enumerate((.25,.5,.25)))
delta=np.round(.36+.75*delta+.25*smooth,2)
np.savetxt(work/'dsm.dat',delta,fmt='%.2f')
print('DSM baseline',round(ref,3),'rendered target',delta.min(),delta.max())
x,y=grid(road)
raw=bilinear(x,y)
np.savetxt(work/'radar.dat',raw,fmt='%.3f')
print('road DSM 2%,50%,98%',np.percentile(raw,[2,50,98]))
