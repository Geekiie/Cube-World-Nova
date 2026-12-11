# Post-damage event

`combat.damage_applied` fires once when a hit reduces its target's HP. The host that applies the hit emits it after settling the new HP. This includes regular combat, player hits forwarded by the server, and fall damage. An absorbed hit, a heal, and an amount too small to change the stored HP produce no event. Bomb fuse countdowns, despawning and arbitrary HP assignments are outside the hit system.

The event carries the target's normal creature and world fields. `e.value` is the positive difference between `e.hp_before` and `e.hp_after`. A lethal hit reports only the HP the target had left. `e.attacker` is the attacker's creature ID, or zero for environmental damage. `e.local_attacker` is 1 when the attacker is the local player. `e.critical` and `e.hit_type` come from the applied hit. Numeric callback returns leave the recorded loss intact for all listeners.

An owning client emits hits it applies to its player. The world that applies damage to an NPC emits the NPC's event. Consumers can route notifications to another participant with `nova.send`. This event adds no packets to the base engine protocol.
