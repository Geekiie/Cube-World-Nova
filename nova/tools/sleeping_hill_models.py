"""Sculpt the Riven Hill on Alpha's five articulated golem joints."""
from pathlib import Path
import argparse

OFFSETS = (4242,9551,840,84800,9242,9846,127,9,9483,394,123,4834,32444,24355,
           2433,17,34234,42342,4243,14,184934,1987,3094,1901,89409,4813,37,
           143,3490,19483,1343,432,84732,9184,9612,1233,3434,1839,2984,1993,
           2984,4895,816583,13)
from riven_body import generate

def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--game",type=Path,help="Accepted for older build recipes.")
    cli.add_argument("--out",type=Path,required=True)
    generate(cli.parse_args().out)

if __name__=="__main__": main()
