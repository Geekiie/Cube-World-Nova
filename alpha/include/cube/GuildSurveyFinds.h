#pragma once

namespace cube { namespace guild {
struct SurveyFind {
    const char *model;
    const wchar_t *action;
    const wchar_t *question;
    const wchar_t *reading;
    const char *note;
    float width,depth,height;
};
constexpr SurveyFind surveyFinds[]={
    {"zzzzzzzzzzzzz-assay-fork.cub",L"Sound the assay fork",
     L"The prism cutters left an assay fork below. Which tine still rings?",
     L"The pale tine rings twice. The blue tine gives a dull tap. A hairline runs down its foot.",
     "Assay fork: the blue tine cracked at the foot",2.05f,1.38f,2.16f},
    {"zzzzzzzzzzzzz-pump-cam.cub",L"Inspect the pump cam",
     L"The pumps stopped before the old shift came up. Which tooth did the cam lose?",
     L"Three teeth have polished tips. The fourth socket holds a snapped pin. The return stroke failed.",
     "Pump cam: the return tooth lost its pin",2.10f,1.38f,1.93f},
    {"zzzzzzzzzzzzz-flood-gauge.cub",L"Read the flood gauge",
     L"The crews disagree on the old high-water mark. Read the brass gauge.",
     L"White silt fills the third notch. The fourth is clean. The old waterline stood three marks high.",
     "Flood gauge: white silt reaches the third notch",1.75f,1.17f,2.34f},
    {"zzzzzzzzzzzzz-graft-round.cub",L"Trace the graft rings",
     L"The root tender saved a round from the first orchard. Did both grafts take?",
     L"Two hearts share the first rings. Only the green limb laid down another ring after the lean winter.",
     "Graft round: one limb survived the lean winter",2.25f,1.72f,1.97f},
    {"zzzzzzzzzzzzz-kiln-cones.cub",L"Read the kiln witnesses",
     L"Check the witness cones the potters sealed below. Which bank of the kiln ran hottest?",
     L"The left cone has folded onto its brick. The middle bowed. The right still stands straight.",
     "Kiln witnesses: the left bank ran hottest",2.25f,1.38f,1.75f},
    {"zzzzzzzzzzzzz-eclipse-dial.cub",L"Read the eclipse dial",
     L"The night surveyors used a dial before the clock arrived. Which star marks its zero?",
     L"The narrow ring sights a lone silver stud beyond the seven-star arc. Its name is cut beneath: Wick.",
     "Eclipse dial: the lone Wick star marks zero",2.10f,1.34f,2.21f}
};
constexpr int SurveyFindTag=0x53460000;
// Landing instruments follow the historical fixed-object prefix.
constexpr int LandingFind=0x8000;
constexpr unsigned SurveyQuestion=1u<<31;
inline bool surveyFind(int tag) {
    return (tag&0xffff0000)==SurveyFindTag && (tag&255)<6 && ((tag>>8)&127)<14;
}
inline bool landingFind(int tag) { return surveyFind(tag) && (tag&LandingFind); }
inline int surveyTheme(int tag) { return tag&255; }
inline int surveyFloor(int tag) { return (tag>>8)&127; }
} }
