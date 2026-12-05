#include "editor_model.hpp"
#include "grammar.hpp"
#include <algorithm>
namespace lexi {
size_t EditorModel::boundary(const std::string& s,size_t p){p=std::min(p,s.size());while(p&&p<s.size()&&((unsigned char)s[p]&0xc0)==0x80)--p;return p;}
void EditorModel::save(){past.push_back({draft,caret,anchor});if(past.size()>100)past.erase(past.begin());future.clear();}
void EditorModel::select(size_t pos,bool extend){caret=boundary(draft,pos);if(!extend)anchor=caret;}
void EditorModel::move(int dir,bool extend){if(!extend&&anchor!=caret){select(dir<0?std::min(anchor,caret):std::max(anchor,caret));return;}if(dir<0&&caret)select(caret-1,extend);else if(dir>0&&caret<draft.size()){size_t p=caret+1;while(p<draft.size()&&((unsigned char)draft[p]&0xc0)==0x80)++p;select(p,extend);}}
void EditorModel::insert(const std::string& v){auto a=std::min(caret,anchor),b=std::max(caret,anchor);if(a==b&&v.empty())return;if(draft.size()-(b-a)+v.size()>4096)return;save();draft.replace(a,b-a,v);select(a+v.size());}
void EditorModel::erase(bool back){if(caret!=anchor){insert("");return;}auto old=caret;move(back?-1:1,true);if(caret!=old)insert("");}
void EditorModel::undo(bool redo){auto& from=redo?future:past;auto& to=redo?past:future;if(from.empty())return;to.push_back({draft,caret,anchor});auto s=from.back();from.pop_back();draft=std::move(s.text);caret=s.caret;anchor=s.anchor;}
std::string EditorModel::selected()const{auto a=std::min(caret,anchor);return draft.substr(a,std::max(caret,anchor)-a);}
GhostView EditorModel::layout(const Edit& p,size_t choice)const{return caret==anchor?ghost_view(draft,p,caret,choice):GhostView{draft,caret,caret};}
bool EditorModel::accept(const Edit& p,size_t choice,bool partial){if(caret!=anchor)return false;auto s=ghost_suffix(draft,p,caret,choice);if(s.empty())return false;if(partial)s=partial_completion(s);insert(s);return true;}
}
