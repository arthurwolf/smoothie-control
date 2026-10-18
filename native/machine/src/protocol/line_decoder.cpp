#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
// Reject overlong encodings, surrogates and code points beyond Unicode; preserve exact valid bytes.
bool valid_utf8_text(std::string_view text){
 for(std::size_t i=0;i<text.size();){auto first=static_cast<unsigned char>(text[i++]);if(first<128)continue;
  unsigned count=0;std::uint32_t point=0,minimum=0;
  if(first>=0xc2&&first<=0xdf){count=1;point=first&31;minimum=0x80;}
  else if(first>=0xe0&&first<=0xef){count=2;point=first&15;minimum=0x800;}
  else if(first>=0xf0&&first<=0xf4){count=3;point=first&7;minimum=0x10000;}else return false;
  if(count>text.size()-i)return false;
  for(unsigned n=0;n<count;++n){auto byte=static_cast<unsigned char>(text[i++]);
  if((byte&0xc0)!=0x80)return false;
  point=(point<<6)|(byte&63);
  }
  if(point<minimum||point>0x10ffff||(point>=0xd800&&point<=0xdfff))return false;
 }return true;
}
Result<void> LineDecoder::append(const Bytes& bytes){
 const auto held=pending_.size()+line_.size()+(carriage_return_?1:0);
 if(bytes.size()>max_receive_-std::min(max_receive_,held))return Result<void>::failure(error("receive_overflow","Receive bound exceeded; response ownership lost"));
 pending_.insert(pending_.end(),bytes.begin(),bytes.end());return Result<void>::success();
}
Result<std::vector<std::string>> LineDecoder::drain(std::size_t max_lines,std::size_t max_bytes){
 std::vector<std::string> lines;std::size_t consumed=0;
 while(consumed<pending_.size()&&consumed<max_bytes&&lines.size()<max_lines){auto byte=pending_[consumed++];
  if(carriage_return_&&byte!=10)return Result<std::vector<std::string>>::failure(error("malformed_response","Bare CR inside protocol text"));
  if(byte==26&&file_transfer_){
   if(!valid_utf8_text(line_))return Result<std::vector<std::string>>::failure(error("malformed_response","Invalid config UTF-8"));
   if(!line_.empty()){lines.push_back(std::move(line_));line_.clear();if(lines.size()>=max_lines){--consumed;break;}}
   lines.emplace_back(1,char(26));file_transfer_=false;continue;
  }
  if(byte==13){carriage_return_=true;continue;}
  if(byte==10){carriage_return_=false;if(!valid_utf8_text(line_))return Result<std::vector<std::string>>::failure(error("malformed_response","Invalid UTF-8 protocol text"));lines.push_back(std::move(line_));line_.clear();continue;}
  if((byte<32&&byte!=9)||byte==127)return Result<std::vector<std::string>>::failure(error("malformed_response","Protocol control byte rejected"));
  if(line_.size()>=max_line_)return Result<std::vector<std::string>>::failure(error("line_too_long","Protocol line byte bound exceeded"));
  line_+=static_cast<char>(byte);
 }
 pending_.erase(pending_.begin(),pending_.begin()+consumed);return Result<std::vector<std::string>>::success(std::move(lines));
}
}
