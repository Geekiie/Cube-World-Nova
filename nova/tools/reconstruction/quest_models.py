"""Build the quest journal illustrations and in-world props as ordinary Alpha CUBs."""
import math
import struct
from pathlib import Path

MODELS = Path(__file__).resolve().parents[1] / "mods" / "wollay-quests" / "models"


class Model:
    def __init__(self, x, y, z):
        self.size = x, y, z
        self.pixels = bytearray(x * y * z * 3)

    def dot(self, x, y, z, color):
        x, y, z = int(x), int(y), int(z)
        w, h, d = self.size
        if 0 <= x < w and 0 <= y < h and 0 <= z < d:
            i = (x + w * (y + h * z)) * 3
            self.pixels[i:i + 3] = bytes(color)

    def box(self, x, y, z, w, h, d, color):
        for k in range(z, z+d):
            for j in range(y, y+h):
                for i in range(x, x+w):
                    self.dot(i, j, k, color)

    def save(self, name):
        (MODELS / (name + ".cub")).write_bytes(struct.pack("<iii", *self.size) + self.pixels)


def build():
    MODELS.mkdir(parents=True, exist_ok=True)
    stone = (105, 115, 108)
    moss = (141, 177, 55)
    shade = (49, 59, 54)
    grave = Model(14, 6, 16)
    grave.box(0, 0, 0, 14, 6, 2, stone)
    grave.box(1, 1, 2, 12, 4, 12, stone)
    grave.box(2, 1, 14, 10, 4, 1, stone)
    for x in (2, 5, 8, 11):
        for z in (6, 10):
            grave.box(x, 0, z, 1, 6, 2, shade)
            grave.box(x, 0, z, 2, 6, 1, shade)
    for x in (1, 4, 9, 12):
        grave.dot(x, 0, 2, moss)
    grave.save("tombstone")
    ghost = Model(12, 9, 12)
    ghost.box(2, 1, 2, 8, 7, 8, (177, 196, 177))
    ghost.box(0, 3, 8, 3, 4, 4, (164, 185, 161))
    ghost.box(9, 3, 8, 3, 4, 4, (164, 185, 161))
    ghost.box(3, 0, 3, 6, 3, 3, (193, 209, 192))
    for x in (3, 8):
        ghost.dot(x, 1, 7, (126, 250, 205))
    ghost.save("ghost-gnoll")
    wraith = Model(16, 10, 23)
    for z in range(23):
        for x in range(16):
            for y in range(10):
                if ((x-7.5)/7.8)**2 + ((y-5)/5)**2 > 1 or z > 20 and abs(x-7.5) > 5:
                    continue
                if z < 7 and z < (x * 11 + y * 7) % 7:
                    continue
                base = (117 + z * 3, 126 + z * 3, 132 + z * 3)
                wraith.dot(x, y, z, base)
    for x in (3, 9):
        wraith.box(x, 0, 13, 4, 3, 4, (34, 46, 48))
        wraith.box(x+1, 0, 14, 2, 2, 2, (73, 249, 132))
    wraith.box(7, 0, 10, 2, 2, 2, (65, 70, 74))
    wraith.save("wraith")
    rune = (48, 230, 213)
    monolith = Model(10, 7, 15)
    for z in range(15):
        edge = 2 if z >= 13 else 1 if z >= 3 else 0
        monolith.box(edge, 1, z, 10-2*edge, 5, 1, (65, 80, 91))
    for x, z in [(3,8),(4,8),(5,8),(6,8),(3,9),(3,10),(6,6),(6,7)]:
        monolith.box(x, 0, z, 1, 7, 1, rune)
    monolith.save("runestone")
    for state in ("dormant", "active"):
        portal = Model(30, 6, 30)
        for x in range(30):
            for z in range(30):
                r = math.hypot(x-14.5, z-14.5)
                if 10.3 < r < 14.5:
                    portal.box(x, 1, z, 1, 4, 1, (44, 54, 63))
                    phase = round(math.atan2(z-14.5, x-14.5)*8/math.pi)
                    if abs((math.atan2(z-14.5, x-14.5)*8/math.pi)-phase)<0.30 and 11.1 < r < 13:
                        portal.box(x, 0, z, 1, 6, 1, rune if state=="active" else (67,78,79))
                elif r <= 10.3 and state=="active":
                    portal.box(x, 2, z, 1, 2, 1, (20, 98+int(r)*4, 185+int(r)*4))
        portal.box(0,0,0,30,6,2,(47,55,59))
        portal.save("portal-"+state)
    barrel = Model(12,12,14)
    for z in range(14):
        for x in range(12):
            for y in range(12):
                r = math.hypot(x-5.5,y-5.5)
                if r < (5.8 if 2<=z<=11 else 5.0):
                    col = (96,94,86) if z in (2,3,10,11) else (139+(x%3)*7,71+(y%3)*4,34)
                    barrel.dot(x,y,z,col)
    barrel.save("barrel")
    thorn = Model(17,15,23)
    for i in range(140):
        t = i/139
        angle = t*math.pi*3
        x, y = round(8+(6-3*t)*math.cos(angle)), round(7+(5-2*t)*math.sin(angle))
        z = int(t*21)
        thorn.box(x-1,y-1,z,3,3,2,(150,64,80))
        if i % 17 < 2:
            thorn.box(x-3,y,z+1,3,1,1,(220,118,118))
    thorn.save("thorn")
    for name, base, bright in [
        ("sunseal",(171,109,29),(255,224,94)), ("herbs",(55,123,61),(114,205,96)),
        ("lockbox",(96,57,30),(225,172,59)), ("chains",(73,83,91),(150,163,171)),
        ("sword-blue",(44,75,175),(143,207,251)), ("sword-violet",(113,53,171),(234,172,253)),
    ]:
        m = Model(13,7,18)
        if name.startswith("sword"):
            m.box(5,2,0,3,3,4,base)
            m.box(1,2,4,11,3,2,base)
            m.box(5,2,6,3,3,10,bright)
            m.box(6,2,16,1,3,2,bright)
        elif name == "lockbox":
            m.box(0,0,0,13,7,8,base)
            m.box(0,0,6,13,7,1,bright)
            m.box(5,0,4,3,2,4,bright)
        elif name == "herbs":
            for i in range(11):
                m.box(5,3,i,2,2,1,base)
                m.box(2 if i%4<2 else 6,3,i,5,2,2,bright)
        elif name=="chains":
            for i in range(3):
                m.box(1,0,1+i*4,11,7,2,base)
                m.box(3,0,1+i*4,2,1,2,bright)
        else:
            m.box(1,2,1,11,3,12,base)
            m.box(5,1,3,3,5,8,bright)
            m.box(3,1,6,7,5,2,bright)
        m.save(name)
    # Faction faces use Alpha's humanoid head socket. Retain native limbs,
    # clothes, weapon aiming and facial orientation on the actual NPC.
    for name,skin,hood,trim in [
        ("paladin",(225,183,138),(205,149,42),(255,217,97)),
        ("angel",(224,202,181),(66,130,163),(250,229,105)),
        ("preacher",(112,219,166),(37,59,57),(61,247,157)),
        ("soldier",(194,163,134),(60,71,80),(185,44,55)),
        ("empress",(201,177,164),(48,57,73),(140,191,224)),
        ("archdruid",(153,213,160),(65,99,133),(108,236,172)),
        ("pirate",(192,141,100),(170,52,34),(236,191,109))
    ]:
        m=Model(13,11,15)
        m.box(2,2,2,9,7,8,skin)
        m.box(1,2,8,11,8,3,hood)
        m.box(1,7,3,11,3,6,hood)
        m.box(1,2,4,2,5,5,hood)
        m.box(10,2,4,2,5,5,hood)
        for x in (4,8): m.box(x,1,5,2,2,2,trim if name=="preacher" else (39,47,54))
        if name=="preacher":
            m.box(3,1,3,7,2,1,(36,65,52))
            m.box(1,1,8,11,2,3,hood)
        if name in ("paladin","empress"):
            m.box(1,1,9,11,9,2,trim)
            for x in (1,5,10): m.box(x,1,11,2,2,2,trim)
        elif name=="angel":
            for x in range(13):
                for y in range(11):
                    r=((x-6)/6)**2+((y-5)/4.7)**2
                    if .60<r<1.12: m.dot(x,y,14,trim)
        elif name=="pirate":
            m.box(1,1,7,11,9,2,hood);m.box(2,1,5,4,1,2,(40,41,40))
        elif name=="soldier": m.box(1,1,8,11,2,1,trim)
        m.save(name)
    for name,wood in (("mech",False),("treant",True)):
        m=Model(29,13,29)
        body=(127,91,47) if wood else (118,124,127)
        shadow=(82,54,32) if wood else (74,80,85)
        accent=(41,192,185) if wood else (250,53,45)
        for x in (7,17):
            m.box(x,3,1,6,8,4,shadow);m.box(x+1,4,4,4,6,5,body)
        m.box(7,3,9,15,8,10,body)
        for x in (0,23):
            m.box(x,2,7,6,9,10,body);m.box(x+1,3,16,4,7,5,shadow)
        m.box(9,3,19,11,7,5,shadow)
        m.box(10,3,22,9,6,3,body)
        m.box(12,2,18,5,3,6,(58,70,68))
        m.box(13,2,20,3,2,3,(206,164,125))
        m.box(13,1,12,3,2,2,accent)
        if wood:
            for x in (8,19):
                m.box(x,3,20,3,3,5,body)
                m.box(x-1 if x<10 else x+1,3,25,2,3,4,shadow)
            for x in (9,17):m.box(x,2,15,3,2,2,accent)
        m.save(name)
    canopy=Model(31,23,31)
    for x in range(31):
        for y in range(23):
            radius=((x-15)/15)**2+((y-11)/11)**2
            if radius<=1.02:
                z=22+int(8*math.sqrt(max(0,1-radius)))
                canopy.box(x,y,z,1,1,2,(47+(x//5%2)*10,52,57))
    for ox,oy in ((1,7),(6,2),(25,2),(29,7),(1,15),(29,15),(7,20),(24,20)):
        for i in range(22):
            t=i/21;canopy.dot(round(15+(ox-15)*t),round(11+(oy-11)*t),i+1,(75,69,62))
    canopy.save("parachute")
    wings=Model(12,6,12)
    for x in range(12):
        for z in range(12):
            if x/11+z/14<1.42 and abs(z-(3+x*.55))<4:
                wings.box(x,2,z,1,2,1,(240-(x%3)*4,240-(z%3)*5,231))
    wings.save("angel-wing")
    lamp=Model(11,9,17)
    lamp.box(0,0,0,11,9,2,(51,56,66))
    lamp.box(2,2,2,7,5,2,(74,82,93))
    lamp.box(3,3,4,5,3,11,(42,48,62))
    lamp.box(3,2,11,5,5,3,(58,69,86))
    lamp.box(5,1,12,1,7,2,(80,244,241))
    lamp.box(2,2,15,7,5,2,(53,58,71))
    lamp.save("buried-lamp")


if __name__ == "__main__":
    build()
