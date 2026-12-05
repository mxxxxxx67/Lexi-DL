#include "lexicon.hpp"
#include "core.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <set>
#include <unordered_set>
#include <mutex>
#ifdef LEXI_HUNSPELL
// Public Hunspell C API; no C++ ABI or third-party headers needed.
extern "C" {struct Hunhandle;Hunhandle* Hunspell_create(const char*,const char*);void Hunspell_destroy(Hunhandle*);int Hunspell_spell(Hunhandle*,const char*);int Hunspell_suggest(Hunhandle*,char***,const char*);void Hunspell_free_list(Hunhandle*,char***,int);}
#endif
namespace lexi {using S=std::string;
static std::set<S> deletes(const S& s){std::set<S> a{s};for(size_t i=0;i<s.size();++i){auto x=s.substr(0,i)+s.substr(i+1);a.insert(x);for(size_t j=0;j<x.size();++j)a.insert(x.substr(0,j)+x.substr(j+1));}return a;}
static unsigned distance(const S& a,const S& b){std::vector<std::vector<unsigned>> d(a.size()+1,std::vector<unsigned>(b.size()+1));for(size_t i=0;i<=a.size();++i)d[i][0]=unsigned(i);for(size_t j=0;j<=b.size();++j)d[0][j]=unsigned(j);for(size_t i=1;i<=a.size();++i)for(size_t j=1;j<=b.size();++j){d[i][j]=std::min({d[i-1][j]+1,d[i][j-1]+1,d[i-1][j-1]+unsigned(a[i-1]!=b[j-1])});if(i>1&&j>1&&a[i-1]==b[j-2]&&a[i-2]==b[j-1])d[i][j]=std::min(d[i][j],d[i-2][j-2]+1);}return d.back().back();}
struct Lexicon::Impl{std::unordered_map<S,std::vector<unsigned>> index;std::vector<std::pair<S,int>> ranked;std::unordered_map<S,std::vector<S>> synonyms;mutable std::mutex mutex;
#ifdef LEXI_HUNSPELL
 Hunhandle* hun=nullptr;~Impl(){if(hun)Hunspell_destroy(hun);}
#endif
};
Lexicon::Lexicon():p(new Impl){} Lexicon::~Lexicon()=default;
void Lexicon::load(const std::filesystem::path& dir,const std::unordered_map<S,int>& frequency){p->ranked.assign(frequency.begin(),frequency.end());std::sort(p->ranked.begin(),p->ranked.end(),[](auto&a,auto&b){return a.second==b.second?a.first<b.first:a.second>b.second;});if(p->ranked.size()>25000)p->ranked.resize(25000);for(unsigned i=0;i<p->ranked.size();++i){auto& w=p->ranked[i].first;if(w.size()<3||w.size()>24)continue;for(auto& d:deletes(w.substr(0,7)))p->index[d].push_back(i);}
#ifdef LEXI_HUNSPELL
 auto aff=dir/"en_US.aff",dic=dir/"en_US.dic";if(std::filesystem::exists(aff)&&std::filesystem::exists(dic))p->hun=Hunspell_create(aff.u8string().c_str(),dic.u8string().c_str());
#endif
 // Princeton WordNet data files contain a hexadecimal word count and (word,lex_id) pairs per synset.
 for(auto file:{"data.noun","data.verb","data.adj","data.adv"}){std::ifstream in(dir/"wordnet"/file);S line;while(std::getline(in,line)){if(line.empty()||line[0]<'0'||line[0]>'9')continue;std::istringstream row(line);S off,lex,pos,count;if(!(row>>off>>lex>>pos>>count))continue;unsigned n;try{n=std::stoul(count,nullptr,16);}catch(...){continue;}if(!n||n>100)continue;std::vector<S> terms;for(unsigned i=0;i<n;++i){S word,id;if(!(row>>word>>id))break;std::replace(word.begin(),word.end(),'_',' ');terms.push_back(lower(word));}for(auto& w:terms){auto& syn=p->synonyms[w];for(auto& other:terms)if(w!=other&&syn.size()<32&&std::find(syn.begin(),syn.end(),other)==syn.end())syn.push_back(other);}}}}
bool Lexicon::hunspell_ready() const {
#ifdef LEXI_HUNSPELL
 return p->hun!=nullptr;
#else
 return false;
#endif
}
bool Lexicon::wordnet_ready()const{return !p->synonyms.empty();}
bool Lexicon::spell(const S& s)const{
#ifdef LEXI_HUNSPELL
 if(p->hun){std::lock_guard<std::mutex> lock(p->mutex);return Hunspell_spell(p->hun,s.c_str())!=0;}
#endif
 return false;}
std::vector<S> Lexicon::suggest(const S& input)const{auto w=lower(input);std::vector<S> out;if(w.size()>24||w.size()<2)return out;std::unordered_set<unsigned> candidates;for(auto& d:deletes(w.substr(0,7))){auto it=p->index.find(d);if(it!=p->index.end())for(auto i:it->second)candidates.insert(i);}std::vector<std::pair<unsigned,unsigned>> ranked;for(auto i:candidates){auto& term=p->ranked[i].first;if(term==w||term.size()>w.size()+2||w.size()>term.size()+2)continue;auto n=distance(term,w);if(n<=2)ranked.push_back({n,i});}std::sort(ranked.begin(),ranked.end());for(auto& v:ranked){out.push_back(p->ranked[v.second].first);if(out.size()==8)break;}
#ifdef LEXI_HUNSPELL
 if(p->hun){std::lock_guard<std::mutex> lock(p->mutex);char** list=nullptr;int n=Hunspell_suggest(p->hun,&list,w.c_str());for(int i=0;i<n&&i<8;++i)if(std::find(out.begin(),out.end(),list[i])==out.end())out.push_back(list[i]);if(n>0)Hunspell_free_list(p->hun,&list,n);}
#endif
 return out;}
std::vector<S> Lexicon::synonyms(const S& w)const{auto it=p->synonyms.find(lower(w));return it==p->synonyms.end()?std::vector<S>{}:it->second;}
}
