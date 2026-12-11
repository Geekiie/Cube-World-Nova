#pragma once

namespace cube::wollay {
inline bool portCounterHours(int job,int hour)
{
    return job>=0 && job<=5 && hour>=0 && hour<24 && (job==0 || (hour>=6 && hour<20));
}
inline const wchar_t *shutteredPortLine(int job,bool east)
{
    switch(job) {
    case 1:return east?L"The broth pot goes on at six. Mera has skewers at the wagon if you came in hungry.":
                        L"The bread will be ready at six. Ivo keeps a little supper at the wagon all night.";
    case 2:return east?L"The cutting wheel starts at six. Leave the glass by the loading rail till morning.":
                        L"My reed bundles stay dry under the awning. Come back after six and I'll weigh them.";
    case 3:return east?L"I banked the forge for the night. Bring the bent iron back at six.":
                        L"My coals are covered. First light, six o'clock, and I can put an edge on that axe.";
    case 4:return east?L"I've locked the tally chest. I can count out your silver when the court opens at six.":
                        L"Your account can wait under seal till six. The wagon keeps a spare tonic for the night watch.";
    case 5:return east?L"The blue seal stays in its box till six. The signed accord is on the public table if you've come to read it.":
                        L"The charter rolls open at six. Both signatures are on the public table for anyone arriving late.";
    default:return L"";
    }
}
}
