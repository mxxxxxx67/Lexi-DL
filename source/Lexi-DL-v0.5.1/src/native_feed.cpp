#include "native_feed.hpp"
#include <algorithm>
namespace lexi {
bool NativeLine::operator==(const NativeLine& b)const{return time==b.time&&prefix==b.prefix&&text==b.text&&type==b.type&&text_color==b.text_color&&prefix_color==b.prefix_color;}
std::vector<NativeLine> NativeFeed::update(std::vector<NativeLine> s){
 size_t overlap=std::min(s.size(),previous.size());
 while(overlap&&!std::equal(previous.end()-overlap,previous.end(),s.begin()))--overlap;
 std::vector<NativeLine> out(s.begin()+overlap,s.end());previous=std::move(s);return out;
}
bool native_payload_ok(const std::string& s){return !s.empty()&&s.size()<=128&&s.find_first_not_of(" \t")!=std::string::npos&&std::none_of(s.begin(),s.end(),[](unsigned char c){return c<32||c==127;});}
}
