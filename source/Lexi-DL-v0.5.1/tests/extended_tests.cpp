#include "extended.hpp"
#include <iostream>
#include <stdexcept>
using namespace lexi;
int main(int argc,char** argv){int n=0;auto t=[&](bool ok,const char* s){if(!ok)throw std::runtime_error(s);++n;};try{Engine e;t(argc==2&&e.load(argv[1]),"load");t(detect_mode("/me walks")=="Descriptive RP","mode RP");t(detect_mode("/r hello")=="Radio","mode radio");
// Exercise the same Auto-mode detection + rewrite combination used in the native editor.
for (const std::string prefix : {"/r ", "/dep ", "  /DEPARTMENT\t"}) {
    const auto rewriteAuto = [&](const std::string& body) {
        const auto draft = prefix + body;
        return e.rewrite(draft, detect_mode(draft));
    };
    t(detect_mode(prefix + "A-12: Ready.") == "Radio", "radio alias selects Radio");
    const std::string status = "A-12: We're at the east gate right now. Headcount unconfirmed.";
    const std::string urgent = "A-12: Please check the east gate right now.";
    t(rewriteAuto(status) == prefix + status, "preserve present status and unknown count");
    t(rewriteAuto(urgent) == prefix + urgent, "preserve request urgency");
    t(rewriteAuto("A-12: Let me know when you reach the east gate.") ==
      prefix + "A-12: Advise me when you reach the east gate.",
      "apply Radio wording without changing routing or callsign");
}
// Explicit Professional mode must not replace a time-sensitive request with a status adverb.
const std::string professionalUrgent = "Please call me right now.";
const std::string professionalStatus = "I'm at the depot right now.";
const std::string exactPmPrefix = "/pm 42  ";
t(e.rewrite(professionalUrgent,"Professional")==professionalUrgent,"Professional preserves request urgency");
t(e.rewrite(professionalStatus,"Professional")==professionalStatus,"Professional preserves present status");
t(e.rewrite(exactPmPrefix+professionalUrgent,"Professional")==exactPmPrefix+professionalUrgent,"Professional preserves exact PM prefix and timing");
t(e.rewrite("Please look into this right now.","Professional")=="Please investigate this right now.","Professional still rewrites around a timing phrase");
t(detect_mode("/pm 42 hello")=="Casual","mode pm");t(smart_correct(e,"/pm 42 your welcome.",true)=="/pm 42 you're welcome.","context command");const std::string standalone="/pm 42  Your welcome! ";
const auto welcome=contextual_issues(e,standalone);
t(welcome.size()==1&&welcome[0].start==8&&welcome[0].end==20,"standalone reply edit only covers the idiom");
t(smart_correct(e,standalone,false)=="/pm 42  You're welcome! ","auto correction preserves exact PM prefix and punctuation");
for(const std::string good:{"/pm 42 I appreciate your welcome.","/pm 42 Your welcome message helped."}){
    t(contextual_issues(e,good).empty(),"no underline on valid possessive phrase");
    t(smart_correct(e,good,true)==good,"explicit correction preserves possessive phrase");
    t(smart_correct(e,good+" ",false)==good+" ","auto correction preserves possessive phrase after typing space");
}
t(smart_correct(e,"/unknown your welcome.",true)=="/unknown your welcome.","unknown protected");t(smart_correct(e,"your welcome",false)=="your welcome","not until boundary");t(smart_correct(e,"your welcome ",false)=="you're welcome ","completed correction");t(!contextual_issues(e,"/me I raise my hand").empty(),"RP check");t(expand_alias("/rr hello",{{"/rr","/r"}})=="/r hello","alias");t(expand_alias("/rr hello",{{"/rr","/r\n/o"}})=="/rr hello","bad alias");auto m=parse_message("[12:00:00] PM from Sarah (42): hi <script>");t(player_name(m)=="Sarah","name");t(player_id(m)=="42","id");t(export_html({m}).find("&lt;script&gt;")!=std::string::npos,"HTML escaped");t(export_json({m}).find("\"channel\":\"PM\"")!=std::string::npos,"JSON channel");t(matches_keywords("Dispatch ALPHA",{"alpha","beta"}),"keywords");Edit p{0,3,"hel",{"hello"},"prediction"};auto v=ghost_view("hel world",p,3,0);t(v.text=="hello world"&&v.start==3&&v.end==5,"midline view");t(draft_position(v,4)==3&&draft_position(v,7)==5,"ghost mapping");Archive a(":memory:");auto id=a.begin("A");a.append(id,m);a.append(id,parse_message("second"));t(a.sessions("B").empty(),"server scope");t(a.sessions("A").size()==1,"sessions");t(a.read(id).size()==2&&a.read(id)[0].raw==m.raw,"replay");t(a.read(id,1)[0].raw=="second","limit");Edit s{0,4,"walk",{},"synonym"};a.accept("A/one",s,"stroll");a.accept("A/one",s,"stride");a.accept("A/one",s,"stride");t(a.preferred("A/one",s)[0]=="stride","preferences");t(a.preferred("A/two",s).empty(),"character scope");a.learn("A/one","the officer carefully approaches the vehicle");t(a.predict("A/one","officer carefully","app")[0]=="approaches","trigram");t(a.predict("A/two","officer carefully","app").empty(),"isolated grams");std::cout<<n<<" extended checks passed\n";}catch(const std::exception& x){std::cerr<<"Failed after "<<n<<": "<<x.what()<<'\n';return 1;}}
