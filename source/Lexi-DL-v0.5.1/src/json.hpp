#pragma once
#include <string>
#include <map>
#include <vector>
#include <stdexcept>
namespace lexi::json { using S=std::string;
static void utf8(S& s,unsigned x){if(x<=0x7f)s+=char(x);else if(x<=0x7ff){s+=char(0xc0|(x>>6));s+=char(0x80|(x&63));}else if(x<=0xffff){s+=char(0xe0|(x>>12));s+=char(0x80|((x>>6)&63));s+=char(0x80|(x&63));}else{s+=char(0xf0|(x>>18));s+=char(0x80|((x>>12)&63));s+=char(0x80|((x>>6)&63));s+=char(0x80|(x&63));}}
struct J{S s;std::map<S,J> o;std::vector<J> a;};
struct Parser{const S& s;size_t i=0;void ws(){while(i<s.size()&&(s[i]==' '||s[i]=='\n'||s[i]=='\r'||s[i]=='\t'))++i;}char get(){if(i==s.size())throw std::runtime_error("Invalid JSON");return s[i++];}unsigned hex(){unsigned v=0;for(int j=0;j<4;++j){char c=get();int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(d<0)throw std::runtime_error("Invalid JSON escape");v=v*16+d;}return v;}S str(){if(get()!='"')throw std::runtime_error("Invalid JSON string");S o;for(;;){char c=get();if(c=='"')return o;if(c=='\\'){c=get();if(c=='u'){auto v=hex();if(v>=0xd800&&v<=0xdbff){if(get()!='\\'||get()!='u')throw std::runtime_error("Invalid surrogate");auto b=hex();if(b<0xdc00||b>0xdfff)throw std::runtime_error("Invalid surrogate");v=0x10000+((v-0xd800)<<10)+(b-0xdc00);}utf8(o,v);}else if(c=='n')o+='\n';else if(c=='r')o+='\r';else if(c=='t')o+='\t';else if(c=='b')o+='\b';else if(c=='f')o+='\f';else o+=c;}else o+=c;}}J val(int depth=0){if(depth>64)throw std::runtime_error("JSON too deep");ws();if(i==s.size())throw std::runtime_error("Invalid JSON");J j;char c=s[i];if(c=='"')j.s=str();else if(c=='{'||c=='['){++i;ws();char close=c=='{'?'}':']';if(i<s.size()&&s[i]==close){++i;return j;}for(;;){ws();if(c=='{'){auto k=str();ws();if(get()!=':')throw std::runtime_error("Invalid JSON");j.o.emplace(k,val(depth+1));}else j.a.push_back(val(depth+1));ws();char d=get();if(d==close)break;if(d!=',')throw std::runtime_error("Invalid JSON");}}else{size_t a=i;while(i<s.size()&&S(",]} \t\r\n").find(s[i])==S::npos)++i;if(i==a)throw std::runtime_error("Invalid JSON");j.s=s.substr(a,i-a);}return j;}};

}
