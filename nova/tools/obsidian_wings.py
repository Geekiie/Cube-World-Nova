"""Rebuild the obsidian wyrm’s mirrored, articulated wing membranes."""
from asset_paths import runtime_path
from grove_models import Cub


def wing(port):
    canvas = Cub(21, 17, 5)
    # Leading spar runs to a crooked wrist. Each membrane has its own scalloped edge.
    tip = [(0,12),(4,14),(9,15),(13,14),(17,12),(20,8)]
    hem = [(0,7),(3,3),(6,6),(9,2),(12,5),(15,1),(17,5),(20,8)]
    def outline(curve, x):
        for (a,b),(c,d) in zip(curve, curve[1:]):
            if a <= x <= c:
                return b + round((d-b)*(x-a)/(c-a))
    def ink(x,y,z,tint):
        canvas.box(20-x if port else x, y, z, 1, 1, 1, tint)
    for x in range(21):
        front, back = outline(tip,x), outline(hem,x)
        arch = 1+int(4<=x<=16)
        for y in range(back,front+1):
            grain = ((x//3+y//4)%3)*4
            ink(x,y,arch,(67+grain,66+grain,84+grain))
            if y==front:
                ink(x,y,arch+1,(110,103,117))
            elif y==back:
                ink(x,y,arch,(79,77,99))
    for xend,yend in ((3,3),(9,2),(15,1)):
        for n in range(20):
            x = round(11+(xend-11)*n/19)
            y = round(15+(yend-15)*n/19)
            ink(x,y,2+int(4<=x<=16),(97,90,109))
    ink(10,15,4,(142,130,131))
    ink(11,15,4,(129,115,123))
    return canvas


if __name__=="__main__":
    directory=runtime_path("zz-nova-fieldcraft")/"models"
    for name, port in (("port",True),("starboard",False)):
        wing(port).save(directory,"obsidian-"+name,"zzzzzzzzzzzzzzzzz-")
