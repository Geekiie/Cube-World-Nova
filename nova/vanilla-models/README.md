# Models based on the game's own models

Some Nova models are recolours or edits of models that ship with Cube World Alpha. Those shapes belong to
the game, so they are not stored here. `index.json` lists each such model with the game model it starts
from, and `deltas.bin` holds only Nova's changes: which voxels were recoloured (and to what), which were
removed, and which were added.

`nova/tools/restore_vanilla_models.py` rebuilds the finished models from your own `data1.db` and checks
each one against its recorded SHA-256. `Build-Nova.cmd` runs it for you before a build, and the installer
of a ready-built package does the same on the player's computer.
