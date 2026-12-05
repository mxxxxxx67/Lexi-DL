#pragma once
#include "extended.hpp"
namespace lexi {
// UTF-8 byte positions are always snapped to a code-point boundary. Ghost text is never part of draft.
class EditorModel {
 struct Snapshot{std::string text;size_t caret,anchor;};
 std::vector<Snapshot> past,future; void save();
 static size_t boundary(const std::string&,size_t);
public:
 std::string draft;size_t caret=0,anchor=0;
 void select(size_t pos,bool extend=false);
 void move(int direction,bool extend=false);
 void insert(const std::string&);
 void erase(bool backwards);
 void undo(bool redo=false);
 std::string selected()const;
 GhostView layout(const Edit&,size_t choice=0)const;
 bool accept(const Edit&,size_t choice=0,bool partial=false);
};
}
