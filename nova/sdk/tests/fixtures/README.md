# Lantern Vale save fixtures

`world_server_341127.db` was created by running the original Cube World Alpha dedicated server on seed 341127 until it wrote its world clock, then entering `q`. The original server SHA-256 was `1ffbcbce251e1506a63c9ce18ab0009d5553fcbb9e6202be2bc3a7d870d34fb1`. The fixture SHA-256 is `2d6bf056f5ab0fdd1ab3a4548be207c514a5ace8e16192a2dbbb5a9f854f2783`. Its Alpha `time` blob contains day 0 and time 43299840. To generate a fresh world with the same seed on a test machine, use `python sdk/tests/alpha_world_fixture.py "path/to/Alpha" "path/to/new.db"`. The clock and file hash depend on timing.

`lantern-vale-v1.txt` represents a prior Lantern Vale save. Schema 1 stored phase, attack sequence and milliseconds remaining. Schema 2 stores phase, sequence, elapsed milliseconds and the cumulative count of player hits. Both versions use the world-local SQLite key `nova/lantern-vale/encounter`. For sequence 11, a windup with 1700 ms remaining becomes 700 ms elapsed and zero previously recorded hits.

`python sdk/tests/lantern_vale.py "path/to/Alpha" --package "path/to/built/package"` loads a disposable copy, moves two protocol peers to the generated landmark, compares their observed impacts, and tests migration. It starts listening dedicated servers from the SDK's stable path. Use an authorized test machine.
