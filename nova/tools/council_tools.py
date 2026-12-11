"""Rebuild the joiner's beech mallet and the mason's stone-dressing hammer."""
from asset_paths import runtime_path
from fieldcraft_models import cub


def haft(x, y, z):
    if abs(x) > 1 or abs(y) > 1 or z > 14:
        return None
    if z in (1, 5):
        return 86, 57, 43
    if z < 6:
        return (125, 78, 52) if (y + z) % 3 else (146, 94, 59)
    return (173, 123, 75) if x >= 0 else (150, 103, 63)


def mallet(x, y, z):
    # The wedged tenon is visible across the top. Each striking face has a
    # bevel and end grain, while the side shows the pale lengthwise beech.
    if 10 <= z <= 15 and abs(x) <= 5 and abs(y) <= 2:
        if abs(x) == 5 and (abs(y) == 2 or z in (10, 15)):
            return None
        if abs(x) <= 1 and y == 0 and z == 15:
            return 99, 63, 41
        if abs(x) == 5:
            return (183, 135, 83) if (int(y) + z) % 3 else (156, 111, 72)
        if abs(x) == 4 and z != 15:
            return 146, 98, 64
        return (210, 166, 111) if (int(y) + z // 2) % 3 else (192, 142, 88)
    return haft(x, y, z)


def pick(x, y, z):
    if abs(y) <= 1:
        if -5 <= x <= -2 and 11 <= z <= 14:
            if x == -5 and z == 14:
                return None
            return (175, 177, 161) if z == 14 or x == -5 else (112, 119, 114)
        if abs(x) <= 1 and 10 <= z <= 15:
            if z == 15 and y == 0:
                return 130, 86, 54
            return 99, 105, 102
        if 2 <= x <= 6 and z == 14 - (x - 2) // 2:
            return (191, 194, 174) if y == 0 else (124, 134, 128)
        if 2 <= x <= 4 and z == 13 - (x - 2) // 2:
            return 103, 111, 109
        if x == 6 and y == 0 and z == 11:
            return 149, 158, 152
    return haft(x, y, z)


def build(out):
    out.mkdir(parents=True, exist_ok=True)
    prefix = "z" * 42
    cub(prefix + "-beech-mallet.cub", (13, 5, 16), mallet, out)
    cub(prefix + "-dressing-pick.cub", (13, 5, 16), pick, out)


if __name__ == "__main__":
    build(runtime_path("zz-nova-fieldcraft") / "models")
