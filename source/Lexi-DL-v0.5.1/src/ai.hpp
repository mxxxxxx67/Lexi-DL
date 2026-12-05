#pragma once
#include <string>
namespace lexi {std::string ai_request(const std::string& model,const std::string& task,const std::string& text,const std::string& context);
std::string local_ai_request(unsigned short port,const std::string& model,const std::string& task,const std::string& text,const std::string& context);}
