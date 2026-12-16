#include "core.hpp"
#include "lexicon.hpp"
#include <algorithm>
#include <fstream>
#include <regex>
#include <sstream>
#include <cctype>
#include <set>
namespace lexi {
using S=std::string;
S lower(S s){for(auto& c:s)c=char(std::tolower((unsigned char)c));return s;}
static bool alpha(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z');}
static bool space(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
static S casing(const S& src,S dst){if(!src.empty()&&std::isupper((unsigned char)src[0])&&!dst.empty())dst[0]=char(std::toupper((unsigned char)dst[0]));return dst;}
std::vector<S> fields(const S& s,char delim){std::vector<S> v;std::istringstream in(s);S x;while(std::getline(in,x,delim))v.push_back(x);return v;}
static std::vector<S> lines(const std::filesystem::path& p){std::ifstream f(p);std::vector<S> v;S s;while(std::getline(f,s)){if(!s.empty()&&s.back()=='\r')s.pop_back();if(!s.empty()&&s[0]!='#'&&s[0]!=';')v.push_back(s);}return v;}
struct Token{size_t a,b;S s;};
using Range = std::pair<size_t,size_t>;
static std::vector<Range> protected_ranges(const S& body) {
    static const std::regex pattern(R"(https?://\S+|www\.\S+|\S+@\S+|\b\w*[_0-9]\w*\b|\{[0-9a-fA-F]{6,8}\})", std::regex::icase);
    std::vector<Range> ranges;
    for(std::sregex_iterator i(body.begin(),body.end(),pattern),end;i!=end;++i)
        ranges.emplace_back(size_t(i->position()),size_t(i->position()+i->length()));
    return ranges;
}
static bool hspace(const S& s,size_t a,size_t b) {
    return a < b && s.find_first_not_of(" \t",a) >= b;
}
static std::vector<Token> tokens(const S& s,size_t start=0) {
    static const std::regex rx("[A-Za-z]+(?:['-][A-Za-z]+)*");
    std::vector<Token> v;
    const S body=s.substr(start);
    const auto skip=protected_ranges(body);
    for(std::sregex_iterator i(body.begin(),body.end(),rx),end;i!=end;++i) {
        const size_t a=i->position(), b=a+i->length();
        if(std::any_of(skip.begin(),skip.end(),[&](auto p){return a<p.second&&b>p.first;}))continue;
        if((a>0&&(unsigned char)body[a-1]>=128)||(b<body.size()&&(unsigned char)body[b]>=128))continue;
        v.push_back({a+start,b+start,i->str()});
    }
    return v;
}
S apply(const S& s,const Edit& e,const S& v){if(e.start>e.end||e.end>s.size())return s;return s.substr(0,e.start)+v+s.substr(e.end);}
bool Engine::load(const std::filesystem::path& dir){root=dir;for(auto& x:lines(dir/"words.txt"))words.insert(lower(x));for(auto& x:lines(dir/"frequency.txt")){std::istringstream in(x);S w;int n;if(in>>w>>n){freq[w]=n;words.insert(w);}}for(auto file:{"custom_words.txt","user_dictionary.txt"})for(auto& x:lines(dir/file))custom.insert(lower(x));for(auto& x:lines(dir/"corrections.tsv")){auto f=fields(x);if(f.size()==3)fixes[f[0]]={f[1],f[2]=="1"};}for(auto& x:lines(dir/"synonyms.tsv")){auto f=fields(x);if(f.size()>1)syn[f[0]]={f.begin()+1,f.end()};}contextualSyn.clear();for(const auto& x:lines(dir/"contextual_synonyms.tsv")){auto f=fields(x);if(f.size()>3&&(f[1]=="left"||f[1]=="right")&&!f[0].empty()&&!f[2].empty())contextualSyn[lower(f[0])].push_back({f[1]=="left",lower(f[2]),{f.begin()+3,f.end()}});}for(auto& x:lines(dir/"phrases.txt")){phrases.push_back(lower(x));auto f=fields(lower(x),' ');for(size_t i=1;i<f.size();++i)if(!f[i].empty())next[f[i-1]].push_back(f[i]);}for(auto& x:lines(dir/"rewrite.tsv")){auto f=fields(x);if(f.size()==3)rules[f[0]].push_back({f[1],f[2]});}for(auto& x:lines(dir/"commands.tsv")){auto f=fields(x);if(f.size()==2)commands[lower(f[0])]=f[1]=="1"?1:0;}for(auto& x:lines(dir/"learned.tsv")){auto f=fields(x);if(f.size()==2)try{learned[f[0]]=std::clamp(std::stoi(f[1]),0,100000);}catch(...){} }for(auto& x:lines(dir/"learned_pairs.tsv")){auto f=fields(x);if(f.size()==2)try{learnedPairs[f[0]]=std::clamp(std::stoi(f[1]),0,100000);}catch(...){} }sorted.assign(words.begin(),words.end());std::sort(sorted.begin(),sorted.end());lexicon=std::make_shared<Lexicon>();lexicon->load(dir,freq);return !words.empty();}
void Engine::load_server_commands(const std::filesystem::path& file){for(auto& x:lines(file)){auto f=fields(x);if(f.size()==2&&!f[0].empty()&&f[0][0]=='/'&&(f[1]=="0"||f[1]=="1"))commands[lower(f[0])]=f[1]=="1"?1:0;}}
Split Engine::split(const S& s) const{size_t a=s.find_first_not_of(" \t");if(a==S::npos||s[a]!='/')return {"",s,true};size_t b=s.find_first_of(" \t",a);if(b==S::npos)return {s,"",false};auto it=commands.find(lower(s.substr(a,b-a)));if(it==commands.end())return {s,"",false};size_t p=s.find_first_not_of(" \t",b);if(p==S::npos)return {s,"",true};if(it->second){auto e=s.find_first_of(" \t",p);if(e==S::npos)return {s,"",false};p=s.find_first_not_of(" \t",e);if(p==S::npos)return {s,"",true};}return {s.substr(0,p),s.substr(p),true};}
bool Engine::known(const S& w) const{auto l=lower(w);if(custom.count(l))return true;if(w.size()>1&&std::none_of(w.begin(),w.end(),[](char c){return c>='a'&&c<='z';}))return true;auto f=fixes.find(l);if(f!=fixes.end()&&f->second.second)return false;if(words.count(l)||(lexicon&&lexicon->spell(w)))return true;if(l.size()>2&&l.substr(l.size()-2)=="'s"&&words.count(l.substr(0,l.size()-2)))return true;static const std::unordered_set<S> contractions={"i'm","i've","i'll","i'd","you're","you've","you'll","you'd","he's","she's","it's","we're","they're","that's","there's","what's","can't","won't","don't","doesn't","didn't","isn't","aren't","wasn't","weren't","haven't","hasn't","hadn't","couldn't","wouldn't","shouldn't","mustn't","let's","who's","ain't"};if(contractions.count(l))return true;if(l.find('-')!=S::npos){for(auto& part:fields(l,'-'))if(!words.count(part))return false;return true;}return false;}
std::vector<S> Engine::correction(const S& w) const{S l=lower(w);auto it=fixes.find(l);if(it!=fixes.end())return {casing(w,it->second.first)};if(l.size()>25||!std::all_of(l.begin(),l.end(),alpha))return {};std::unordered_set<S> cand;auto add=[&](S a){if(a!=l&&words.count(a))cand.insert(std::move(a));};for(size_t i=0;i<=l.size();++i){if(i<l.size()){add(l.substr(0,i)+l.substr(i+1));if(i+1<l.size()){auto a=l;std::swap(a[i],a[i+1]);add(a);}}for(char c='a';c<='z';++c){add(l.substr(0,i)+c+l.substr(i));if(i<l.size()){auto a=l;a[i]=c;add(a);}}}std::vector<S> v(cand.begin(),cand.end());auto score=[&](const S& a){auto i=freq.find(a);auto j=learned.find(a);return (i==freq.end()?0:i->second)+(j==learned.end()?0:20*j->second);};std::sort(v.begin(),v.end(),[&](auto& a,auto& b){return score(a)==score(b)?a<b:score(a)>score(b);});if(lexicon&&v.size()<6){for(auto& x:lexicon->suggest(l))if(std::find(v.begin(),v.end(),x)==v.end())v.push_back(x);}if(v.size()>6)v.resize(6);for(auto& a:v)a=casing(w,a);return v;}
std::vector<Edit> Engine::issues(const S& s,bool grammar) const{auto p=split(s);std::vector<Edit> out;if(!p.editable)return out;auto ts=tokens(s,p.prefix.size());for(size_t i=0;i<ts.size();++i){auto& t=ts[i];if(!known(t.s))out.push_back({t.a,t.b,t.s,correction(t.s),"spelling"});else if(grammar&&t.s=="i")out.push_back({t.a,t.b,t.s,{"I"},"grammar"});if(grammar&&i&&s.substr(ts[i-1].b,t.a-ts[i-1].b)==" "){auto prev=lower(ts[i-1].s),word=lower(t.s);S fix;bool singular=prev=="he"||prev=="she"||prev=="it",plural=prev=="we"||prev=="they"||prev=="you";if(singular&&word=="don't")fix="doesn't";else if(singular&&word=="are")fix="is";else if(singular&&word=="have")fix="has";else if(singular&&word=="do")fix="does";else if(plural&&word=="is")fix="are";else if(plural&&word=="doesn't")fix="don't";else if(prev=="i"&&word=="are")fix="am";if(!fix.empty())out.push_back({t.a,t.b,t.s,{casing(t.s,fix)},"grammar","Subject and verb may not agree."});}if(grammar&&i&&lower(t.s)==lower(ts[i-1].s)&&s.substr(ts[i-1].b,t.a-ts[i-1].b)==" ")out.push_back({ts[i-1].b,t.b,s.substr(ts[i-1].b,t.b-ts[i-1].b),{""},"style"});}return out;}
std::vector<Edit> Engine::synonyms(const S& s,size_t cur) const {
    const auto p=split(s);
    std::vector<Edit> out;
    if(!p.editable||cur<p.prefix.size()||cur>s.size())return out;
    const auto ts=tokens(s,p.prefix.size());
    for(size_t i=0;i<ts.size();++i) {
        const auto& first=ts[i];
        for(size_t j=i;j<std::min(i+3,ts.size());++j) {
            if(j>i&&!hspace(s,ts[j-1].b,ts[j].a))break;
            if(cur<first.a||cur>ts[j].b)continue;
            const auto w=s.substr(first.a,ts[j].b-first.a), key=lower(w);
            const auto contexts=contextualSyn.find(key);
            std::vector<S> v;
            S why;
            auto append=[&](const S& x) {
                if(!x.empty()&&lower(x)!=key&&v.size()<12&&std::find(v.begin(),v.end(),x)==v.end())v.push_back(x);
            };
            if(contexts!=contextualSyn.end())for(const auto& rule:contexts->second) {
                const bool match=rule.left
                    ? i>0&&hspace(s,ts[i-1].b,first.a)&&lower(ts[i-1].s)==rule.neighbor
                    : j+1<ts.size()&&hspace(s,ts[j].b,ts[j+1].a)&&lower(ts[j+1].s)==rule.neighbor;
                if(match) {
                    for(const auto& x:rule.choices)append(x);
                    if(!v.empty()&&why.empty())why="Suggested for this use with "+rule.neighbor+".";
                }
            }
            if(v.empty()) {
                if(const auto it=syn.find(key);it!=syn.end())for(const auto& x:it->second)append(x);
                if(lexicon)for(const auto& x:lexicon->synonyms(w))append(x);
            }
            if(v.empty())continue;
            const bool caps=std::any_of(w.begin(),w.end(),alpha)&&std::none_of(w.begin(),w.end(),[](char c){return c>='a'&&c<='z';});
            for(auto& x:v) {
                if(caps)for(char& c:x)c=char(std::toupper((unsigned char)c));
                else x=casing(w,x);
            }
            out.push_back({first.a,ts[j].b,w,v,"synonym",why});
        }
    }
    return out;
}
Edit Engine::predict(const S& s,size_t cur) const{cur=std::min(cur,s.size());Edit e{cur,cur,"",{},"prediction"};if(cur==0)return e;size_t a=cur;while(a&&alpha(s[a-1]))--a;size_t b=cur;while(b<s.size()&&alpha(s[b]))++b;auto p=split(s);if(s[0]=='/'&&cur==s.size()&&s.find_first_of(" \t")==S::npos){e.start=0;e.end=s.size();e.word=s;for(auto& x:commands)if(x.first.rfind(lower(s),0)==0&&x.first!=s)e.choices.push_back(x.first);std::sort(e.choices.begin(),e.choices.end());return e;}if(!p.editable||a<p.prefix.size()||b!=cur)return e;const auto bodyOffset=p.prefix.size();for(const auto& r:protected_ranges(p.body))if(a-bodyOffset<r.second&&cur-bodyOffset>=r.first)return e;if(a>0&&!space(s[a-1])&&s[a-1]!='.'&&s[a-1]!=','&&s[a-1]!='!'&&s[a-1]!='?')return e;S pre=lower(s.substr(a,cur-a));e.start=a;e.end=b;e.word=s.substr(a,cur-a);auto ts=tokens(s.substr(0,a),p.prefix.size());auto append=[&](const S& v){if(v!=pre&&v.rfind(pre,0)==0&&std::find(e.choices.begin(),e.choices.end(),v)==e.choices.end())e.choices.push_back(v);};if(!ts.empty()&&hspace(s,ts.back().b,a)){
 auto previous=lower(ts.back().s);std::vector<std::pair<int,S>> learnedNext;
 for(auto& v:learnedPairs)if(v.first.rfind(previous+" ",0)==0)learnedNext.push_back({v.second,v.first.substr(previous.size()+1)});
 std::sort(learnedNext.begin(),learnedNext.end(),[](auto& x,auto& y){return x.first==y.first?x.second<y.second:x.first>y.first;});
 for(auto& v:learnedNext)append(v.second);
 // Match up to three preceding words against curated phrases, longest context first.
 for(size_t count=std::min<size_t>(3,ts.size());count>0;--count){auto context=lower(s.substr(ts[ts.size()-count].a,a-ts[ts.size()-count].a));if(context.empty()||context.back()!=' ')continue;for(auto& phrase:phrases)if(phrase.rfind(context,0)==0)append(phrase.substr(context.size()));}
 auto it=next.find(lower(ts.back().s));if(it!=next.end())for(auto& v:it->second)append(v);}if(pre.size()>=2){std::vector<S> cand;for(auto it=std::lower_bound(sorted.begin(),sorted.end(),pre);it!=sorted.end()&&it->rfind(pre,0)==0;++it)if(freq.count(*it)||learned.count(*it))cand.push_back(*it);auto score=[&](const S& v){auto f=freq.find(v);auto l=learned.find(v);return (f==freq.end()?0:f->second)+(l==learned.end()?0:20*l->second);};std::sort(cand.begin(),cand.end(),[&](auto& x,auto& y){return score(x)==score(y)?x<y:score(x)>score(y);});for(auto& x:cand){append(x);if(e.choices.size()>=6)break;}}if(e.choices.size()>6)e.choices.resize(6);for(auto& x:e.choices)x=casing(e.word,x);return e;}
S Engine::autocorrect(const S& s,bool all) const{auto p=split(s);if(!p.editable)return s;S out=s;auto ts=tokens(s,p.prefix.size());for(auto i=ts.rbegin();i!=ts.rend();++i){auto f=fixes.find(lower(i->s));if(f!=fixes.end()&&f->second.second&&!custom.count(lower(i->s))&&(all||(i->b<s.size()&&(space(s[i->b])||S(".,!?;:").find(s[i->b])!=S::npos))))out.replace(i->a,i->b-i->a,casing(i->s,f->second.first));}return out;}
// "Around" may introduce an object (e.g. "the corner"). Only expand
// these phrasal verbs at the end of the draft, with optional punctuation.
static bool ends_standalone_action(const S& text,size_t end) {
    while(end<text.size()&&space(text[end]))++end;
    if(end<text.size()&&S(".!?").find(text[end])!=S::npos)++end;
    while(end<text.size()&&space(text[end]))++end;
    return end==text.size();
}
S Engine::rewrite(const S& s,const S& mode) const {
    auto p=split(s);
    if(!p.editable)return s;
    S out=autocorrect(s,true);
    p=split(out);
    auto ts=tokens(out,p.prefix.size());
    for(auto i=ts.rbegin();i!=ts.rend();++i)if(i->s=="i")out.replace(i->a,1,"I");
    auto it=rules.find(mode);
    if(it!=rules.end())for(const auto& rule:it->second) {
        auto t=tokens(out,p.prefix.size());
        auto n=fields(rule.first,' ').size();
        const bool needs_end=rule.first=="looks around"||rule.first=="turns around";
        for(int i=int(t.size())-int(n);i>=0;--i) {
            size_t a=t[i].a,b=t[i+n-1].b;
            if(needs_end&&!ends_standalone_action(out,b))continue;
            const S original=out.substr(a,b-a);
            if(lower(original)==rule.first)out.replace(a,b-a,casing(original,rule.second));
        }
    }
    return out;
}
void Engine::add_word(S s){s=lower(s);if(s.empty()||s.find_first_of("\r\n\t")!=S::npos)return;if(custom.insert(s).second){std::ofstream f(root/"user_dictionary.txt",std::ios::app);f<<s<<'\n';}}
void Engine::learn(const S& s){auto p=split(s);if(!p.editable)return;auto ts=tokens(s,p.prefix.size());for(size_t i=0;i<ts.size();++i){auto& t=ts[i];if(known(t.s))learned[lower(t.s)]=std::min(100000,learned[lower(t.s)]+1);if(i&&known(t.s)&&known(ts[i-1].s)&&s.substr(ts[i-1].b,t.a-ts[i-1].b)==" "){auto k=lower(ts[i-1].s+" "+t.s);if(learnedPairs.count(k)||learnedPairs.size()<20000)learnedPairs[k]=std::min(100000,learnedPairs[k]+1);}}std::ofstream pairFile(root/"learned_pairs.tsv",std::ios::trunc);for(auto& x:learnedPairs)pairFile<<x.first<<'\t'<<x.second<<'\n';std::ofstream f(root/"learned.tsv",std::ios::trunc);for(auto& x:learned)f<<x.first<<'\t'<<x.second<<'\n';}
Message parse_message(S s){Message m{s,"",s,"IC"};static const std::regex stamp(R"(^\[([0-9]{2}:[0-9]{2}:[0-9]{2})\]\s*)");std::smatch a;if(std::regex_search(s,a,stamp)){m.stamp=a[1];m.text=s.substr(a.length());}auto l=lower(m.text);if(l.find("pm from ")!=S::npos||l.find("pm to ")!=S::npos||l.find("private message")!=S::npos)m.channel="PM";else if(l.find("((")!=S::npos||l.find("[ooc]")!=S::npos)m.channel="OOC";else if(l.find("[sapd]")!=S::npos||l.find("[fbi]")!=S::npos||l.find("[radio]")!=S::npos||l.find("[faction]")!=S::npos||l.find("[ems]")!=S::npos)m.channel="Faction";else if(l.rfind("[system]",0)==0||l.rfind("server:",0)==0||l.rfind("[info]",0)==0)m.channel="System";return m;}
std::vector<S> split_lines(const S& s,size_t limit,const S& prefix){std::vector<S> v;if(limit<=prefix.size())return v;size_t max=limit-prefix.size(),a=0;while(a<s.size()){while(a<s.size()&&space(s[a]))++a;if(a==s.size())break;size_t b=std::min(a+max,s.size());auto nl=s.find_first_of("\r\n",a);if(nl!=S::npos&&nl<b)b=nl;if(b<s.size()&&!space(s[b])){size_t q=b;while(q>a&&!space(s[q-1]))--q;if(q>a)b=q;else{while(b>a&&((unsigned char)s[b]&0xc0)==0x80)--b;if(b==a)return {};}}S part=s.substr(a,b-a);while(!part.empty()&&space(part.back()))part.pop_back();if(!part.empty())v.push_back(prefix+part);a=b;}return v;}
}
