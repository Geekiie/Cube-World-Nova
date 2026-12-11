// 2.2.224 points of interest, CONTENT D (notes2222x\poi-d.md). Included by CavernPoi.inl inside
// caverns::landscape::poi. Return the biome's Set for each look this file holds, an empty Set otherwise.
// The nine deep biomes: Heart of Magma 77, Dead King's Necropolis 78, Titans' Graveyard 81, Vampire Court 85,
// The Lich Library 87, Glacial Citadel 95, The Kraken Deep 96, Starfall Crater 98, The Worldroot 99 (twenty each).
// Each biome's shapes live in poi/d/ (one file each, its own namespace), sharing the shapes in poi/d/PoiDKit.inl.
#include "cube/poi/d/PoiDKit.inl"
#include "cube/poi/d/PoiDMagma.inl"
#include "cube/poi/d/PoiDNecropolis.inl"
#include "cube/poi/d/PoiDTitans.inl"
#include "cube/poi/d/PoiDVampire.inl"
#include "cube/poi/d/PoiDLibrary.inl"
#include "cube/poi/d/PoiDGlacial.inl"
#include "cube/poi/d/PoiDKraken.inl"
#include "cube/poi/d/PoiDStarfall.inl"
#include "cube/poi/d/PoiDWorldroot.inl"
inline Set setD(int look) {
    switch(look) {
    case 77:return {d_magmaSet,int(std::size(d_magmaSet))};
    case 78:return {d_necroSet,int(std::size(d_necroSet))};
    case 81:return {d_titansSet,int(std::size(d_titansSet))};
    case 85:return {d_vampireSet,int(std::size(d_vampireSet))};
    case 87:return {d_librarySet,int(std::size(d_librarySet))};
    case 95:return {d_glacialSet,int(std::size(d_glacialSet))};
    case 96:return {d_krakenSet,int(std::size(d_krakenSet))};
    case 98:return {d_starfallSet,int(std::size(d_starfallSet))};
    case 99:return {d_worldrootSet,int(std::size(d_worldrootSet))};
    default:return {};
    }
}
