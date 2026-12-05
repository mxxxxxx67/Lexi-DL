#pragma once
#include "core.hpp"
#include <memory>
namespace lexi {
std::string detect_mode(const std::string& draft);
std::vector<Edit> contextual_issues(const Engine&,const std::string&);
std::string smart_correct(const Engine&,const std::string&,bool all=false);
std::string expand_alias(const std::string&,const std::map<std::string,std::string>&);
std::string player_name(const Message&);
std::string player_id(const Message&);
std::string export_json(const std::vector<Message>&);
std::string export_html(const std::vector<Message>&);
bool matches_keywords(const std::string&,const std::vector<std::string>&);
struct GhostView {std::string text;size_t start=0,end=0;};
GhostView ghost_view(const std::string&,const Edit&,size_t cursor,size_t choice);
size_t draft_position(const GhostView&,size_t visual);
class Archive {
 struct Impl;std::unique_ptr<Impl> p;
public:
 explicit Archive(const std::filesystem::path&);
 ~Archive();
 Archive(const Archive&)=delete;Archive& operator=(const Archive&)=delete;
 long long begin(const std::string& server);
 void append(long long session,const Message&);
 std::vector<std::pair<long long,std::string>> sessions(const std::string& server);
 std::vector<Message> read(long long session,size_t limit=5000);
 void accept(const std::string& scope,const Edit&,const std::string& choice);
 std::vector<std::string> preferred(const std::string& scope,const Edit&);
 void learn(const std::string& scope,const std::string& body);
 std::vector<std::string> predict(const std::string& scope,const std::string& context,const std::string& prefix);
};
}
