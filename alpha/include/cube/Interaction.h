// Queued interaction for a creature.
#pragma once
#include "cube/Item.h"

namespace cube {

// World::update handles them.
enum InteractionType : unsigned char {
    InteractionUseConsumable = 1,
    InteractionTalk = 2,
    InteractionUseObject = 3,
    InteractionPickUp = 5,
    InteractionDrop = 6,
    InteractionBuild = 7,
    InteractionCallCompanion = 8,
    InteractionFish = 9,
    InteractionJourneyArt = 18,
    InteractionBrowseShop = 19,
    InteractionCrownOrder = 20,
    InteractionReadCatch = 21,
    InteractionTalkHold = 22, // a conversation choice: keeps the townsperson still (TalkHold.h)
    // 2.2.11: a choice in the guild's talk menu or the guild journal (TownGuild.cpp guild::menu);
    // homeRevision = guild::MenuCode | action<<8 | argument, position = the hall person's spawnSlot.
    InteractionGuildMenu = 23,
    // 2.2.11: an ingredient handed to a village cook through the conversation's give slot
    // (CookOrders.h); item = the ingredient, position = the cook's spawnSlot.
    InteractionGiveItem = 24
};

// The producer supplies the interaction type byte.
struct Interaction {
    Interaction()
        : position(-1, -1, -1),
          pickupKey(0),
          unused12a(1), homeRevision(0), homeOwner{}
    {}

    Item item;
    plasma::Vector<3, int> position; // zone x/y and object index
    unsigned int pickupKey;          // identifies the clicked drop if another pickup shifts the item list
    InteractionType type;
    short unused12a; // 1 in constructor; nothing reads it
    int homeRevision;
    unsigned char homeOwner[16];
};

}
