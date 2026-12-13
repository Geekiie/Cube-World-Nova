# Offline combat previews

The standalone exporter samples the grounded greatsword chain and Nova attack poses at 120 Hz. It uses the combat headers and the combo pose implementation directly. No game, launcher or server process is required. The movies are silent, with two simultaneous views at 720p60. Short moves have a slower second pass, and both greatsword clips run two full cycles at normal speed. The exported hit list drives the contact cues.

The studio uses representative equipment, local voxel models, a fixed practice target and a separate renderer. Positioning, the camera, contact flashes, trails, projectile paths and target recoil illustrate the moves. Timing and spacing on the practice platform are for presentation. Use gameplay to evaluate collision, actual damage, live effects, blending and audio.

## Render from a source build

Use the repository root and a VS x86 developer prompt with Python on PATH. The sampler reads the include paths and defines for Cube from the existing Ninja build in build-nova/obj. Use --build to select a different configured Ninja build. The renderer needs the local Play Nova data1.db, the Windows Consolas and Bahnschrift fonts, OpenGL 3.3 and an NVIDIA H.264 encoder.

The renderer looks for `Play Nova` in the repository or a parent directory. For an installation elsewhere, set `NOVA_PLAY` to the path of the folder containing `data1.db`. It opens that file read-only.

~~~bat
python -m pip install --target build-nova\video-libs moderngl av numpy pillow
python nova\tools\motion_reel\export.py
python nova\tools\motion_reel\render.py "build-nova\Videos"
python nova\tools\motion_reel\verify.py "build-nova\Videos"
~~~

The renderer skips existing MP4s by default. Append playlist numbers separated by spaces to replace specific clips, or use a new folder for a fresh set. Verification decodes every frame, checks stream format, timing and motion in each panel, and writes index.html alongside the clips. The playlist is local and can move with the folder. Filter by group or text, use the arrow keys for adjacent clips and the comma and period keys for individual frames. Turn off Auto-next to loop.

For a shorter review, run `python nova\tools\motion_reel\highlights.py "build-nova\Videos\Revised combat - highlights.mp4"` after exporting. It encodes the twelve examples in order, prints their start times and checks the decoded frames. Append `--greatsword` to encode only the held and tapped sequences. The complete playlist and the highlights file can be produced independently. Use a fresh folder for a new complete playlist because retired attacks change the numbering.

Only the tools belong in Git. Keep exported poses, local assets and finished clips outside the source tree or in ignored build directories.
