"""Verify the expedition reader's four depth bands using native-format map records."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
from stage_expeditions import FIXED, RECORD, land_hash, map_towns


def check():
    generation = 6618
    bands = {180:(3,5,12),300:(4,7,15),400:(6,9,25),704:(10,14,36)}
    touched = {r:set() for r in bands}
    for record_seed in range(250):
        raw = bytearray(4 + 4096*14 + 64*RECORD.size)
        points = []
        expected = []
        for slot,(radius,(first,last,span)) in enumerate(bands.items()):
            x,y = 2048 * (slot+record_seed) + 1152, 2048 * (4100+slot) + 1152
            seed = record_seed if radius==300 else generation
            footprint = land_hash(seed,x//256,y//256) % span
            floors = first + footprint*(last-first+1)//span
            touched[radius].add(floors)
            points.append((x,y))
            expected.append((radius,floors))
            RECORD.pack_into(raw, len(raw) - (64-slot)*RECORD.size, 1,0,record_seed,2,0,130.,x*FIXED,y*FIXED,float(radius))
        observed = map_towns({"reg":raw},generation)
        assert set(observed) == set(points)
        assert [(observed[p]["radius"],observed[p]["floors"]) for p in points] == expected
    assert all(found == set(range(bands[r][0],bands[r][1]+1)) for r,found in touched.items())
    print("All 1,000 serialized settlements retained their class, physical footprint depth and coordinates.")


if __name__ == "__main__":
    check()
