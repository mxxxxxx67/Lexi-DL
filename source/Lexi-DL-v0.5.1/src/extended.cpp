#include "extended.hpp"
#include "grammar.hpp"
#include <sqlite3.h>
#include <regex>
#include <algorithm>
#include <sstream>
#include <stdexcept>
namespace lexi {
using S=std::string;
S detect_mode(const S& s) {
    const auto start = s.find_first_not_of(" \t");
    if (start == S::npos || s[start] != '/') return "Natural English";
    const auto end = s.find_first_of(" \t", start);
    const auto command = lower(s.substr(start, end == S::npos ? S::npos : end - start));
    if (command == "/me" || command == "/do" || command == "/ame" || command == "/ado")
        return "Descriptive RP";
    if (command == "/r" || command == "/radio" || command == "/d" ||
        command == "/dep" || command == "/department")
        return "Radio";
    if (command == "/b" || command == "/o" || command == "/pm") return "Casual";
    return "Natural English";
}
std::vector<Edit> contextual_issues(const Engine& engine,const S& s){auto p=engine.split(s);std::vector<Edit> out;if(!p.editable)return out;struct Rule{const char* pattern;const char* replacement;const char* kind;const char* explanation;};static const Rule rules[]={
 {R"(\bI could of\b)","I could have","grammar","Use have after a modal verb."},{R"(\bI should of\b)","I should have","grammar","Use have after a modal verb."},{R"(\bwould of been\b)","would have been","grammar","Use have after a modal verb."},{R"(\btheir is no\b)","there is no","grammar","Use existential there, not possessive their."},{R"(\btheir are no\b)","there are no","grammar","Use existential there, not possessive their."},{R"(\bin a very quick manner\b)","quickly","style","A concise alternative."},{R"(\bat this point in time\b)","now","style","A concise alternative."},{R"(\bfor all intensive purposes\b)","for all intents and purposes","grammar","Conventional idiom."},{R"(\breturn back\b)","return","style","Back may be redundant."}};
 static const std::regex protectedRx(R"(https?://\S+|www\.\S+|\S+@\S+|\b\w*[_0-9]\w*\b|\{[0-9A-Fa-f]{6,8}\})",std::regex::icase);std::vector<std::pair<size_t,size_t>> protectedRanges;for(std::sregex_iterator i(p.body.begin(),p.body.end(),protectedRx),end;i!=end;++i)protectedRanges.push_back({size_t(i->position()),size_t(i->position()+i->length())});auto add=[&](size_t a,size_t b,std::vector<S> c,S k,S why){for(auto range:protectedRanges)if(a<range.second&&b>range.first)return;out.push_back({a+p.prefix.size(),b+p.prefix.size(),p.body.substr(a,b-a),c,k,why});};for(auto& rule:rules){std::regex rx(rule.pattern,std::regex::icase);for(std::sregex_iterator i(p.body.begin(),p.body.end(),rx),end;i!=end;++i){S v=rule.replacement;if(!v.empty()&&std::isupper((unsigned char)i->str()[0]))v[0]=char(std::toupper((unsigned char)v[0]));add(i->position(),i->position()+i->length(),{v},rule.kind,rule.explanation);}}
 // "Your welcome" is valid as a possessive phrase. Correct only the standalone reply.
 static const std::regex welcomeReply(R"(^[ \t]*(your[ \t]+welcome)[.!?]*[ \t\r\n]*$)",std::regex::icase);
 std::smatch welcome;
 if(std::regex_match(p.body,welcome,welcomeReply)){
    auto start=size_t(welcome.position(1));
    auto end=start+size_t(welcome.length(1));
    S replacement=std::isupper(static_cast<unsigned char>(p.body[start]))?"You're welcome":"you're welcome";
    add(start,end,{replacement},"grammar","The conventional reply is you're welcome.");
 }
 if(detect_mode(s)=="Descriptive RP"){static const std::regex first(R"(\b(I|my|myself|me)\b)",std::regex::icase);for(std::sregex_iterator i(p.body.begin(),p.body.end(),first),end;i!=end;++i)add(i->position(),i->position()+i->length(),{},"style","Check first-person narration in a third-person RP action; quotations may be intentional.");}return out;}
S smart_correct(const Engine& e,const S& s,bool all){auto v=e.autocorrect(s,all);auto issues=contextual_issues(e,v);std::sort(issues.begin(),issues.end(),[](auto&a,auto&b){return a.start>b.start;});size_t boundary=v.size();for(auto& x:issues)if(x.kind=="grammar"&&!x.choices.empty()&&x.end<=boundary&&(all||x.end<v.size())&&v.substr(x.start,x.end-x.start)==x.word){v=apply(v,x,x.choices.front());boundary=x.start;}return v;}
S expand_alias(const S& s,const std::map<S,S>& aliases){auto pos=s.find_first_of(" \t");auto key=lower(s.substr(0,pos));auto i=aliases.find(key);if(i==aliases.end()||key.empty()||key[0]!='/'||i->second.empty()||i->second[0]!='/'||i->second.find_first_of("\r\n")!=S::npos)return s;return i->second+(pos==S::npos?"":s.substr(pos));}
S player_name(const Message& m){static const std::regex rx(R"(^(?:PM (?:from|to) )?([A-Za-z][A-Za-z0-9_ ]{0,40}?)(?: \([0-9]+\):| (?:says|shouts|whispers):))",std::regex::icase);std::smatch a;if(std::regex_search(m.text,a,rx))return a[1];return {};}
S player_id(const Message& m){static const std::regex rx(R"(^PM (?:from|to) [A-Za-z][A-Za-z0-9_ ]{0,40} \(([0-9]{1,5})\):)",std::regex::icase);std::smatch a;return std::regex_search(m.text,a,rx)?a[1].str():S{};}
static S jq(const S& s){S o="\"";const char* h="0123456789abcdef";for(unsigned char c:s){if(c=='"'||c=='\\'){o+='\\';o+=c;}else if(c<32){o+="\\u00";o+=h[c>>4];o+=h[c&15];}else o+=c;}return o+'"';}
static S html(const S& s){S o;for(char c:s){switch(c){case '&':o+="&amp;";break;case '<':o+="&lt;";break;case '>':o+="&gt;";break;case '"':o+="&quot;";break;default:o+=c;}}return o;}
S export_json(const std::vector<Message>& ms){S out="[";for(auto& m:ms){if(out.size()>1)out+=',';out+="{\"timestamp\":"+jq(m.stamp)+",\"channel\":"+jq(m.channel)+",\"text\":"+jq(m.text)+"}";}return out+"]\n";}
S export_html(const std::vector<Message>& ms){S out="<!doctype html><html><meta charset=\"utf-8\"><title>Lexi chat export</title><style>body{font:16px system-ui;background:#171a20;color:#eee}p{white-space:pre-wrap}time{color:#aaa}</style><body>";for(auto&m:ms)out+="<p><time>"+html(m.stamp)+"</time> ["+html(m.channel)+"] "+html(m.text)+"</p>\n";return out+"</body></html>\n";}
bool matches_keywords(const S& s,const std::vector<S>& keywords){auto l=lower(s);for(auto& k:keywords)if(!k.empty()&&l.find(lower(k))!=S::npos)return true;return false;}
GhostView ghost_view(const S& draft,const Edit& pred,size_t cursor,size_t choice){auto suffix=ghost_suffix(draft,pred,cursor,choice);cursor=std::min(cursor,draft.size());return {draft.substr(0,cursor)+suffix+draft.substr(cursor),cursor,cursor+suffix.size()};}
size_t draft_position(const GhostView& v,size_t n){n=std::min(n,v.text.size());return n<=v.start?n:n<=v.end?v.start:n-(v.end-v.start);}
struct Archive::Impl{sqlite3* db=nullptr;~Impl(){if(db)sqlite3_close(db);}};
static void check(int rc,sqlite3* db){if(rc!=SQLITE_OK&&rc!=SQLITE_DONE&&rc!=SQLITE_ROW)throw std::runtime_error(sqlite3_errmsg(db));}
struct Stmt{sqlite3_stmt* p=nullptr;sqlite3* db;Stmt(sqlite3* d,const char* sql):db(d){check(sqlite3_prepare_v2(d,sql,-1,&p,nullptr),d);}~Stmt(){sqlite3_finalize(p);}void bind(int i,const S& v){check(sqlite3_bind_text(p,i,v.data(),int(v.size()),SQLITE_TRANSIENT),db);}void bind(int i,long long v){check(sqlite3_bind_int64(p,i,v),db);}bool row(){auto rc=sqlite3_step(p);check(rc,db);return rc==SQLITE_ROW;}S str(int i){auto v=sqlite3_column_text(p,i);return v?S(reinterpret_cast<const char*>(v),sqlite3_column_bytes(p,i)):S{};}long long num(int i){return sqlite3_column_int64(p,i);}};
Archive::Archive(const std::filesystem::path& path):p(new Impl){auto name=path.u8string();check(sqlite3_open_v2(name.c_str(),&p->db,SQLITE_OPEN_READWRITE|SQLITE_OPEN_CREATE,nullptr),p->db);sqlite3_busy_timeout(p->db,1000);check(sqlite3_exec(p->db,"PRAGMA foreign_keys=ON; CREATE TABLE IF NOT EXISTS sessions(id INTEGER PRIMARY KEY,server TEXT,started TEXT DEFAULT CURRENT_TIMESTAMP); CREATE TABLE IF NOT EXISTS messages(id INTEGER PRIMARY KEY,session INTEGER REFERENCES sessions(id),raw TEXT); CREATE INDEX IF NOT EXISTS messages_session ON messages(session,id); CREATE TABLE IF NOT EXISTS preferences(scope TEXT,kind TEXT,word TEXT,choice TEXT,n INTEGER,PRIMARY KEY(scope,kind,word,choice)); CREATE TABLE IF NOT EXISTS grams(scope TEXT,context TEXT,word TEXT,n INTEGER,PRIMARY KEY(scope,context,word));",nullptr,nullptr,nullptr),p->db);}
Archive::~Archive()=default;
long long Archive::begin(const S& server){Stmt q(p->db,"INSERT INTO sessions(server) VALUES(?)");q.bind(1,server);q.row();return sqlite3_last_insert_rowid(p->db);}
void Archive::append(long long session,const Message& m){if(m.raw.size()>65536)return;Stmt q(p->db,"INSERT INTO messages(session,raw) VALUES(?,?)");q.bind(1,session);q.bind(2,m.raw);q.row();}
std::vector<std::pair<long long,S>> Archive::sessions(const S& server){Stmt q(p->db,"SELECT id,started FROM sessions WHERE server=? ORDER BY id DESC LIMIT 100");q.bind(1,server);std::vector<std::pair<long long,S>> out;while(q.row())out.push_back({q.num(0),q.str(1)});return out;}
std::vector<Message> Archive::read(long long session,size_t limit){Stmt q(p->db,"SELECT raw FROM messages WHERE session=? ORDER BY id DESC LIMIT ?");q.bind(1,session);q.bind(2,(long long)std::min<size_t>(limit,20000));std::vector<Message> out;while(q.row())out.push_back(parse_message(q.str(0)));std::reverse(out.begin(),out.end());return out;}
void Archive::accept(const S& scope,const Edit& e,const S& choice){if(e.word.size()>128||choice.size()>128||choice.empty())return;Stmt q(p->db,"INSERT INTO preferences VALUES(?,?,?,?,1) ON CONFLICT(scope,kind,word,choice) DO UPDATE SET n=min(n+1,100000)");q.bind(1,scope);q.bind(2,e.kind);q.bind(3,lower(e.word));q.bind(4,choice);q.row();}
std::vector<S> Archive::preferred(const S& scope,const Edit& e){Stmt q(p->db,"SELECT choice FROM preferences WHERE scope=? AND kind=? AND word=? ORDER BY n DESC,choice LIMIT 8");q.bind(1,scope);q.bind(2,e.kind);q.bind(3,lower(e.word));std::vector<S> out;while(q.row())out.push_back(q.str(0));return out;}
void Archive::learn(const S& scope,const S& body){if(body.size()>4096)return;static const std::regex r("[A-Za-z]+(?:'[A-Za-z]+)?");std::vector<S> words;size_t last=0;for(std::sregex_iterator i(body.begin(),body.end(),r),end;i!=end;++i){auto a=size_t(i->position());if(a>last&&body.substr(last,a-last).find_first_not_of(" \t")!=S::npos)words.clear();auto w=lower(i->str());S context;for(size_t n=1;n<=std::min<size_t>(3,words.size());++n){context=words[words.size()-n]+(context.empty()?"":" "+context);Stmt q(p->db,"INSERT INTO grams VALUES(?,?,?,1) ON CONFLICT(scope,context,word) DO UPDATE SET n=min(n+1,100000)");q.bind(1,scope);q.bind(2,context);q.bind(3,w);q.row();}words.push_back(w);last=a+i->length();}}
std::vector<S> Archive::predict(const S& scope,const S& context,const S& prefix){Stmt q(p->db,"SELECT word FROM grams WHERE scope=? AND context=? AND substr(word,1,length(?))=? ORDER BY n DESC,word LIMIT 8");q.bind(1,scope);q.bind(2,lower(context));q.bind(3,lower(prefix));q.bind(4,lower(prefix));std::vector<S> out;while(q.row())out.push_back(q.str(0));return out;}
}
