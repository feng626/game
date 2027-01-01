from study import *
from math3 import *
tri=probe((HERE/'改动.patch').read_bytes())
for k in range(2):
    data=[]
    for row in tri.splitlines():
        a=row.split()
        if int(a[0])!=1 or int(a[1])!=k:continue
        data.append(tuple(tuple(map(float,a[j:j+3]))for j in (5,8,11)))
    pairs=list(parallel_faces(data,data))
    print('near-overlap',k,len(pairs),pairs[:8])
    print('connections',k,[(str((i-44)//12), [str((j-44)//12)if j>0 else 'frame' for j in [0]+list(range(44,len(data),12)) if i!=j and next(intersections(data[i:i+12],data[j:j+12]if j else data[0:44]),None)])for i in range(44,len(data),12)])
