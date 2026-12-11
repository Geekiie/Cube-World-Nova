// Standalone text formatting check using the shipped client control resolver.
#include "cube/WollayControls.h"
#include <cstdio>
#include <string>
int main(int argc,char **argv) {
    using namespace cube::controls;
    const bool custom=argc>1 && std::string(argv[1])=="custom";
    const wchar_t *expected=custom?L"Press (E) to Interact":L"Press (R) to Interact";
    if(interactionPrompt("interact")!=expected || prompt("interact",L"Take food and place it by the kettle")!=expected)return 1;
    if(interactionPrompt("pickup")!=(custom?L"Press (R) to Interact":L"Press (E) to Interact"))return 2;
    if(interactionPrompt("tool",true)!=L"Hold (G) to Interact" || interactionPrompt("tool",false,true)!=L"Press (Shift+G) to Interact")return 3;
    if(!interactionPrompt("unknown-fictional-binding").empty())return 4;
    std::puts(custom?"PASS rebound E interaction, R pickup, actual hold and chord.":"PASS default R interaction and E pickup with one unambiguous label.");
    return 0;
}
