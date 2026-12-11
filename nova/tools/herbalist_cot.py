"""A quilted recovery pallet, cup of tea and folded linen for the back of the guild hall."""
from asset_paths import runtime_path
from grove_models import Cub


def carve(folder):
    mat = Cub(15, 29, 8)
    oak = (111, 78, 56)
    linen = (210, 187, 144)
    green = (94, 122, 101)
    green_light = (127, 150, 118)
    for x in (1, 10):
        for y in (2, 23):
            mat.box(x, y, 0, 2, 3, 3, oak)
    mat.box(1, 1, 2, 11, 25, 1, (136, 97, 67))
    mat.box(1, 2, 3, 11, 22, 1, linen)
    mat.box(2, 3, 4, 9, 5, 2, (218, 202, 162))
    mat.box(1, 10, 4, 11, 15, 1, green)
    for y in (12, 20, 23):
        mat.box(1, y, 5, 11, 1, 1, green_light)
    mat.box(2, 10, 5, 9, 1, 1, (169, 161, 119))
    # The low side shelf holds folded rubbing cloths and a glazed earthen cup.
    mat.box(11, 3, 2, 4, 9, 1, oak)
    mat.box(12, 8, 3, 3, 4, 2, (197, 175, 139))
    mat.box(12, 4, 3, 2, 3, 2, (153, 106, 77))
    mat.box(12, 5, 5, 2, 1, 1, (103, 87, 55))
    mat.save(folder, "-herbalists-cot", prefix="z" * 60)


if __name__ == "__main__":
    carve(runtime_path("zz-nova-fieldcraft") / "models")
