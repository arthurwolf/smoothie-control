#pragma once
#include <cstdint>
#include <vector>
// Varint primitives shared by the binary component registry (SCRG, registry_binary.cpp) and the screen pack codec
// (SCPK, plan Task 3.1). Unsigned LEB128: seven bits per byte, low bits first, high bit set on every byte but the last.
// Readers are bounds checked and reject encodings longer than 64 bits; nothing here allocates except the writer.
namespace smoothie_control::detail {
/** Reads one unsigned varint from [cursor,end) and advances `cursor`; false when truncated or wider than 64 bits. */
inline bool read_varint(const std::uint8_t*& cursor,const std::uint8_t* end,std::uint64_t& value){
 value=0;
 for(unsigned shift=0;shift<64;shift+=7){
  if(cursor>=end)return false;
  const std::uint8_t byte=*cursor++;
  // The tenth byte may only carry the single remaining bit.
  if(shift==63&&byte>1)return false;
  value|=std::uint64_t(byte&0x7F)<<shift;
  if((byte&0x80)==0)return true;
 }
 return false;}
/** Appends one unsigned varint. */
inline void write_varint(std::vector<std::uint8_t>& out,std::uint64_t value){
 do{std::uint8_t byte=std::uint8_t(value&0x7F);value>>=7;if(value)byte|=0x80;out.push_back(byte);}while(value);}
/** Zigzag mapping of signed integers onto unsigned ones (0,-1,1,-2,... -> 0,1,2,3,...). */
inline std::uint64_t zigzag_encode(std::int64_t value){return (std::uint64_t(value)<<1)^std::uint64_t(value<0?-1:0);}
inline std::int64_t zigzag_decode(std::uint64_t value){return std::int64_t(value>>1)^-std::int64_t(value&1);}
/** Capacity to reserve for `count` elements announced by untrusted bytes. A count checked against the bytes left can still
 *  ask for (bytes left) x sizeof(element) per nesting level; reserving at most `cap` lets the container grow only as
 *  elements actually decode, so memory stays proportional to the input. */
inline std::size_t bounded_reserve(std::uint64_t count,std::size_t cap=64){return count<cap?std::size_t(count):cap;}
/** Little-endian u32 at `bytes` (no alignment requirement). */
inline std::uint32_t read_u32_le(const std::uint8_t* bytes){
 return std::uint32_t(bytes[0])|std::uint32_t(bytes[1])<<8|std::uint32_t(bytes[2])<<16|std::uint32_t(bytes[3])<<24;}
}
