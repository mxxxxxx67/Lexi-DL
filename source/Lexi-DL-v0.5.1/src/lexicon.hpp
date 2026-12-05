#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
namespace lexi {
class Lexicon {
 struct Impl;std::unique_ptr<Impl> p;
public:
 Lexicon();~Lexicon();
 void load(const std::filesystem::path& dir,const std::unordered_map<std::string,int>& frequency);
 bool spell(const std::string&) const;
 std::vector<std::string> suggest(const std::string&) const;
 std::vector<std::string> synonyms(const std::string&) const;
 bool hunspell_ready() const;
 bool wordnet_ready() const;
};
}
