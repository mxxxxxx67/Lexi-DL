#pragma once
#include "core.hpp"
namespace lexi {
// LanguageTool offsets are UTF-16 units; returned edits are UTF-8 bytes in draft.
std::string grammar_body(const Engine&,const std::string& draft);
std::vector<Edit> parse_grammar(const Engine&,const std::string& draft,const std::string& json);
std::vector<Edit> merge_grammar(std::vector<Edit> local,const std::vector<Edit>& extra);
std::string ghost_suffix(const std::string& draft,const Edit& prediction,size_t cursor,size_t choice);
std::string partial_completion(const std::string& suffix);
#ifdef _WIN32
std::vector<Edit> check_grammar_local(const Engine&,const std::string& draft,unsigned short port,const std::string& language);
#endif
}
