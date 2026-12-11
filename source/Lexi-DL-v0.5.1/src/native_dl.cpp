// Experimental SA-MP 0.3.DL-1 native front end. All SA-MP RVAs below come from
// the bundled BlastHack SAMP-API 0.3.DL-1 sources (commit 6d4db99...).
#include <windows.h>
#include <commctrl.h>
#include <bcrypt.h>
#include <d3d9.h>
#include <MinHook.h>
#include <imgui.h>
#include <backends/imgui_impl_win32.h>
#include <backends/imgui_impl_dx9.h>
#include <sampapi/0.3.DL-1/CChat.h>
#include <sampapi/0.3.DL-1/CInput.h>
#include <sampapi/0.3.DL-1/CDialog.h>
#include <sampapi/0.3.DL-1/CScoreboard.h>
#include <sampapi/0.3.DL-1/CGame.h>
#include "native_feed.hpp"
#include "native_chat_open.hpp"
#include "native_composer_hint.hpp"
#include "editor_model.hpp"
#include "grammar.hpp"
#include "ai.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <ctime>
#include <fstream>
#include <future>
#include <deque>
#include <cfloat>
#include <cstring>
#include <cstddef>
#include <optional>
#include "client_profile.hpp"
#include <stdexcept>
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
namespace {
using namespace lexi; namespace dl=sampapi::v03dl; namespace fs=std::filesystem;
using S=std::string; using ChatFn=void(__thiscall*)(dl::CChat*);
ChatFn originalDraw=nullptr,originalLost=nullptr,originalReset=nullptr;
constexpr uintptr_t DrawRva=0x67870,LostRva=0x66C10,ResetRva=0x67C40;
// Layout checks against the packed SDK and the uploaded client's disassembly.
static_assert(sizeof(dl::CChat::ChatEntry)==0xfc);
static_assert(offsetof(dl::CChat,m_pScrollbar)==0x11e);
static_assert(offsetof(dl::CChat,m_entry)==0x132);
static_assert(offsetof(dl::CChat,m_pDevice)==0x63ae);
static_assert(offsetof(dl::CInput,m_pEditbox)==8);
static_assert(offsetof(dl::CInput,m_bEnabled)==0x14e0);
static_assert(offsetof(dl::CInput,m_szInput)==0x14e4);
static_assert(offsetof(dl::CInput,m_pDefaultCommand)==0x1af8);
constexpr uintptr_t SetEditTextRva=0x85000,GetEditTextRva=0x850d0;
S pendingSubmission;
constexpr UINT_PTR subclassId=0x4c455849;
fs::path root,ini; HWND window=nullptr; IDirect3DDevice9* device=nullptr; ImGuiContext* context=nullptr;
DWORD gameThread=0; bool enabled=true,opened=false,locked=false,ready=false,deviceLost=false,failed=false;
HHOOK queueHook=nullptr; ChatOpenGesture openGesture; unsigned fallbackTScan=0;
bool rendered=false;
bool autoCorrect=true,learning=false,streamer=false,fade=false,record=false,grammarEnabled=true;
int grammarPort=8081; S grammarLanguage="en-US",status,previous,checkedDraft; size_t alternative=0;
Engine engine; EditorModel editor; NativeFeed feed; std::unique_ptr<Archive> archive; long long session=0;
struct Row{NativeLine line;Message message;ULONGLONG received;bool saved=false;}; std::deque<Row> rows; std::map<S,int> unread; S channel="All"; char query[256]{}; std::vector<S> keywords; std::vector<S> history; int recall=-1; std::array<S,3> drafts; int slot=0; std::vector<Edit> issues,remote;
S scopeName="Native"; std::map<S,S> aliases; std::future<std::vector<Edit>> grammarFuture; S pendingGrammar; ULONGLONG editedAt=0; std::future<S> aiFuture; S aiDraft,aiResult,aiTask,aiPrefix; bool aiCanApply=false; char aiModel[128]="gpt-4.1-mini"; char localModel[128]=""; bool localAI=false; int localPort=11434; int mode=0; const char* modes[]={"Auto","Natural English","Descriptive RP","Radio","Professional","C2 English","Concise","Diplomatic","Assertive","Casual","Grammar"};
struct ContextGuard{ImGuiContext* before=ImGui::GetCurrentContext();~ContextGuard(){ImGui::SetCurrentContext(before);}};
void note(const S& s){std::ofstream f(root/"native.log",std::ios::app);f<<s<<'\n';}
S narrow(const std::wstring& w,UINT cp,bool* lossy=nullptr){if(w.empty())return {};BOOL used=FALSE;if(cp==CP_ACP)cp=GetACP();auto flags=cp==CP_UTF8?0:WC_NO_BEST_FIT_CHARS;auto ptr=cp==CP_UTF8?nullptr:&used;int n=WideCharToMultiByte(cp,flags,w.data(),int(w.size()),nullptr,0,nullptr,ptr);if(n<=0){if(lossy)*lossy=true;return {};}S s(n,'\0');WideCharToMultiByte(cp,flags,w.data(),int(w.size()),s.data(),n,nullptr,ptr);if(lossy)*lossy=used!=FALSE;return s;}
std::wstring widen(const S& s,UINT cp){if(s.empty())return {};if(cp==CP_ACP)cp=GetACP();int n=MultiByteToWideChar(cp,cp==CP_UTF8?MB_ERR_INVALID_CHARS:0,s.data(),int(s.size()),nullptr,0);if(!n)return {};std::wstring w(n,L'\0');MultiByteToWideChar(cp,cp==CP_UTF8?MB_ERR_INVALID_CHARS:0,s.data(),int(s.size()),w.data(),n);return w;}
S utf8(const S& s){return narrow(widen(s,CP_ACP),CP_UTF8);}
template<size_t N> S bounded(const char(&s)[N]){return S(s,std::find(s,s+N,'\0'));}
S cfg(const wchar_t* key,const wchar_t* def=L""){wchar_t buf[1024]{};GetPrivateProfileStringW(L"Lexi",key,def,buf,1024,ini.c_str());return narrow(buf,CP_UTF8);}
bool flag(const wchar_t* key,int def=0){return GetPrivateProfileIntW(L"Lexi",key,def,ini.c_str())!=0;}
S hashFile(const fs::path& path){BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;std::array<unsigned char,32> digest{};DWORD size=0,out=0;S result;std::ifstream f(path,std::ios::binary);if(!f)return {};if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&size),sizeof size,&out,0)>=0){std::vector<unsigned char> obj(size);if(BCryptCreateHash(alg,&hash,obj.data(),size,nullptr,0,0)>=0){bool ok=true;std::array<char,65536> buf{};while(f){f.read(buf.data(),buf.size());auto n=f.gcount();if(n&&BCryptHashData(hash,reinterpret_cast<PUCHAR>(buf.data()),ULONG(n),0)<0){ok=false;break;}}if(ok&&!f.bad()&&BCryptFinishHash(hash,digest.data(),DWORD(digest.size()),0)>=0){const char* hex="0123456789abcdef";for(auto c:digest){result+=hex[c>>4];result+=hex[c&15];}}BCryptDestroyHash(hash);}}BCryptCloseAlgorithmProvider(alg,0);return result;}
bool region(const void* p,size_t n,bool executable=false){if(!p||!n)return false;MEMORY_BASIC_INFORMATION m{};if(!VirtualQuery(p,&m,sizeof m)||m.State!=MEM_COMMIT||(m.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;auto a=reinterpret_cast<uintptr_t>(p),b=reinterpret_cast<uintptr_t>(m.BaseAddress);if(a<b||a-b>m.RegionSize||n>m.RegionSize-(a-b))return false;auto prot=m.Protect&0xff;return executable?(prot==PAGE_EXECUTE||prot==PAGE_EXECUTE_READ||prot==PAGE_EXECUTE_READWRITE||prot==PAGE_EXECUTE_WRITECOPY):prot!=PAGE_EXECUTE;}
template<class T> bool valid(T* p){return region(p,sizeof(T));}
bool verify(HMODULE mod){wchar_t path[32768]{};if(!GetModuleFileNameW(mod,path,32768))return false;auto expected=lower(cfg(L"NativeDllSHA256"));auto actual=hashFile(path);if(expected!=lexi::client_profile::sha256){note("Native activation refused: configured SHA-256 does not match this ASI profile. Expected: "+S(lexi::client_profile::sha256));return false;}if(actual.empty()){note("Native activation refused: unable to hash loaded samp.dll.");return false;}if(expected!=actual){note("Native activation refused: loaded samp.dll SHA-256 differs. Expected: "+expected+"; actual: "+actual);return false;}note("Client SHA-256 matched: "+actual);auto base=reinterpret_cast<uintptr_t>(mod);auto dos=reinterpret_cast<IMAGE_DOS_HEADER*>(base);if(!valid(dos)||dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<=0||dos->e_lfanew>0x10000)return false;auto nt=reinterpret_cast<IMAGE_NT_HEADERS32*>(base+dos->e_lfanew);if(!valid(nt)||nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386||nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC||nt->OptionalHeader.SizeOfImage!=lexi::client_profile::image_size||nt->OptionalHeader.AddressOfEntryPoint!=lexi::client_profile::entry_point||nt->FileHeader.TimeDateStamp!=lexi::client_profile::timestamp)return false;
// SDK RVAs plus the two edit-box helpers identified from the uploaded DLL’s native callers.
for(const auto& sig:lexi::client_profile::signatures){if(sig.rva+sig.size>nt->OptionalHeader.SizeOfImage||!region((void*)(base+sig.rva),sig.size,true)||std::memcmp((void*)(base+sig.rva),sig.bytes,sig.size)!=0){note("Native activation refused: loaded function fingerprint differs.");return false;}}
for(auto r:{0x2ACA10u,0x2ACA14u,0x2AC9E0u,0x2AC9DCu,0x2ACA3Cu})if(r+4>nt->OptionalHeader.SizeOfImage||!region((void*)(base+r),4))return false;return true;}
bool modal(){auto d=dl::RefDialog();auto s=dl::RefScoreboard();auto g=dl::RefGame();return !valid(g)||(d&&(!valid(d)||d->m_bIsActive))||(s&&(!valid(s)||s->m_bIsEnabled))||g->IsMenuVisible();}
void replaceDraft(const S& s){editor.select(0);editor.select(editor.draft.size(),true);editor.insert(s);}
void closeEditor(){pendingSubmission.clear();opened=false;if(locked){auto g=dl::RefGame();if(valid(g)&&g->m_nCursorMode==dl::CURSOR_LOCKCAMANDCONTROL&&!modal())g->SetCursorMode(dl::CURSOR_NONE,TRUE);locked=false;}std::ofstream f(root/"native-draft.txt",std::ios::binary);f<<editor.draft;}
bool openEditor(const char* source){
    const char* reason=nullptr;
    if(!enabled||failed)reason="native input is disabled";
    else if(!ready||!rendered||!device)reason="the overlay has not drawn";
    else if(deviceLost||FAILED(device->TestCooperativeLevel()))reason="the graphics device is unavailable";
    else if(GetForegroundWindow()!=window)reason="the GTA window is not in the foreground";
    else if(modal())reason="a GTA menu, dialog, or scoreboard owns input";
    else{
        auto input=dl::RefInputBox();
        auto game=dl::RefGame();
        if(!valid(input))reason="the stock input box is unavailable";
        else if(input->m_bEnabled)reason="the stock input box is already open";
        else if(!valid(game)||game->m_nCursorMode!=dl::CURSOR_NONE)reason="the game cursor is already in use";
        else{
            game->SetCursorMode(dl::CURSOR_LOCKCAMANDCONTROL,FALSE);
            locked=true;opened=true;recall=-1;
            note(S("Editor opened by ")+source+".");
            return true;
        }
    }
    note(S(source)+" passed to stock: "+reason+".");
    return false;
}
void sendDraft(){if(!opened||modal())return;auto i=dl::RefInputBox();if(!valid(i)||i->m_bEnabled){status="Native input unavailable.";return;}auto draft=expand_alias(editor.draft,aliases);if(draft!=editor.draft){replaceDraft(draft);status="Alias expanded. Review the expanded command and press Send again.";return;}bool lossy=false;auto w=widen(draft,CP_UTF8);auto encoded=narrow(w,CP_ACP,&lossy);if(lossy||(!draft.empty()&&w.empty())||!native_payload_ok(encoded)){status="Use one nonempty line, at most 128 ANSI bytes; unsupported characters must be removed.";return;}
// Defer the explicit action until ImGui has finished drawing. Never send a draft that changed.
pendingSubmission=draft;}
void dispatchSubmission(){if(pendingSubmission.empty())return;auto draft=std::move(pendingSubmission);pendingSubmission.clear();if(!opened||editor.draft!=draft||modal())return;auto i=dl::RefInputBox();if(!valid(i)||i->m_bEnabled||!region(i->m_pEditbox,0x126)){status="Native input unavailable; draft retained.";return;}
// The supplied DLL's ProcessInput reads the DXUT edit box, adds recall, dispatches ordinary chat through
// the default handler and local commands through GetCommandHandler. Send alone is only the server-command path.
// The setter/getter RVAs are directly evidenced by the same DLL's RecallUp and ProcessInput calls.
using SetText=void(__thiscall*)(CDXUTEditBox*,const char*,bool);
using GetText=const char*(__thiscall*)(CDXUTEditBox*);
auto setText=reinterpret_cast<SetText>(sampapi::GetAddress(SetEditTextRva));auto getText=reinterpret_cast<GetText>(sampapi::GetAddress(GetEditTextRva));
auto readEdit=[&]()->std::optional<S>{auto p=getText(i->m_pEditbox);if(!region(p,129))return std::nullopt;auto end=static_cast<const char*>(std::memchr(p,0,129));if(!end)return std::nullopt;return S(p,end);};
auto before=readEdit();if(!before||!before->empty()){status="Native input already contains a draft. Use stock chat first; Lexi draft retained.";return;}
bool lossy=false;auto w=widen(draft,CP_UTF8);auto encoded=narrow(w,CP_ACP,&lossy);if(lossy||(!draft.empty()&&w.empty())||!native_payload_ok(encoded))return;
closeEditor();if(dl::RefInputBox()!=i||!valid(i)||i->m_bEnabled||modal()||!region(i->m_pEditbox,0x126)){status="Native input changed; draft retained.";return;}
setText(i->m_pEditbox,encoded.c_str(),false);auto actual=readEdit();if(!actual||*actual!=encoded){setText(i->m_pEditbox,"",false);status="Native edit box did not preserve the message; draft retained.";return;}
i->ProcessInput();history.push_back(draft);if(history.size()>100)history.erase(history.begin());if(learning){engine.learn(draft);if(archive){auto part=engine.split(draft);if(part.editable)archive->learn(scopeName,part.body);}}replaceDraft("");std::ofstream(root/"native-draft.txt",std::ios::trunc);status="Submitted through native CInput::ProcessInput (server acceptance not confirmed).";}
bool openKey(WPARAM key){return key=='T'||key==VK_F6||key==VK_F9;}
bool unmodifiedOpen(){return !(GetKeyState(VK_CONTROL)&0x8000)&&!(GetKeyState(VK_MENU)&0x8000);}
void inputFailure(){failed=true;enabled=false;openGesture.reset();try{if(opened)closeEditor();note("Native input exception; stock chat restored.");}catch(...){}}

// Observe only this game's own foreground window and only messages removed
// from its queue. Consuming a successful opener here precedes TranslateMessage
// and DispatchMessage; a later window procedure cannot open stock chat for it.
LRESULT CALLBACK gameQueue(int code,WPARAM removed,LPARAM param){
    if(code==HC_ACTION&&removed==PM_REMOVE&&param&&ready){
        auto& msg=*reinterpret_cast<MSG*>(param);
        if(msg.hwnd==window&&GetForegroundWindow()==window){
            try{
                if(msg.message==WM_KEYDOWN&&openKey(msg.wParam)&&enabled&&!failed){
                    const auto key=static_cast<unsigned>(msg.wParam);
                    const bool repeat=(msg.lParam&(1u<<30))!=0;
                    const bool mayOpen=!repeat&&!opened&&unmodifiedOpen();
                    const bool accepted=mayOpen&&openEditor(key=='T'?"queued T":"queued alternate shortcut");
                    if(openGesture.down(key,repeat,mayOpen,accepted)){
                        msg.message=WM_NULL; msg.wParam=0; msg.lParam=0;

                    }
                }else if(msg.message==WM_KEYUP&&openKey(msg.wParam)&&openGesture.up(static_cast<unsigned>(msg.wParam))){
                    if(msg.wParam=='T')fallbackTScan=0;
                    msg.message=WM_NULL; msg.wParam=0; msg.lParam=0;
                }
            }catch(...){inputFailure();}
        }
    }
    return CallNextHookEx(nullptr,code,removed,param);
}
LRESULT CALLBACK subclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
    if(GetCurrentThreadId()!=gameThread||!ready)return DefSubclassProc(h,msg,w,l);
    if(msg==WM_NCDESTROY){
        if(queueHook){UnhookWindowsHookEx(queueHook);queueHook=nullptr;}
        RemoveWindowSubclass(h,subclass,subclassId);
        ready=false; failed=true; openGesture.reset();
        return DefSubclassProc(h,msg,w,l);
    }
    try{
        ContextGuard guard;ImGui::SetCurrentContext(context);
        if(msg==WM_KILLFOCUS){openGesture.reset();fallbackTScan=0;if(opened)closeEditor();return DefSubclassProc(h,msg,w,l);}
        if(msg==WM_KEYDOWN&&!(l&(1u<<30))&&w==VK_F8&&!modal()&&GetForegroundWindow()==h){
            if(opened)closeEditor();
            openGesture.reset();fallbackTScan=0;enabled=!enabled;return 0;
        }
        if(!enabled||failed)return DefSubclassProc(h,msg,w,l);
        // Retain the subclass opener for directly dispatched messages and when
        // installation of the queued path fails.
        if(msg==WM_KEYDOWN&&openKey(w)){
            const auto key=static_cast<unsigned>(w);
            const bool repeat=(l&(1u<<30))!=0;
            if(!repeat&&key=='T')fallbackTScan=0;
            const bool mayOpen=!repeat&&!opened&&unmodifiedOpen();
            const bool accepted=mayOpen&&openEditor(key=='T'?"window T":"window alternate shortcut");
            if(openGesture.down(key,repeat,mayOpen,accepted)){
                if(accepted&&key=='T')fallbackTScan=static_cast<unsigned>(l>>16)&0x1ffu;
                return 0;
            }
        }
        if(msg==WM_CHAR&&fallbackTScan&&((static_cast<unsigned>(l>>16)&0x1ffu)==fallbackTScan)&&(w=='t'||w=='T'))return 0;
        if(msg==WM_KEYUP&&openKey(w)){
            if(w=='T')fallbackTScan=0;
            if(openGesture.up(static_cast<unsigned>(w)))return 0;
        }
        if(opened){
            if(modal()){closeEditor();return DefSubclassProc(h,msg,w,l);}
            if(msg==WM_KEYDOWN&&w==VK_ESCAPE){closeEditor();return 0;}
            ImGui_ImplWin32_WndProcHandler(h,msg,w,l);
            if((msg>=WM_KEYFIRST&&msg<=WM_KEYLAST)||(msg>=WM_MOUSEFIRST&&msg<=WM_MOUSELAST)||msg==WM_SYSKEYDOWN||msg==WM_SYSKEYUP)return 0;
        }
    }catch(...){inputFailure();}
    return DefSubclassProc(h,msg,w,l);
}
S stamp(int t){std::time_t tm=t;std::tm local{};char b[32]{};if(localtime_s(&local,&tm)==0)std::strftime(b,sizeof b,"%H:%M:%S",&local);return b;}
ImVec4 color(uint32_t c,float alpha=1){return ImVec4(((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,alpha);}
void capture(dl::CChat* chat){std::vector<NativeLine> snapshot;for(const auto& e:chat->m_entry){if(e.m_nType==0||(!e.m_szText[0]&&!e.m_szPrefix[0]))continue;snapshot.push_back({e.m_timestamp,utf8(bounded(e.m_szPrefix)),utf8(bounded(e.m_szText)),e.m_nType,e.m_textColor,e.m_prefixColor});}for(auto& l:feed.update(std::move(snapshot))){auto m=parse_message("["+stamp(l.time)+"] "+l.prefix+(l.prefix.empty()?"":" ")+l.text);if(m.channel!=channel&&channel!="All")++unread[m.channel];if(record&&archive)archive->append(session,m);rows.push_back({l,m,GetTickCount64()});if(rows.size()>2000)rows.pop_front();}}
void changeDraft(const S& s){replaceDraft(s);alternative=0;}
void issueFix(const Edit& e,const S& s){if(e.end<=editor.draft.size()&&e.start<=e.end&&editor.draft.substr(e.start,e.end-e.start)==e.word){if(learning&&archive)archive->accept(scopeName,e,s);editor.select(e.start);editor.select(e.end,true);editor.insert(s);}}
void refreshIssues(){auto draft=editor.draft;if(draft!=previous){previous=draft;editedAt=GetTickCount64();alternative=0;remote.clear();issues=merge_grammar(engine.issues(draft),contextual_issues(engine,draft));}if(grammarFuture.valid()&&grammarFuture.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){try{auto r=grammarFuture.get();if(pendingGrammar==editor.draft){remote=std::move(r);issues=merge_grammar(issues,remote);}}catch(...){status="Local LanguageTool unavailable; offline checks remain active.";}}if(grammarEnabled&&!grammarFuture.valid()&&!grammar_body(engine,draft).empty()&&draft!=checkedDraft&&GetTickCount64()-editedAt>650){checkedDraft=pendingGrammar=draft;auto p=grammarPort;auto l=grammarLanguage; // independent engine instance avoids sharing mutable language state across threads
 auto bodyEngine=std::make_shared<Engine>(); // load on worker, not frame thread
 auto data=root/"data";grammarFuture=std::async(std::launch::async,[bodyEngine,data,draft,p,l]{if(!bodyEngine->load(data))throw std::runtime_error("language data");return check_grammar_local(*bodyEngine,draft,(unsigned short)p,l);});}}
void drawEditor(){refreshIssues();static S predictedDraft;static size_t predictedCaret=size_t(-1);static Edit cached{};if(predictedDraft!=editor.draft||predictedCaret!=editor.caret){predictedDraft=editor.draft;predictedCaret=editor.caret;cached=engine.predict(editor.draft,editor.caret);}auto pred=cached;if(alternative>=pred.choices.size())alternative=0;auto view=editor.layout(pred,alternative);auto& io=ImGui::GetIO();auto start=ImGui::GetCursorScreenPos();float width=std::max(1.f,ImGui::GetContentRegionAvail().x),line=ImGui::GetTextLineHeightWithSpacing();struct Glyph{size_t a,b;ImVec2 pos;float width;};std::vector<Glyph> glyphs;float x=0,y=0;for(size_t a=0;a<view.text.size();){size_t b=a+1;while(b<view.text.size()&&((unsigned char)view.text[b]&0xc0)==0x80)++b;auto c=view.text.substr(a,b-a);float w=ImGui::CalcTextSize(c.c_str()).x;if(c=="\n"){glyphs.push_back({a,b,{x,y},0});x=0;y+=line;}else{if(x>0&&x+w>width-16){x=0;y+=line;}glyphs.push_back({a,b,{x,y},w});x+=w;}a=b;}float height=std::max(48.f,y+line+16);ImGui::InvisibleButton("##native_editor",{width,height});bool hovered=ImGui::IsItemHovered();auto nearest=[&]{size_t visual=view.text.size();float best=FLT_MAX;for(auto& g:glyphs){float dy=io.MousePos.y-(start.y+8+g.pos.y+line/2),dx=io.MousePos.x-(start.x+8+g.pos.x);float d=dy*dy*8+dx*dx;if(d<best){best=d;visual=dx>g.width/2?g.b:g.a;}}return draft_position(view,visual);};if(ImGui::IsItemClicked())editor.select(nearest(),io.KeyShift);if(ImGui::IsItemActive()&&ImGui::IsMouseDragging(ImGuiMouseButton_Left))editor.select(nearest(),true);if(hovered&&ImGui::IsMouseClicked(ImGuiMouseButton_Right)){editor.select(nearest());ImGui::OpenPopup("corrections");}
auto draw=ImGui::GetWindowDrawList();draw->AddRectFilled(start,{start.x+width,start.y+height},IM_COL32(17,20,28,255),7);draw->AddRect(start,{start.x+width,start.y+height},IM_COL32(73,76,101,255),7);
if(view.text.empty())draw->AddText({start.x+14,start.y+8},IM_COL32(154,161,183,255),"Type a message or /command");
auto lo=std::min(editor.anchor,editor.caret),hi=std::max(editor.anchor,editor.caret);for(auto& g:glyphs){auto v=view.text.substr(g.a,g.b-g.a);if(v=="\n")continue;bool ghost=g.a>=view.start&&g.a<view.end;auto pos=draft_position(view,g.a);auto p=ImVec2(start.x+8+g.pos.x,start.y+8+g.pos.y);if(!ghost&&pos>=lo&&pos<hi)draw->AddRectFilled(p,{p.x+g.width,p.y+line},IM_COL32(58,88,132,255));draw->AddText(p,ghost?IM_COL32(128,137,151,255):IM_COL32(235,235,235,255),v.c_str());if(!ghost)for(auto& e:issues)if(pos>=e.start&&pos<e.end){auto c=e.kind=="spelling"?IM_COL32(255,110,110,255):e.kind=="grammar"?IM_COL32(125,190,255,255):IM_COL32(235,190,95,255);for(float xx=0;xx<g.width;xx+=2)draw->AddLine({p.x+xx,p.y+line-2},{p.x+std::min(xx+2,g.width),p.y+line-2+(int(xx/2)%2?2.f:-2.f)},c);break;}}
size_t visual=editor.caret<=view.start?editor.caret:editor.caret+(view.end-view.start);ImVec2 cp={start.x+8+x,start.y+8+y};for(auto& g:glyphs)if(g.a==visual){cp={start.x+8+g.pos.x,start.y+8+g.pos.y};break;}draw->AddLine(cp,{cp.x,cp.y+line-2},IM_COL32(240,240,240,255));if(hovered){auto pos=nearest();for(auto& e:issues)if(pos>=e.start&&pos<=e.end&&!e.explanation.empty()){ImGui::SetTooltip("%s",e.explanation.c_str());break;}}
if(ImGui::BeginPopup("corrections")){auto list=issues;auto syn=engine.synonyms(editor.draft,editor.caret);list.insert(list.end(),syn.begin(),syn.end());for(auto& e:list)if(editor.caret>=e.start&&editor.caret<=e.end){ImGui::TextDisabled("%s",e.explanation.empty()?e.kind.c_str():e.explanation.c_str());for(size_t j=0;j<e.choices.size();++j){ImGui::PushID(int(e.start*31+j));if(ImGui::MenuItem(e.choices[j].empty()?"Remove":e.choices[j].c_str()))issueFix(e,e.choices[j]);ImGui::PopID();}}ImGui::EndPopup();}
if(!io.WantTextInput&&!ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId)){auto key=[](ImGuiKey k){return ImGui::IsKeyPressed(k,false);};if(io.KeyCtrl&&key(ImGuiKey_A)){editor.select(0);editor.select(editor.draft.size(),true);}else if(io.KeyCtrl&&key(ImGuiKey_C))ImGui::SetClipboardText(editor.selected().c_str());else if(io.KeyCtrl&&key(ImGuiKey_X)){ImGui::SetClipboardText(editor.selected().c_str());editor.insert("");}else if(io.KeyCtrl&&key(ImGuiKey_V)){auto clip=ImGui::GetClipboardText();if(clip)editor.insert(clip);}else if(io.KeyCtrl&&key(ImGuiKey_Z))editor.undo();else if(io.KeyCtrl&&key(ImGuiKey_Y))editor.undo(true);else if(io.KeyCtrl&&key(ImGuiKey_R))changeDraft(engine.rewrite(editor.draft,mode?modes[mode]:detect_mode(editor.draft)));else if(io.KeyCtrl&&key(ImGuiKey_G)){checkedDraft.clear();editedAt=0;}else if(key(ImGuiKey_Tab))editor.accept(pred,alternative);else if(io.KeyAlt&&key(ImGuiKey_DownArrow)){if(!pred.choices.empty())alternative=(alternative+1)%pred.choices.size();}else if(io.KeyCtrl&&key(ImGuiKey_RightArrow))editor.accept(pred,alternative,true);else if(key(ImGuiKey_LeftArrow))editor.move(-1,io.KeyShift);else if(key(ImGuiKey_RightArrow))editor.move(1,io.KeyShift);else if(key(ImGuiKey_Home))editor.select(0,io.KeyShift);else if(key(ImGuiKey_End))editor.select(editor.draft.size(),io.KeyShift);else if(key(ImGuiKey_Backspace))editor.erase(true);else if(key(ImGuiKey_Delete))editor.erase(false);else if(key(ImGuiKey_UpArrow)&&!history.empty()){if(recall<0)recall=int(history.size());recall=std::max(0,recall-1);changeDraft(history[recall]);}else if(key(ImGuiKey_DownArrow)&&recall>=0){if(++recall>=int(history.size())){recall=-1;changeDraft("");}else changeDraft(history[recall]);}else if(key(ImGuiKey_Enter)){if(io.KeyShift)editor.insert("\n");else sendDraft();}else if(!io.KeyCtrl&&!io.KeyAlt){for(ImWchar c:io.InputQueueCharacters)if(c>=32&&c!=127){auto s=narrow(std::wstring(1,wchar_t(c)),CP_UTF8);editor.insert(s);if(c==' '&&autoCorrect&&editor.caret==editor.draft.size()){auto v=smart_correct(engine,editor.draft);if(v!=editor.draft)changeDraft(v);}}}}
}
void applyOverlayTheme(){
    auto& style=ImGui::GetStyle();
    style.WindowPadding={12,10};
    style.FramePadding={8,4};
    style.ItemSpacing={7,6};
    style.WindowRounding=9;
    style.ChildRounding=6;
    style.FrameRounding=5;
    style.PopupRounding=6;
    style.Colors[ImGuiCol_WindowBg]={.082f,.094f,.13f,1.f};
    style.Colors[ImGuiCol_ChildBg]={.06f,.071f,.10f,.72f};
    style.Colors[ImGuiCol_PopupBg]={.09f,.105f,.15f,.98f};
    style.Colors[ImGuiCol_Border]={.27f,.29f,.38f,.8f};
    style.Colors[ImGuiCol_FrameBg]={.14f,.16f,.22f,1.f};
    style.Colors[ImGuiCol_Button]={.16f,.18f,.25f,1.f};
    style.Colors[ImGuiCol_ButtonHovered]={.30f,.29f,.43f,1.f};
    style.Colors[ImGuiCol_ButtonActive]={.37f,.33f,.57f,1.f};
    style.Colors[ImGuiCol_HeaderHovered]=style.Colors[ImGuiCol_ButtonHovered];
    style.Colors[ImGuiCol_TextDisabled]={.64f,.67f,.76f,1.f};
    style.Colors[ImGuiCol_CheckMark]={.76f,.70f,1.f,1.f};
}
void nextInline(float width){
    const auto& style=ImGui::GetStyle();
    if(ImGui::GetItemRectMax().x+style.ItemSpacing.x+width<=
       ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x)
        ImGui::SameLine();
}
float buttonWidth(const char* label){
    return ImGui::CalcTextSize(label).x+2*ImGui::GetStyle().FramePadding.x;
}
void drawUI(){
    static bool styled=false;
    if(!styled){applyOverlayTheme();styled=true;}
    const auto& io=ImGui::GetIO();
    ImGui::SetNextWindowPos({12,12},ImGuiCond_Always);
    ImGui::SetNextWindowSize({std::max(1.f,std::min(570.f,io.DisplaySize.x-24)),
                             std::max(1.f,std::min(opened?445.f:168.f,io.DisplaySize.y-24))},ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(opened?.97f:.72f);
    auto flags=ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoCollapse|
               ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove;
    if(!opened)flags|=ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_NoNav|ImGuiWindowFlags_NoScrollbar;
    if(!ImGui::Begin("Lexi###lexi_native",nullptr,flags)){ImGui::End();return;}
    if(opened){
        ImGui::TextColored({.79f,.73f,1.f,1.f},"LEXI");
        nextInline(ImGui::CalcTextSize("CHAT").x);ImGui::TextDisabled("CHAT");
        const float closeWidth=buttonWidth("Close");
        if(ImGui::GetContentRegionAvail().x>closeWidth+100)
            ImGui::SameLine(ImGui::GetCursorPosX()+ImGui::GetContentRegionAvail().x-closeWidth);
        if(ImGui::SmallButton("Close")){closeEditor();ImGui::End();return;}
        ImGui::Separator();

        ImGui::TextDisabled("Feed filters (incoming only)");
        const char* names[]={"All","IC","OOC","Faction","PM","System"};
        bool first=true;
        for(const char* name:names){
            if(streamer&&S(name)=="PM")continue;
            S label=name;
            const auto count=unread.find(name);
            if(count!=unread.end()&&count->second)label+=" ("+std::to_string(count->second)+")";
            if(!first)nextInline(buttonWidth(label.c_str()));
            first=false;
            ImGui::PushID(name);
            const bool active=channel==name;
            if(active)ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.32f,.28f,.49f,1.f));
            if(ImGui::SmallButton(label.c_str())){
                channel=name;unread[name]=0;if(channel=="All")unread.clear();
            }
            if(active)ImGui::PopStyleColor();
            ImGui::PopID();
        }
        const auto filterWidth=buttonWidth("Feed settings");
        const auto avail=ImGui::GetContentRegionAvail().x;
        ImGui::SetNextItemWidth(avail>210.f?avail-filterWidth-ImGui::GetStyle().ItemSpacing.x:avail);
        ImGui::InputTextWithHint("##search","Search chat",query,sizeof query);
        nextInline(filterWidth);
        if(ImGui::Button("Feed settings"))ImGui::OpenPopup("feed_settings");
        if(ImGui::BeginPopup("feed_settings")){
            const bool changed=ImGui::Checkbox("Hide incoming PMs",&streamer);
            if(changed&&streamer&&channel=="PM")channel="All";
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX()+270.f);
            ImGui::TextDisabled("Lexi feed only. Drafts, AI panels, and stock chat are not hidden. This change lasts until restart.");
            ImGui::PopTextWrapPos();
            ImGui::Checkbox("Fade older messages",&fade);
            ImGui::EndPopup();
        }
    }
    float feedHeight=opened?std::max(62.f,std::min(122.f,io.DisplaySize.y*.19f)):-1.f;
    ImGui::BeginChild("feed",{0,feedHeight},ImGuiChildFlags_Borders);
bool bottom=ImGui::GetScrollY()>=ImGui::GetScrollMaxY()-3;int id=0;for(auto& r:rows){++id;if(rows.size()>400&&size_t(id)<=rows.size()-400)continue;if(streamer&&r.message.channel=="PM")continue;if(channel!="All"&&r.message.channel!=channel)continue;if(query[0]&&lower(r.message.text).find(lower(query))==S::npos)continue;float alpha=fade&&!opened&&GetTickCount64()-r.received>30000?.42f:1.f;ImGui::PushID(id);ImGui::TextColored({.55f,.57f,.62f,alpha},"%s",r.message.stamp.c_str());ImGui::SameLine();if(r.saved){ImGui::TextDisabled("*");ImGui::SameLine();}if(!r.line.prefix.empty()){ImGui::TextColored(color(r.line.prefix_color,alpha),"%s",r.line.prefix.c_str());ImGui::SameLine();}ImGui::PushStyleColor(ImGuiCol_Text,matches_keywords(r.message.text,keywords)?ImVec4(1.f,.8f,.4f,alpha):color(r.line.text_color,alpha));ImGui::PushTextWrapPos(0);ImGui::TextUnformatted(r.line.text.c_str());ImGui::PopTextWrapPos();ImGui::PopStyleColor();if(opened&&ImGui::BeginPopupContextItem("message")){if(ImGui::MenuItem("Copy message"))ImGui::SetClipboardText(r.message.text.c_str());if(ImGui::MenuItem(r.saved?"Unbookmark":"Bookmark"))r.saved=!r.saved;auto player=player_name(r.message),pid=player_id(r.message);if(!player.empty()){if(ImGui::MenuItem("Copy player name"))ImGui::SetClipboardText(player.c_str());if(ImGui::MenuItem("Search player"))strncpy_s(query,sizeof query,player.c_str(),_TRUNCATE);}if(!pid.empty()&&ImGui::MenuItem("Prepare PM"))changeDraft("/pm "+pid+" ");if(ImGui::MenuItem("Use as AI context")){aiResult.clear();aiTask=r.message.text;}ImGui::EndPopup();}ImGui::PopID();}if((bottom||!opened)&&!rows.empty())ImGui::SetScrollHereY(1);ImGui::EndChild();
    if(opened){
        ImGui::TextUnformatted("Compose");
        nextInline(ImGui::CalcTextSize("Tab predict   |   Right-click suggestions").x);
        ImGui::TextDisabled("Tab predict   |   Right-click suggestions");
        drawEditor();
        if(!opened){ImGui::End();return;}

        const auto draft=expand_alias(editor.draft,aliases);
        const auto routeHint=native_composer_hint(draft);
        ImGui::TextWrapped("%s",routeHint.c_str());
        bool lossy=false;
        auto wideDraft=widen(draft,CP_UTF8);
        auto wire=narrow(wideDraft,CP_ACP,&lossy);
        const bool invalidChars=lossy||(!draft.empty()&&wideDraft.empty())||(!wideDraft.empty()&&wire.empty());
        S budget=invalidChars?"Unsupported characters":std::to_string(wire.size())+" / 128 bytes";
        ImGui::TextColored((invalidChars||wire.size()>128)?ImVec4(1.f,.53f,.55f,1.f):ImVec4(.66f,.70f,.80f,1.f),
                           "%s",budget.c_str());
        const auto modeLabel=mode?S(modes[mode]):"Auto: "+detect_mode(editor.draft);
        nextInline(ImGui::CalcTextSize(modeLabel.c_str()).x);
        ImGui::TextDisabled("%s",modeLabel.c_str());

        if(ImGui::Button("Correct"))changeDraft(smart_correct(engine,editor.draft,true));
        nextInline(buttonWidth("Rewrite"));
        if(ImGui::Button("Rewrite"))changeDraft(engine.rewrite(editor.draft,mode?modes[mode]:detect_mode(editor.draft)));
        nextInline(buttonWidth("Tools"));
        if(ImGui::Button("Tools"))ImGui::OpenPopup("composer_tools");
        const bool toolsOpen=ImGui::IsPopupOpen("composer_tools");
        const float sendWidth=buttonWidth("Send");
        if(ImGui::GetItemRectMax().x+ImGui::GetStyle().ItemSpacing.x+sendWidth<=
           ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x)
            ImGui::SameLine(ImGui::GetCursorPosX()+ImGui::GetContentRegionAvail().x-sendWidth);
        ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.36f,.29f,.64f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.47f,.38f,.77f,1.f));
        if(ImGui::Button("Send")){
            sendDraft();
            if(!opened){ImGui::PopStyleColor(2);ImGui::End();return;}
        }
        ImGui::PopStyleColor(2);
        bool aiRequested=false;
        if(toolsOpen&&ImGui::BeginPopup("composer_tools")){
            ImGui::SetNextItemWidth(155);
            ImGui::Combo("Writing mode",&mode,modes,IM_ARRAYSIZE(modes));
            for(int i=0;i<3;++i){
                const auto name="Draft "+std::to_string(i+1);
                if(ImGui::Selectable(name.c_str(),i==slot)&&i!=slot){
                    drafts[slot]=editor.draft;slot=i;changeDraft(drafts[slot]);
                }
            }
            if(ImGui::MenuItem("AI assistance"))aiRequested=true;
            ImGui::EndPopup();
        }
        if(aiRequested)ImGui::OpenPopup("AI assistance");
if(ImGui::BeginPopup("AI assistance")){ImGui::TextWrapped("Explicit request only. Remote AI sends the draft and any selected chat context to the configured provider.");ImGui::Checkbox("Local model",&localAI);ImGui::InputText("Model",localAI?localModel:aiModel,128);static int task=0;const char* tasks[]={"Rephrase","Grammar","Translation","Synonyms","Summarize","Reply","Semantic search","Tutor"};ImGui::Combo("Task",&task,tasks,8);ImGui::TextWrapped("Context: %s",aiTask.empty()?"None":aiTask.c_str());if(ImGui::Button("Clear context"))aiTask.clear();if(!aiFuture.valid()&&ImGui::Button("Confirm and request")){auto split=engine.split(editor.draft);auto text=split.editable?split.body:editor.draft,ctx=aiTask,model=S(localAI?localModel:aiModel),t=S(tasks[task]);aiCanApply=split.editable&&(task==0||task==1||task==2||task==5);aiPrefix=split.prefix;auto local=localAI;auto port=localPort;aiDraft=editor.draft;aiResult.clear();aiFuture=std::async(std::launch::async,[text,ctx,model,t,local,port]{return local?local_ai_request((unsigned short)port,model,t,text,ctx):ai_request(model,t,text,ctx);});ImGui::CloseCurrentPopup();}ImGui::EndPopup();}
if(aiFuture.valid()&&aiFuture.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){try{aiResult=aiFuture.get();}catch(const std::exception& e){status=e.what();}catch(...){status="AI request failed";}}if(!aiResult.empty()){ImGui::TextWrapped("AI: %s",aiResult.c_str());if(aiCanApply&&editor.draft==aiDraft&&ImGui::SmallButton("Use result")){changeDraft(aiPrefix+aiResult);aiResult.clear();}ImGui::SameLine();if(ImGui::SmallButton("Copy result"))ImGui::SetClipboardText(aiResult.c_str());ImGui::SameLine();if(ImGui::SmallButton("Dismiss"))aiResult.clear();}
        if(!status.empty())ImGui::TextWrapped("%s",status.c_str());
        ImGui::TextDisabled("Enter send   |   Esc close   |   F8 stock chat");
    }
    ImGui::End();
}
bool rendererWait(const char* reason){
    // Draw retries each frame; log once per changed reason, not every frame.
    static const char* last=nullptr;
    if(!last||std::strcmp(last,reason)!=0){note(S("Native renderer waiting: ")+reason+".");last=reason;}
    return false;
}
bool initializeRenderer(dl::CChat* chat){
    if(!valid(chat)||!chat->m_pDevice)return rendererWait("the chat graphics device is unavailable");
    auto dev=chat->m_pDevice;
    D3DDEVICE_CREATION_PARAMETERS cp{};
    if(FAILED(dev->GetCreationParameters(&cp))||!cp.hFocusWindow)return rendererWait("no Direct3D focus window");
    if(GetWindowThreadProcessId(cp.hFocusWindow,nullptr)!=GetCurrentThreadId())return rendererWait("Draw and the focus window run on different threads");
    device=dev;window=cp.hFocusWindow;gameThread=GetCurrentThreadId();
    IMGUI_CHECKVERSION();context=ImGui::CreateContext();ImGui::SetCurrentContext(context);
    ImGui::GetIO().IniFilename=nullptr;ImGui::StyleColorsDark();
    if(!ImGui_ImplWin32_Init(window)){
        ImGui::DestroyContext(context);context=nullptr;
        return rendererWait("ImGui window backend initialization failed");
    }
    if(!ImGui_ImplDX9_Init(device)){
        ImGui_ImplWin32_Shutdown();ImGui::DestroyContext(context);context=nullptr;
        return rendererWait("ImGui Direct3D backend initialization failed");
    }
    if(!SetWindowSubclass(window,subclass,subclassId,0)){
        ImGui_ImplDX9_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext(context);context=nullptr;
        return rendererWait("the focus-window subclass could not be installed");
    }
    queueHook=SetWindowsHookExW(WH_GETMESSAGE,gameQueue,nullptr,gameThread);
    if(!queueHook)note("Native queued shortcut hook unavailable; window shortcut fallback remains active. Win32 error: "+std::to_string(GetLastError()));
    else note("Native queued shortcut hook installed on the game thread.");
    ready=true;note("Native renderer initialized. F8 restores stock chat.");return true;
}
void __fastcall onDraw(dl::CChat* chat,void*){if(failed||!enabled){originalDraw(chat);return;}try{ContextGuard guard;if(!valid(chat)||chat!=dl::RefChat()||(!ready&&!initializeRenderer(chat))||GetCurrentThreadId()!=gameThread||device!=chat->m_pDevice||deviceLost){originalDraw(chat);return;}ImGui::SetCurrentContext(context);if(opened&&modal())closeEditor();auto input=dl::RefInputBox();if(modal()||GetForegroundWindow()!=window||!valid(input)||input->m_bEnabled){if(opened)closeEditor();originalDraw(chat);return;}if(FAILED(device->TestCooperativeLevel())){if(opened)closeEditor();originalDraw(chat);return;}capture(chat);ImGui_ImplDX9_NewFrame();ImGui_ImplWin32_NewFrame();ImGui::NewFrame();drawUI();ImGui::Render();ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());rendered=true; // suppress stock Draw only after rendering succeeds
dispatchSubmission();
}catch(...){failed=true;enabled=false;try{if(opened)closeEditor();note("Native renderer exception; stock chat restored.");}catch(...){}originalDraw(chat);}}
void __fastcall onLost(dl::CChat* chat,void*){if(ready&&GetCurrentThreadId()==gameThread){ContextGuard guard;ImGui::SetCurrentContext(context);if(opened)try{closeEditor();}catch(...){}ImGui_ImplDX9_InvalidateDeviceObjects();deviceLost=true;rendered=false;openGesture.reset();fallbackTScan=0;}originalLost(chat);}
void __fastcall onReset(dl::CChat* chat,void*){originalReset(chat);if(ready&&GetCurrentThreadId()==gameThread){ContextGuard guard;ImGui::SetCurrentContext(context);deviceLost=!ImGui_ImplDX9_CreateDeviceObjects();}}
DWORD WINAPI bootstrap(void*){try{wchar_t path[32768]{};GetModuleFileNameW(nullptr,path,32768);root=fs::path(path).parent_path()/L"Lexi";ini=root/L"Lexi.ini";auto configured=GetPrivateProfileIntW(L"Lexi",L"NativeEnabled",0,ini.c_str());
if(!configured){
    std::error_code ec;
    const bool configExists=fs::is_regular_file(ini,ec);
    if(configExists)note("Native activation skipped: Lexi.ini has NativeEnabled=0 or the setting is missing.");
    else note("Native activation skipped: Lexi/Lexi.ini is missing or unreadable next to the GTA executable.");
    return 0;
}
note("Native activation requested; waiting for samp.dll.");HMODULE self=nullptr;if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCWSTR>(&bootstrap),&self))return 0;HMODULE mod=nullptr;for(int i=0;i<600&&!mod;++i){mod=GetModuleHandleW(L"samp.dll");if(!mod)Sleep(100);}if(!mod){note("Native hooks not installed: samp.dll did not load within 60 seconds.");return 0;}if(!verify(mod)){note("Native hooks not installed: exact build not approved or memory validation failed.");return 0;}if(!engine.load(root/"data")){note("Language data missing; native disabled.");return 0;}auto server=cfg(L"ServerProfile",L"Default");if(server.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")!=S::npos)server="Default";scopeName=server+"/Native";engine.load_server_commands(root/"servers"/server/"commands.tsv");for(auto file:{root/"data"/"aliases.tsv",root/"servers"/server/"aliases.tsv"}){std::ifstream f(file);S line;while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();auto v=fields(line);if(v.size()==2)aliases[lower(v[0])]=v[1];}}keywords=fields(cfg(L"Keywords"),',');if(auto mention=cfg(L"Mention");!mention.empty())keywords.push_back(mention);autoCorrect=flag(L"AutoCorrect",1);learning=flag(L"Learn");record=flag(L"ArchiveChat");streamer=flag(L"Streamer");fade=flag(L"SmartFade");grammarEnabled=flag(L"Grammar",1);grammarPort=GetPrivateProfileIntW(L"Lexi",L"GrammarPort",8081,ini.c_str());grammarLanguage=cfg(L"GrammarLanguage",L"en-US");localAI=flag(L"LocalAI");localPort=GetPrivateProfileIntW(L"Lexi",L"LocalAIPort",11434,ini.c_str());auto model=cfg(L"Model",L"gpt-4.1-mini");strncpy_s(aiModel,sizeof aiModel,model.c_str(),_TRUNCATE);model=cfg(L"LocalAIModel");strncpy_s(localModel,sizeof localModel,model.c_str(),_TRUNCATE);if(learning||record){archive=std::make_unique<Archive>(root/"native.sqlite");if(record)session=archive->begin(server);}std::ifstream draft(root/"native-draft.txt",std::ios::binary);S text((std::istreambuf_iterator<char>(draft)),{});if(text.size()<=4096)editor.insert(text);
if(MH_Initialize()!=MH_OK){note("MinHook initialization failed.");return 0;}auto base=reinterpret_cast<uintptr_t>(mod);auto draw=(void*)(base+DrawRva),lost=(void*)(base+LostRva),reset=(void*)(base+ResetRva);if(MH_CreateHook(draw,reinterpret_cast<void*>(&onDraw),reinterpret_cast<void**>(&originalDraw))!=MH_OK||MH_CreateHook(lost,reinterpret_cast<void*>(&onLost),reinterpret_cast<void**>(&originalLost))!=MH_OK||MH_CreateHook(reset,reinterpret_cast<void*>(&onReset),reinterpret_cast<void**>(&originalReset))!=MH_OK||MH_QueueEnableHook(draw)!=MH_OK||MH_QueueEnableHook(lost)!=MH_OK||MH_QueueEnableHook(reset)!=MH_OK||MH_ApplyQueued()!=MH_OK){MH_DisableHook(MH_ALL_HOOKS);MH_Uninitialize();note("Native hooks not installed: MinHook failed.");return 0;}note("0.3.DL-1 hooks installed; waiting for CChat::Draw.");}catch(const std::exception& e){note(e.what());}catch(...){note("Native startup failed.");}return 0;}
}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(instance);if(auto thread=CreateThread(nullptr,0,bootstrap,nullptr,0,nullptr))CloseHandle(thread);}return TRUE;}
