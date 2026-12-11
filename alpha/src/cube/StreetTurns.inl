// 2.2.223 (the player: talking to NPCs "they keep changing the subject mid sentence ... The conversation doesn't
// flow naturally"): a line is said in pages of whole sentences. It used to break at any comma past 32
// letters and before every "but", "then", "when" or "because", so one thought came apart across pages
// (and an overheard line stopped at its first comma). Short sentences share a page; a sentence too long
// for the bubble is carried onto the next page by the bubble itself (SpeechWidget::draw). An overheard
// line is its first sentence, whole.
// Languages: the catalog holds a line whole, so it is put into the player's language before it is cut
// into pages (a page alone is not a key). The translated pages are cut into words where the language
// breaks lines (Chinese and Japanese between letters), already marked, and are not looked up again.
static std::vector<Dialog> translatedTurns(const std::wstring &said,bool deliberate) {
    namespace lang=plasma::lang;
    std::vector<Dialog> turns;
    std::vector<std::wstring> sentences;
    std::wstring sentence;
    auto closes=[](wchar_t c){return c==L'"'||c==L'\''||c==L')'||c==L'\x201D'||c==L'\x2019'||c==L'\xBB'||c==L'\x300D'||c==L'\x300F'||c==L'\xFF09';};
    auto ends=[](wchar_t c){return c==L'.'||c==L'?'||c==L'!'||c==L'\x3002'||c==L'\xFF01'||c==L'\xFF1F'||c==L'\x2026';};
    for(size_t i=0;i<said.size();++i) {
        const wchar_t c=said[i];
        if(sentence.empty() && (c==L' '||c==L'\n'))continue;
        sentence+=c==L'\n'?L' ':c;
        if(!ends(c))continue;
        while(i+1<said.size() && (closes(said[i+1])||ends(said[i+1])))sentence+=said[++i];
        if(i+1<said.size() && said[i+1]!=L' ' && said[i+1]!=L'\n' && !lang::breakable(c,said[i+1]))continue;
        sentences.push_back(sentence);sentence.clear();
    }
    while(!sentence.empty() && sentence.back()==L' ')sentence.pop_back();
    if(!sentence.empty())sentences.push_back(sentence);
    if(!deliberate && sentences.size()>1)sentences.resize(1);
    const bool tight=lang::unspaced(said);
    const size_t most=tight?44:96;
    std::wstring page;
    auto finish=[&] {
        if(page.empty())return;
        turns.emplace_back();
        Dialog &d=turns.back();
        std::wistringstream stream(page);
        for(std::wstring word;stream>>word;) {
            size_t from=0;
            for(size_t i=1;i<=word.size();++i) {
                if(i<word.size() && !lang::breakable(word[i-1],word[i]))continue;
                Dialog::Phrase phrase(lang::marked(word.substr(from,i-from)),{1.f,1.f,1.f,1.f});
                phrase.glued=from>0;
                d.phrases.push_back(phrase);
                from=i;
            }
        }
        d.spoken=true;
        page.clear();
    };
    for(const auto &s:sentences) {
        if(!page.empty() && page.size()+1+s.size()>most)finish();
        // A full-width stop (。！？) needs no space after it; every other sentence end has one.
        if(!page.empty() && !(page.back()==L'\x3002'||page.back()==L'\xFF01'||page.back()==L'\xFF1F'))page+=L' ';
        page+=s;
    }
    finish();
    return turns;
}
static std::vector<Dialog> streetTurns(const std::wstring &words,bool deliberate) {
    if(plasma::lang::active()) {
        const std::wstring said=plasma::lang::plain(words);
        if(said!=words)return translatedTurns(said,deliberate);
    }
    std::vector<Dialog> turns;
    std::vector<std::wstring> sentences;
    std::wstring sentence;
    std::wistringstream stream(words);
    for(std::wstring word;stream>>word;) {
        if(!sentence.empty())sentence+=L' ';
        sentence+=word;
        wchar_t end=word.back();
        if((end==L'"' || end==L'\'' || end==L')') && word.size()>1)end=word[word.size()-2];
        if(end==L'.' || end==L'?' || end==L'!') {sentences.push_back(sentence);sentence.clear();}
    }
    if(!sentence.empty())sentences.push_back(sentence);
    if(!deliberate && sentences.size()>1)sentences.resize(1);
    std::wstring page;
    auto finish=[&] {
        if(!page.empty()) {
            turns.emplace_back();
            turns.back().write(page,{1.f,1.f,1.f,1.f});
            page.clear();
        }
    };
    for(const auto &s:sentences) {
        if(!page.empty() && page.size()+1+s.size()>96)finish();
        if(!page.empty())page+=L' ';
        page+=s;
    }
    finish();
    return turns;
}
