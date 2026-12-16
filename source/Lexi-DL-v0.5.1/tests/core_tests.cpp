#include "core.hpp"
#include <iostream>
#include <stdexcept>
#include <filesystem>
#include <algorithm>
using namespace lexi;
int main(int argc,char** argv){if(argc!=2)return 2;Engine e;int count=0;auto check=[&](bool b,const char* n){if(!b){std::cerr<<"FAIL "<<n<<'\n';throw std::runtime_error(n);}++count;std::cout<<"PASS "<<n<<'\n';};try{
check(e.load(argv[1]),"dictionary load");check(e.autocorrect("/me aproaches teh suspect ")=="/me approaches the suspect ","safe autocorrection");check(e.autocorrect("/me aproaches")=="/me aproaches","unfinished token");check(e.autocorrect("/pm 42 teh ")=="/pm 42 the ","recipient protection");check(e.autocorrect("/ban teh 42 ")=="/ban teh 42 ","unknown command protection");check(e.autocorrect("https://teh.com teh_id teh42 {FF00FF} teh ")=="https://teh.com teh_id teh42 {FF00FF} the ","URL identifier color protection");auto a=e.issues("/me aproaches the suspect");check(a.size()==1&&a[0].start==4&&a[0].choices[0]=="approaches","spelling offsets");check(e.issues("i know the the answer").size()>=2,"grammar and style");check(e.issues("/me approaches the suspect").empty(),"valid words");auto p=e.predict("/me approaches the veh",22);check(!p.choices.empty()&&std::find(p.choices.begin(),p.choices.end(),"vehicle")!=p.choices.end(),"word prediction");check(!e.predict("/ra",3).choices.empty(),"command prediction");check(!e.predict("the ",4).choices.empty(),"next word");check(e.predict("/ban teh",8).choices.empty(),"unknown command autocomplete protection");check(!e.synonyms("/me looks around",12).empty(),"phrase synonyms");auto context=e.synonyms("/pm 42 clear instructions",10);
check(!context.empty()&&context.front().choices.front()=="straightforward"&&apply("/pm 42 clear instructions",context.front(),context.front().choices.front())=="/pm 42 straightforward instructions","context synonym preserves PM recipient");
auto upper=e.synonyms("/me CLEAR debris",7);
check(!upper.empty()&&upper.front().choices.front()=="REMOVE","case and verb sense preserved");
auto punctuation=e.synonyms("clear, instructions",3);
check(!punctuation.empty()&&punctuation.front().choices.front()=="plain","context cannot cross punctuation");
check(e.synonyms("/pm clear",7).empty()&&e.synonyms("/ban clear instructions",7).empty(),"synonyms protect command arguments");
for(const std::string draft:{"visit https://example.veh","mail lex@example.veh","/me id_veh","/me {FF0000}","/pm 42 https://example.veh"})
    check(e.predict(draft,draft.size()).choices.empty(),"protected text has no ghost prediction");
check(e.predict("hello! ",8).choices.empty(),"prediction cannot cross sentence punctuation");
auto regular=e.predict("/pm 42 the veh",14);
check(std::find(regular.choices.begin(),regular.choices.end(),"vehicle")!=regular.choices.end(),"ghost after protected PM ID still works");
check(e.rewrite("/me turns around the corner.","Descriptive RP")=="/me turns around the corner.","RP turn keeps its object");
check(e.rewrite("/me looks around the room.","Descriptive RP")=="/me looks around the room.","RP look keeps its object");
check(e.rewrite("/me looks around the room.","C2 English")=="/me looks around the room.","C2 look keeps its object");
check(e.rewrite("/me turns around Building_2.","Descriptive RP")=="/me turns around Building_2.","RP turn keeps a protected object");
check(e.rewrite("/me walks toward the gate and turns around the corner.","Descriptive RP")=="/me approaches the gate and turns around the corner.","RP guarded phrase permits an unrelated edit");
check(e.rewrite("/me turns around. ","Descriptive RP")=="/me turns to face the opposite direction. ","Standalone turn keeps punctuation and spacing");
check(e.rewrite("/me looks around!","C2 English")=="/me surveys the area!","Standalone C2 look still rewrites");
check(e.rewrite("/me walks toward the suspect and looks around","Descriptive RP")=="/me approaches the suspect and surveys the area","RP rewrite");check(e.rewrite("/pm 42 in order to leave","Concise")=="/pm 42 to leave","rewrite recipient");check(e.rewrite("/ban in order to leave","Concise")=="/ban in order to leave","rewrite unknown command");check(parse_message("[12:00:00] [SAPD] radio").channel=="Faction","faction classification");check(parse_message("[12:00:00] PM from A: Hi").channel=="PM","PM classification");check(parse_message("[12:00:00] (( hi ))").stamp=="12:00:00","timestamp");auto parts=split_lines("one two three four five",12,"/me ");check(parts.size()>=2&&std::all_of(parts.begin(),parts.end(),[](auto& x){return x.size()<=12&&x.rfind("/me ",0)==0;}),"manual split");check(split_lines("ab\ncd",20).size()==2,"newline split");check(split_lines("abcdefghijk",4).size()==3,"long word split");check(apply("hello",{0,5,"hello",{},""},"hi")=="hi","replacement");check(apply("hello",{0,99,"",{},""},"hi")=="hello","invalid edit rejected");check(e.issues("/pm 42").empty(),"incomplete command");std::cout<<count<<" tests passed\n";}catch(...){return 1;} }
