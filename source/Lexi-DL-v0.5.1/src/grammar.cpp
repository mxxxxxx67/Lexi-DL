#include "grammar.hpp"
#include "json.hpp"
#include <algorithm>
#include <regex>
#include <limits>
namespace lexi {
using S=std::string;
using json::J;
static const J& get(const J& j,const S& key){static const J empty;auto i=j.o.find(key);return i==j.o.end()?empty:i->second;}
// UTF-16 boundary map. A low surrogate has no valid UTF-8 boundary.
static std::vector<size_t> boundaries(const S& s){std::vector<size_t> b{0};for(size_t i=0;i<s.size();){unsigned char c=s[i];size_t n=c<128?1:(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:0;if(!n||i+n>s.size())throw std::runtime_error("Invalid UTF-8");for(size_t j=1;j<n;++j)if((static_cast<unsigned char>(s[i+j])&0xc0)!=0x80)throw std::runtime_error("Invalid UTF-8");if(n==4)b.push_back(S::npos);i+=n;b.push_back(i);}return b;}
static std::vector<std::pair<size_t,size_t>> protected_ranges(const S& s){static const std::regex r(R"(https?://\S+|www\.\S+|\S+@\S+|\b\w*[_0-9]\w*\b|\{[0-9a-fA-F]{6,8}\})",std::regex::icase);std::vector<std::pair<size_t,size_t>> v;for(std::sregex_iterator i(s.begin(),s.end(),r),e;i!=e;++i)v.push_back({size_t(i->position()),size_t(i->position()+i->length())});return v;}
S grammar_body(const Engine& e,const S& draft){auto p=e.split(draft);return p.editable?p.body:S{};}
static size_t number(const J& j){if(j.s.empty()||j.s.size()>9||j.s.find_first_not_of("0123456789")!=S::npos)return S::npos;return std::stoul(j.s);}
std::vector<Edit> parse_grammar(const Engine& e,const S& draft,const S& response){auto p=e.split(draft);if(!p.editable||p.body.empty())return {};auto b=boundaries(p.body);auto protectedRanges=protected_ranges(p.body);json::Parser parser{response};auto j=parser.val();parser.ws();if(parser.i!=response.size()||!j.o.count("matches"))throw std::runtime_error("Invalid LanguageTool response");std::vector<Edit> out;for(const auto& m:get(j,"matches").a){auto start=number(get(m,"offset")),len=number(get(m,"length"));if(start>=b.size()||len==S::npos||len>b.size()-1-start||b[start]==S::npos||b[start+len]==S::npos)continue;auto a=b[start],z=b[start+len];if(std::any_of(protectedRanges.begin(),protectedRanges.end(),[&](auto r){return a==z?a>=r.first&&a<=r.second:a<r.second&&z>r.first;}))continue;const auto& rule=get(m,"rule");auto type=lower(get(rule,"issueType").s),id=get(rule,"id").s; // Local dictionary owns spelling and custom words; RP commands omit sentence punctuation/capitalization.
 if(type=="misspelling"||type=="typographical"&&id.find("SPELL")!=S::npos)continue;
 if(!p.prefix.empty()&&(id=="UPPERCASE_SENTENCE_START"||id=="PUNCTUATION_PARAGRAPH_END"))continue;
 S kind=type=="style"||type=="redundancy"||type=="register"?"style":"grammar";Edit edit{a+p.prefix.size(),z+p.prefix.size(),p.body.substr(a,z-a),{},kind,get(m,"message").s};for(const auto& r:get(m,"replacements").a){auto value=get(r,"value");if(r.o.count("value")&&value.s.size()<=512&&value.s.find_first_of("\r\n")==S::npos&&value.s!=edit.word)edit.choices.push_back(value.s);if(edit.choices.size()>=8)break;}out.push_back(std::move(edit));if(out.size()>=150)break;}return out;}
std::vector<Edit> merge_grammar(std::vector<Edit> local,const std::vector<Edit>& extra){for(const auto& e:extra){local.erase(std::remove_if(local.begin(),local.end(),[&](const Edit& a){return a.kind!="spelling"&&a.start==e.start&&a.end==e.end;}),local.end());local.push_back(e);}std::stable_sort(local.begin(),local.end(),[](const Edit& a,const Edit& b){return a.start<b.start;});return local;}
S ghost_suffix(const S& draft,const Edit& p,size_t cursor,size_t choice){if(choice>=p.choices.size()||p.start>p.end||p.end!=cursor||cursor>draft.size())return {};auto typed=draft.substr(p.start,p.end-p.start);auto v=p.choices[choice];if(v.size()<=typed.size()||v.compare(0,typed.size(),typed)!=0)return {};return v.substr(typed.size());}
S partial_completion(const S& s){auto a=s.find_first_not_of(' ');if(a==S::npos)return s;auto b=s.find(' ',a);return s.substr(0,b);}
}
