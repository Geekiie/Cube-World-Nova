"""Verify the 14 shipped travel phrases are distinct, seekable stereo Vorbis streams."""
import argparse
import hashlib
from pathlib import Path
import struct


THEMES = ("meadow", "hearth", "water", "hollow", "rain", "peril", "wonder")


def check_stream(path):
    data = path.read_bytes()
    cursor = pages = duration = 0
    serial = None
    while cursor < len(data):
        header = data[cursor:cursor+27]
        assert len(header) == 27 and header[:5] == b"OggS\x00", path
        flags = header[5]
        granule, stream_id, sequence = struct.unpack_from("<qII", header, 6)
        assert sequence == pages and (serial is None or serial == stream_id), path
        serial = stream_id
        n = header[26]
        table = data[cursor+27:cursor+27+n]
        assert len(table) == n, path
        body = cursor+27+n
        end = body+sum(table)
        assert end <= len(data), path
        if pages == 0:
            assert flags & 2 and data[body:body+7] == b"\x01vorbis", path
            assert data[body+11] == 2 and struct.unpack_from("<I", data, body+12)[0] == 24000, path
        if granule >= 0:
            assert granule >= duration, path
            duration = granule
        pages += 1
        cursor = end
    assert pages >= 3 and flags & 4 and 4 * 24000 <= duration <= 8 * 24000, path
    return duration, hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mods", required=True, type=Path)
    root = parser.parse_args().mods/"lantern-vale"/"music"
    hashes = set()
    for theme in THEMES:
        a, b = (check_stream(root/(theme+suffix+".ogg")) for suffix in ("-a", "-b"))
        assert a[0] == b[0], theme
        hashes.update((a[1], b[1]))
    assert len(hashes) == 14
    print("Seven field themes, fourteen distinct stereo Vorbis files, complete elapsed samples and final pages passed.")


if __name__ == "__main__":
    main()
