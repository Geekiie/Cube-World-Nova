"""Emit the Alpha enum names in the same Lua table used by the host and editor."""
import re

def table(headers):
    values = {}
    lines = ["-- Generated from the Alpha headers by the Nova SDK.", "return {"]
    enum = re.compile(r"\benum(?:\s+\w+)?(?:\s*:\s*[\w ]+)?\s*\{([^{}]*)\}", re.S)
    for path in [*sorted(headers.glob("*Ids.h")), headers/"Block.h", headers/"Item.h"]:
        source = re.sub(r"/\*.*?\*/|//[^\n]*", "", path.read_text(), flags=re.S)
        lines.append("    -- " + path.name)
        for body in enum.findall(source):
            last = -1
            for entry in body.split(","):
                entry = entry.strip()
                if not entry: continue
                key, sep, rhs = entry.partition("=")
                key = key.strip()
                if key == "SpiritCapacity": continue  # nested Item constant
                if not sep: value = last+1
                elif key == "BlockFlagMask":
                    value=sum(1<<values[k] for k in ("BlockFlagDestructible","BlockFlagInterior","BlockFlagUnderwater"))
                else: value = int(rhs.strip(),0)
                last=value
                values[key]=value
                lines.append(f"    {key} = {value},")
    return "\n".join(lines+["}",""])
