#pragma once
#include <algorithm>
#include <charconv>
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace nova {
class ModelSlots {
public:
    explicit ModelSlots(int firstSlot) : first(firstSlot), highest(firstSlot-1) {}

    void read(std::istream &input, const std::string &localOwner)
    {
        std::string line;
        while (std::getline(input,line)) {
            if (!line.empty() && line.back()=='\r') line.pop_back();
            if (line.empty() || line.front()=='#') continue;
            const auto tab=line.find('\t');
            if (tab==std::string::npos) fail(line);
            int slot=0;
            const auto n=std::from_chars(line.data(),line.data()+tab,slot);
            const auto key=line.substr(tab+1);
            const auto slash=key.find('/');
            if (n.ec!=std::errc{} || n.ptr!=line.data()+tab || slot<first || slot>32767 ||
                slash==std::string::npos || slash==0 || key.size()<slash+6 ||
                key.compare(key.size()-4,4,".cub")!=0 || key.find_first_of("\\:\t\r")!=std::string::npos ||
                key.find("//")!=std::string::npos || key.find("/./")!=std::string::npos ||
                key.find("/../")!=std::string::npos || (!localOwner.empty() && key.substr(0,slash)!=localOwner))
                fail(line);
            const auto star=key.find('*');
            if (star!=std::string::npos &&
                (star!=slash+4 || key.size()!=star+5 || key[slash+1]<'0' || key[slash+1]>'9' ||
                 key[slash+2]<'0' || key[slash+2]>'9' || key[slash+3]!='-')) fail(line);
            if (!slots.emplace(key,slot).second || !numbers.insert(slot).second) fail(line);
            highest=std::max(highest,slot);
        }
        if (!input.eof()) throw std::runtime_error("Could not read model slot register");
    }

    int size() const { return highest-first+1; }
    int bind(const std::string &owner, const std::string &name)
    {
        auto i=slots.find(owner+"/"+name);
        if (i==slots.end() && name.size()>7 && name[2]=='-' && name.find('/')==std::string::npos)
            i=slots.find(owner+"/"+name.substr(0,3)+"*.cub");
        if (i==slots.end()) throw std::runtime_error("Assign a permanent model slot to "+owner+"/"+name);
        if (!bound.insert(i->second).second) throw std::runtime_error("Two models use slot "+std::to_string(i->second));
        return i->second;
    }
    void finish(const std::vector<std::string> &active) const
    {
        for (const auto &entry:slots) {
            const auto &key=entry.first;
            if (key.find('*')!=std::string::npos || bound.count(entry.second)) continue;
            auto owner=key.substr(0,key.find('/'));
            if (std::find(active.begin(),active.end(),owner)!=active.end())
                throw std::runtime_error("Missing registered model "+key);
        }
    }
private:
    int first,highest;
    std::map<std::string,int> slots;
    std::set<int> numbers,bound;
    static void fail(const std::string &row) { throw std::runtime_error("Invalid or duplicate model slot: "+row); }
};
}
