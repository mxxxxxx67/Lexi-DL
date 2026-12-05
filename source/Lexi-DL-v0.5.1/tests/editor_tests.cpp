#include "editor_model.hpp"
#include <stdexcept>
#include <iostream>
int main(){using namespace lexi;EditorModel e;int n=0;auto t=[&](bool ok){if(!ok)throw std::runtime_error("editor check "+std::to_string(n+1));++n;};e.insert("hel world");e.select(3);Edit p{0,3,"hel",{"hello"},"prediction"};auto v=e.layout(p);t(v.text=="hello world");t(e.draft=="hel world");t(e.accept(p));t(e.draft=="hello world");e.undo();t(e.draft=="hel world");e.undo(true);t(e.draft=="hello world");e.select(0);e.select(5,true);t(e.selected()=="hello");e.insert("hi");t(e.draft=="hi world");e.select(0);e.insert("\xc3\xa9");e.move(-1);t(e.caret==0);e.move(1);t(e.caret==2);e.erase(true);t(e.draft=="hi world");std::cout<<n<<" editor checks passed\n";}
