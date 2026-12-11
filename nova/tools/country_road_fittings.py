"""Hand carve the carrier's wrap and the surviving fittings along the older road."""
from asset_paths import runtime_path
from grove_models import Cub


def carve(folder):
    parcel = Cub(19, 14, 12)
    cloth = (172, 158, 119)
    fold = (135, 123, 93)
    selvage = (199, 182, 136)
    leather = (103, 77, 51)
    parcel.box(2, 2, 0, 15, 10, 1, fold)
    parcel.box(1, 1, 1, 17, 12, 8, cloth)
    parcel.box(0, 2, 3, 19, 10, 4, cloth)
    parcel.box(2, 2, 9, 15, 10, 1, selvage)
    for x in (4, 13):
        parcel.box(x, 1, 0, 2, 12, 2, leather)
        parcel.box(x, 0, 2, 2, 2, 7, leather)
        parcel.box(x, 12, 2, 2, 2, 7, leather)
        parcel.box(x, 1, 9, 2, 12, 2, leather)
        parcel.box(x, 0, 6, 2, 1, 2, (193, 151, 77))
    parcel.box(6, 2, 9, 6, 3, 2, fold)
    parcel.box(7, 5, 10, 5, 6, 1, selvage)
    parcel.save(folder, "30-market-wrap", prefix="")

    oak = (114, 82, 55)
    worn = (149, 112, 75)
    grain = (126, 93, 64)
    iron = (65, 66, 62)
    brass = (163, 132, 73)
    bench = Cub(32, 16, 21)
    for x in (2, 27):
        for y in (2, 11):
            bench.box(x, y, 0, 3, 3, 10, oak)
        bench.box(x, 1, 6, 3, 14, 2, grain)
    for y in (1, 13):
        bench.box(2, y, 7, 28, 2, 3, oak)
    for y in range(0, 16, 4):
        bench.box(0, y, 10, 32, 4, 2, grain if y == 8 else worn)
        for x in (3, 27):
            bench.box(x, y + 2, 11, 1, 1, 1, iron)
    bench.box(20, 5, 12, 5, 6, 1, oak)
    bench.box(22, 7, 13, 2, 2, 7, brass)
    bench.box(16, 7, 18, 14, 2, 1, iron)
    for x in (16, 28):
        bench.box(x, 7, 14, 1, 1, 4, brass)
        bench.box(x - 2, 5, 13, 5, 5, 1, brass)
    bench.save(folder, "31-receiving-weighboard", prefix="")

    sandstone = (141, 128, 99)
    face = (163, 146, 111)
    lichen = (124, 134, 86)
    dark = (82, 74, 63)

    def footing(model, x, y, w, d):
        model.box(x + 1, y, 0, w - 2, d, 2, sandstone)
        model.box(x, y + 1, 1, w, d - 2, 3, sandstone)
        model.box(x + 1, y + 1, 4, w - 2, d - 2, 1, face)
        model.box(x + 1, y + d - 3, 4, 3, 2, 1, lichen)

    def ring(model, x, y, z):
        model.box(x, y, z + 1, 1, 2, 4, iron)
        model.box(x + 4, y, z + 1, 1, 2, 4, iron)
        model.box(x + 1, y, z, 3, 2, 1, iron)
        model.box(x + 1, y, z + 5, 3, 2, 1, (108, 104, 85))

    beam = Cub(35, 19, 21)
    footing(beam, 0, 4, 13, 12)
    footing(beam, 23, 7, 11, 10)
    beam.box(4, 8, 4, 5, 5, 13, grain)
    beam.box(5, 8, 17, 3, 5, 1, worn)
    beam.box(24, 9, 5, 5, 5, 7, oak)
    beam.box(25, 10, 12, 3, 3, 1, worn)
    for x, z, length in ((2, 15, 9), (11, 14, 9), (20, 13, 7), (27, 12, 6)):
        beam.box(x, 8, z, length, 4, 4, oak)
        beam.box(x, 8, z + 3, length, 4, 1, grain)
    beam.box(9, 7, 14, 3, 6, 5, iron)
    beam.box(10, 6, 15, 1, 1, 1, brass)
    ring(beam, 8, 6, 8)
    ring(beam, 24, 7, 6)
    beam.save(folder, "32-ferry-ring-beam", prefix="")

    stone = Cub(35, 19, 18)
    footing(stone, 1, 3, 24, 14)
    stone.box(4, 5, 4, 18, 9, 7, sandstone)
    stone.box(6, 6, 11, 14, 7, 3, face)
    stone.box(8, 7, 14, 9, 5, 1, face)
    for x in (8, 15):
        stone.box(x, 6, 11, 2, 6, 1, dark)
        stone.box(x, 5, 6, 2, 1, 5, dark)
    ring(stone, 9, 3, 4)
    for x, y, z, w in ((24, 8, 0, 9), (26, 9, 3, 6), (27, 10, 5, 4)):
        stone.box(x, y, z, w, w - 2, 3, sandstone if z < 5 else face)
    stone.save(folder, "33-sled-rope-stone", prefix="")

    hearth = Cub(35, 19, 17)
    for x, y, w, d in ((1, 5, 10, 10), (10, 7, 9, 10), (18, 7, 8, 10)):
        footing(hearth, x, y, w, d)
    soot = (61, 58, 53)
    for x, y, w in ((3, 5, 6), (12, 6, 7), (20, 7, 5)):
        hearth.box(x, y, 2, w, 6, 4, (100, 91, 78))
        hearth.box(x + 1, y - 1, 2, w - 2, 2, 3, soot)
        hearth.box(x - 1, y, 6, w + 1, 6, 2, sandstone)
    hearth.box(6, 9, 8, 13, 5, 2, sandstone)
    hearth.box(8, 10, 10, 6, 3, 2, face)
    hearth.box(26, 4, 0, 5, 5, 13, grain)
    hearth.box(27, 4, 13, 3, 4, 1, worn)
    for z in (5, 7, 9):
        hearth.box(26, 4, z, 3, 1, 1, (176, 136, 91))
    hearth.save(folder, "34-colliers-fire-mouth", prefix="")

    rubbing = Cub(15, 11, 4)
    rubbing.box(1, 1, 0, 13, 9, 1, (131, 115, 87))
    rubbing.box(0, 1, 1, 13, 8, 1, (199, 185, 149))
    rubbing.box(1, 0, 1, 11, 1, 1, (208, 196, 160))
    rubbing.box(11, 0, 2, 3, 9, 1, (188, 172, 136))
    for x in (3, 5, 7):
        rubbing.box(x, 3, 2, 1, 3, 1, (110, 102, 87))
    rubbing.box(7, 6, 2, 3, 2, 2, soot)
    rubbing.save(folder, "35-paper-and-charcoal", prefix="")


if __name__ == "__main__":
    carve(runtime_path("zzz-nova-motion") / "models")
