"""Resolve every native sound lookup against the real Alpha database and the mounted mods."""
from argparse import ArgumentParser
from array import array
from pathlib import Path
import re
import sqlite3
import wave


def validate(composed, mods, installed):
    controller = (composed / 'src/cube/GameController.cpp').read_text(encoding='utf8')
    audio = (composed / 'src/cube/XAudio2Engine.cpp').read_text(encoding='utf8')
    requested = set(re.findall(r'm_audio->soundId\((?:path\s*\+\s*)?"([^"]+\.wav)"\)', controller))
    basin = composed / 'include/cube/BasinCraft.h'
    basin_sounds = set(re.findall(r'"([^"\n]+\.wav)"', basin.read_text(encoding='utf8'))) if basin.is_file() else set()
    requested.update(basin_sounds)
    assets = {p.name: p for p in mods.glob('*/assets/db/data2.db/*.wav')}
    with sqlite3.connect((installed / 'data2.db').resolve().as_uri()+'?mode=ro', uri=True) as db:
        stored = {row[0] for row in db.execute('SELECT key FROM blobs')}
    available = stored | set(assets)
    if 'Fireball.wav' in available and 'm_database->read("Fireball.wav", stream)' in audio:
        available.add('fireball.wav')
    missing = sorted(requested - available)
    if len(requested) < 90 or missing:
        raise ValueError(f'{len(requested)} device lookups, missing {missing}')
    unique = ['bird3.wav','cry.wav','ridge-dragon-exhale.wav','cloud-whale-song.wav']
    if 'sounding-coil-bowwash.wav' in requested:
        unique.append('sounding-coil-bowwash.wav')
    if 'meridian-vault-chime.wav' in requested:
        unique.append('meridian-vault-chime.wav')
    for name in [*unique, *sorted(basin_sounds)]:
        with wave.open(str(assets[name]),'rb') as sample:
            assert sample.getsampwidth()==2 and sample.getnchannels()==1
            samples=array('h',sample.readframes(sample.getnframes()))
            duration=len(samples)/sample.getframerate()
            peak=max(map(abs,samples))
            assert .85 < duration < 5 and 10000 < peak < 30000
            assert abs(samples[0]) < 16 and abs(samples[-1]) < 128
            print(f'{name}  {duration:.3f} s  peak {peak}/32768')
    print(f'All {len(requested)} native sound lookups resolve against the mounted sound bank.')


if __name__=='__main__':
    cli=ArgumentParser(description=__doc__)
    for arg in ('composed','mods','installed'):
        cli.add_argument('--'+arg,type=Path,required=True)
    args=cli.parse_args()
    validate(args.composed,args.mods,args.installed)
