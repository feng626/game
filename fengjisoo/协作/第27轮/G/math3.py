from math import sqrt,hypot
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,k):return tuple(x*k for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def unit(a):return mul(a,1/hypot(*a))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def box(p):return tuple((min(e),max(e))for e in zip(*p))
def bounds(p,n=4):return ' '.join(f'{l:.{n}f}..{h:.{n}f}'for l,h in box(p))
def overlap(a,b,tol=0.):return all(l<=v+tol and u<=h+tol for (l,h),(u,v)in zip(a,b))
def shared(a,b):return tuple(min(h,v)-max(l,u)for (l,h),(u,v)in zip(a,b))
def hit(a,b,t):
    o,u,v=t;u=sub(u,o);v=sub(v,o);d=sub(b,a)
    p=cross(d,v);det=dot(u,p)
    if abs(det)<1e-13:return
    m=sub(a,o);x=dot(m,p)/det
    if x<0 or x>1:return
    n=cross(m,u);y=dot(d,n)/det
    if y<0 or x+y>1:return
    r=dot(v,n)/det
    if 0<=r<=1:return add(a,mul(d,r))
def intersections(s,t):
    other=[(b,box(b))for b in t]
    for i,a in enumerate(s):
        span=box(a)
        for j,(b,bounds)in enumerate(other):
            if not overlap(span,bounds):continue
            for u,v in [(a,b),(b,a)]:
                for k in range(3):
                    p=hit(u[k],u[(k+1)%3],v)
                    if p:yield i,j,p
def cloud(ts):return [p for t in ts for p in t]
def normal(t):
    a,b,c=t
    return cross(sub(b,a),sub(c,a))
def projected_overlap(a,b,n):
    k=max(range(3),key=lambda i:abs(n[i]))
    i=(k+1)%3;j=(k+2)%3
    for tri in (a,b):
        for s,p in enumerate(tri):
            q=tri[(s+1)%3]
            x,y=p[i]-q[i],p[j]-q[j]
            widths=[]
            for face in (a,b):
                d=[x*(r[j]-q[j])-y*(r[i]-q[i])for r in face]
                widths.append((min(d),max(d)))
            (l,h),(u,v)=widths
            if min(h,v)-max(l,u)<1e-7*hypot(x,y):return False
    return True
def parallel_faces(a,b,eps=.00035):
    other=[(box(t),t)for t in b]
    for i,t in enumerate(a):
        area=box(t);n=unit(normal(t))
        for j,(region,u) in enumerate(other):
            if (a is b and i>=j)or not overlap(area,region,eps):continue
            if max(abs(dot(n,sub(t[0],q))) for q in u)>eps:continue
            un=normal(u)
            if hypot(*un)<1e-11 or abs(dot(n,unit(un)))<.9999999:continue
            if projected_overlap(t,u,n):yield i,j
