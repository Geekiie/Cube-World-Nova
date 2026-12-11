# Warden attack visuals

The dedicated server chooses the attack phase, duration, sequence, center and damage radius. The client uses those values to draw the attack. During windup the Warden raises both hands over its lantern head and the amber band contracts. On impact its torso folds forward, its hands strike down and a mint band expands to the edge of the blast. During cooldown its joints settle back to Alpha's locomotion pose.

Edit `warden.lua` to change the pose keys, timing fractions and the two materials. Edit the client module in `../native/vale_draw.cpp` to change mesh geometry or D3D9 pipeline state. It draws a segmented boundary, eight inward markers and an animated inner band in block units at the server's attack center. Opaque terrain is already in the depth buffer. The pass enables depth testing and restores the preceding render state before the creature draws.

`../vale_visual.lua` registers the `animation.pose` callback. Its `e.frame` is a borrowed `cube::NovaPoseFrame*` for this invocation. The SDK exports the structure in `nova/native/include/cube/NovaPoseFrame.h`. The engine calls this event inside `Creature::AnimationState::addSprites` after calculating the normal pose targets and before blending them into the sprite transforms. The source patch is part of the pack's `nova/engine-pack/patches/lantern-vale` directory.

Players use the compiled client, server and mod folder from the same pack. Authors can change the Lua pose keys with the existing matched hosts. Recompile the client DLL after editing its C++ code. Rebuild and distribute the matched pack after editing an engine patch.

## Recording an attack

Set `NOVA_VALE_CAPTURE_DIR` to a separate output directory for each test client. Face the Warden with its head, hands and the ground around its feet in view. The recorder reads the D3D9 back buffer after the completed game scene. It writes up to three frames per phase, one per attack sequence. Windup and impact capture require visible pixels matching their distinct material. Normal play leaves this recorder disabled.

`captures.tsv` records each bitmap's dimensions, sequence, phase fraction, pixel coordinates of the head and hands from their final sprite transforms, projected attack origin, submitted triangle count and count of pixels in the material's opaque color. Compare the head and hand positions between windup and impact in the bitmaps. Outputs use the actual back buffer's top-left pixel origin. If a requested frame falls outside the camera or the ground hides the ring, `capture-diagnostics.log` records the reason.
