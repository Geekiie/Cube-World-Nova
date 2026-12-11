# Ready-built Nova

`files/` holds Nova's programs, compiled from `alpha/` at the commit named in `manifest.json`, the
Microsoft Visual C++ runtime they need, and the few files the build generates. `manifest.json` lists
every file of a finished play folder with its SHA-256 and where it sits in this repository; most of them
are the content under `nova/mods`. `Install Nova.cmd` at the top of the download uses it.

Nothing here is a Cube World file. To compile the programs yourself, use `nova/Build-From-Source.cmd`.
