#pragma once
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <filesystem>
#include <memory>
namespace lexi {
struct Edit {size_t start,end; std::string word; std::vector<std::string> choices; std::string kind; std::string explanation;};
struct Split {std::string prefix,body; bool editable;};
struct Message {std::string raw,stamp,text,channel;};
std::string lower(std::string s);
std::vector<std::string> fields(const std::string& s,char delim='\t');
std::string apply(const std::string& s,const Edit& e,const std::string& v);
Message parse_message(std::string s);
std::vector<std::string> split_lines(const std::string& s,size_t limit,const std::string& prefix="");
class Lexicon;
class Engine {
 std::shared_ptr<Lexicon> lexicon;
 std::unordered_set<std::string> words, custom;
 std::unordered_map<std::string,int> freq,learned,commands;
 std::unordered_map<std::string,std::pair<std::string,bool>> fixes;
 std::unordered_map<std::string,std::vector<std::string>> syn,next;
 struct SynonymContext {bool left; std::string neighbor; std::vector<std::string> choices;};
 std::unordered_map<std::string,std::vector<SynonymContext>> contextualSyn;
 std::unordered_map<std::string,int> learnedPairs;
 std::vector<std::string> phrases;
 std::map<std::string,std::vector<std::pair<std::string,std::string>>> rules;
 std::vector<std::string> sorted;
 std::filesystem::path root;
 std::vector<std::string> correction(const std::string& w) const;
 bool known(const std::string& w) const;
public:
 bool load(const std::filesystem::path& dir);
 void load_server_commands(const std::filesystem::path& file);
 Split split(const std::string& s) const;
 std::vector<Edit> issues(const std::string& s,bool grammar=true) const;
 std::vector<Edit> synonyms(const std::string& s,size_t cursor) const;
 Edit predict(const std::string& s,size_t cursor) const;
 std::string autocorrect(const std::string& s,bool all=false) const;
 std::string rewrite(const std::string& s,const std::string& mode) const;
 void add_word(std::string s);
 void learn(const std::string& s);
};
}
