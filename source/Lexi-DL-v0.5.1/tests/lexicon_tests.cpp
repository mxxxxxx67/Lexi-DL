#include "lexicon.hpp"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <stdexcept>
int main(){using namespace lexi;namespace fs=std::filesystem;auto root=fs::temp_directory_path()/"lexi_lexicon_test";fs::create_directories(root/"wordnet");std::ofstream(root/"wordnet"/"data.verb")<<"00000001 00 v 02 walk 0 stroll 0 000 | move on foot\n";Lexicon l;l.load(root,{{"approaches",100},{"officer",90},{"hello",100}});auto a=l.suggest("apraches");if(std::find(a.begin(),a.end(),"approaches")==a.end())throw std::runtime_error("distance-two delete search");auto b=l.synonyms("walk");if(b.empty()||b[0]!="stroll"||!l.wordnet_ready())throw std::runtime_error("WordNet parsing");fs::remove_all(root);std::cout<<"2 lexicon checks passed\n";}
