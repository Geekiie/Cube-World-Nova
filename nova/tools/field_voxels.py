"""Small integer voxel drawing tools for carving the existing Alpha model sockets."""
from math import ceil, cos, floor, pi, sin


class Carving(dict):
    def __init__(self, size):
        super().__init__()
        w,d,h=size
        self.edges=((-w//2+1,w//2),(-d//2+1,d//2),(0,h-1))

    def fill(self, low, high, inside, color):
        axes=[range(max(b[0],floor(lo)), min(b[1],ceil(hi))+1)
              for b,lo,hi in zip(self.edges,low,high)]
        for x in axes[0]:
            for y in axes[1]:
                for z in axes[2]:
                    if inside(x,y,z):
                        if color is None: self.pop((x,y,z),None)
                        else: self[x,y,z]=color

    def bead(self, p, radii, color):
        a,b,c=p; rx,ry,rz=radii
        self.fill((a-rx,b-ry,c-rz),(a+rx,b+ry,c+rz),
                  lambda x,y,z:((x-a)/rx)**2+((y-b)/ry)**2+((z-c)/rz)**2<=1,color)

    def box(self, low, high, color):
        self.fill(low,high,lambda x,y,z:True,color)

    def line(self, path, color):
        """A round-section stroke, tapering continuously through (x,y,z,r) knots."""
        for start,end in zip(path,path[1:]):
            x,y,z,r=start; X,Y,Z,R=end; u,v,w=X-x,Y-y,Z-z
            length=u*u+v*v+w*w
            if not length: continue
            reach=max(r,R)
            def within(i,j,k):
                t=max(0,min(1,((i-x)*u+(j-y)*v+(k-z)*w)/length))
                return (i-x-u*t)**2+(j-y-v*t)**2+(k-z-w*t)**2<=(r+(R-r)*t)**2
            self.fill([min(a,b)-reach for a,b in zip(start[:3],end[:3])],
                      [max(a,b)+reach for a,b in zip(start[:3],end[:3])],within,color)

    def ring(self, center, radii, gauge, color, horizontal=False, start=0,end=2*pi):
        x,y,z=center; a,b=radii
        points=[]
        for i in range(29):
            t=start+(end-start)*i/28
            if horizontal: points.append((x+a*cos(t),y+b*sin(t),z,gauge))
            else: points.append((x+a*cos(t),y,z+b*sin(t),gauge))
        self.line(points,color)

    def face(self, outline, depth, color, thickness=1):
        """Filled XZ polygon, useful for a chip, hide, leaf or a blade."""
        def inside(x,y,z):
            hit=False
            for (u,v),(a,b) in zip(outline,outline[1:]+outline[:1]):
                if (v>z)!=(b>z) and x<(a-u)*(z-v)/(b-v)+u:hit=not hit
            return hit
        xs,zs=zip(*outline)
        self.fill((min(xs),depth,min(zs)),(max(xs),depth+thickness-1,max(zs)),inside,color)

    def paint(self,x,y,z):
        return self.get((round(x),round(y),round(z)))
