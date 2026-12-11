# Make this Cube World Nova mod for me

Give the coding agent an extracted Nova AI kit, the matching Cube World Alpha source, the mod request, and access to your own game assets if you want it to run gameplay tests. Fill in the paths and paste the following.

```text
Make and package this Cube World Nova mod for me.

Mod idea:
[Describe what I should see, hear or be able to do, how to trigger it,
and what other players should see. Use sensible defaults for minor details.]

Nova AI kit: [path containing sdk/ and package/]
Alpha source: [path to Infinite-Cubes-main/alpha]
Installed mod pack to preserve: [use the kit's matched pack unless I specify another]
Owned game assets for verification: [path, if available]
Permission to open local game windows or start a server: [yes/no and any limits]
Output: [directory for the installable result]

Start with sdk/AUTHORING.md, package/nova/AI-MODDING.md, the examples and the
installed pack recipe in package/nova/engine-pack/pack.json when present.
Implement the idea, compile it, and deliver it ready to use.

Use Lua or assets for behavior supported by the existing API. For native
code on an existing callback, compile against the matching role's headers
and import library. For changes to hard-coded engine behavior, follow the
SDK's source-patch workflow. Prepare the integrated Alpha tree, find the
actual implementation in src/cube, include/cube, plasma or nova-engine,
and change it. You may add an engine event or replace a subsystem when
that is what my idea needs. Include the patch and all supporting assets.

Compose the change with the pack I supplied. Keep its recipe and patch
order. For an engine change, build the whole pack with this command using
the actual paths, keeping the source and installation clean:

sdk\Build.cmd --alpha "<Alpha source>" --pack "<pack.json>" --output "<new distribution directory>"

Put each network decision on its owning side. Replicate shared state and
handle late joins if relevant. If the mod changes saved data, version it
and test a disposable old save. Exercise the feature through its normal
gameplay path, within my test permissions. Tell me exactly what was
verified and what still needs a test.

For a Lua, asset or compatible native mod, give me one complete folder
for mods/, including its DLLs and assets. For an engine change, give me
the complete rebuilt player/server ZIP for everyone, the updated author
kit, and the portable recipe and patches. Build the ZIPs with
sdk/release.py as documented. Give me the download paths, installation
and launch instructions, and the shortest way to see the mod working.
```
