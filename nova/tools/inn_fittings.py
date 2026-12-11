"""Build the innkeeper's glazed bowl and the lampwright's fitted iron lantern."""
from asset_paths import runtime_path
from grove_models import Cub


def serving_bowl():
    model = Cub(17, 17, 8)
    clay = (119, 70, 41)
    slip = (181, 113, 64)
    glaze = (216, 166, 103)
    for z, radius in enumerate((3.8, 4.7, 5.5, 6.4, 7.2, 7.8, 8.0)):
        for y in range(17):
            for x in range(17):
                r = ((x-8)**2+(y-8)**2)**.5
                if r <= radius and (r >= radius-1.35 or z <= 1):
                    color = glaze if z == 6 else slip if z in (2, 5) else clay
                    model.box(x, y, z, 1, 1, 1, color)
                elif z == 4 and r < radius:
                    sheen = (x+2*y)%9 < 2
                    model.box(x, y, z, 1, 1, 1, (188,111,48) if sheen else (166,88,36))
    for x, y, color in ((4,8,(113,139,64)),(7,5,(190,136,70)),(10,10,(131,148,69)),
                        (6,10,(206,139,63)),(11,7,(211,165,93))):
        model.box(x, y, 5, 2, 1, 1, color)
    return model


def beam_lantern():
    model = Cub(13, 13, 27)
    iron, edge = (61,53,48), (98,87,69)
    brass, glass, flame = (143,107,51), (218,166,89), (255,225,151)
    # The socket overlaps the underside of the bearing block. The lower ring
    # passes through the eye in the housing; both have an open centre.
    model.box(3,3,24,7,7,3,iron)
    model.box(4,5,22,2,3,3,edge)
    model.box(8,5,22,2,3,3,edge)
    model.box(4,5,21,6,3,1,iron)
    model.box(6,4,19,2,2,4,iron)
    model.box(6,7,19,2,2,4,edge)
    model.box(6,4,18,2,5,1,iron)
    model.cross_section(2,2,15,9,9,3,iron)
    model.cross_section(1,1,13,11,11,2,edge)
    model.cross_section(1,1,2,11,11,2,iron)
    for x in (2,9):
        for y in (2,9):
            model.box(x,y,4,2,2,9,iron)
    for a in range(4,9):
        for h in range(4,13):
            pane=flame if 5<=a<=7 and 5<=h<=9 else glass if h<11 else brass
            model.box(a,2,h,1,1,1,pane)
            model.box(a,10,h,1,1,1,pane)
            model.box(2,a,h,1,1,1,pane)
            model.box(10,a,h,1,1,1,pane)
    model.cross_section(3,3,0,7,7,2,brass)
    return model


if __name__ == "__main__":
    directory=runtime_path("zzz-nova-motion")/"models"
    serving_bowl().save(directory,"36-keepers-bowl",prefix="")
    beam_lantern().save(directory,"37-beam-lantern",prefix="")
