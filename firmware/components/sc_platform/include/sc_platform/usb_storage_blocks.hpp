#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <climits>
#include <memory>
#include <new>
namespace smoothie_control::platform::usb_blocks {
enum class HostMode { preserve, read_only, writable };
struct HostAccess {
    bool host=false;
    bool writable=true;
    bool compatible(bool claim, HostMode mode) const {
        return !claim || !host || mode==HostMode::preserve || writable==(mode==HostMode::writable);
    }
    void commit(bool claim, HostMode mode) {
        host=claim;
        if(claim && mode!=HostMode::preserve)writable=mode==HostMode::writable;
    }
};
inline bool range(uint32_t blocks,uint32_t lba,uint32_t offset,uint32_t bytes,uint64_t& start) {
    start=uint64_t(lba)*512+offset;
    return offset<512 && bytes<=uint32_t(INT32_MAX) && start<=uint64_t(blocks)*512 && bytes<=uint64_t(blocks)*512-start;
}
// Shared by real SD/flash writes and host fault-injection tests. Read the whole
// physical erase unit before modifying it; preserve all neighbouring bytes.
// A failed multi-unit write can have a committed prefix, as with physical disks.
template<class Read,class Write>
int32_t write(bool writable,uint32_t blocks,uint32_t lba,uint32_t offset,const uint8_t* data,uint32_t bytes,size_t unit,Read read,Write write_unit) {
    if(!writable)return -1;
    uint64_t at=0;
    if((!data && bytes) || !range(blocks,lba,offset,bytes,at) || !unit || unit>4096 || unit%512)return -1;
    std::unique_ptr<uint8_t[]> sector(new(std::nothrow) uint8_t[unit]);
    if(!sector)return -1;
    uint32_t done=0;
    while(done<bytes) {
        size_t within=at%unit,n=std::min<size_t>(unit-within,bytes-done);uint64_t base=at-within;
        if(base+unit>uint64_t(blocks)*512 || !read(base,sector.get(),unit))return -1;
        memcpy(sector.get()+within,data+done,n);
        if(!write_unit(base,sector.get(),unit))return -1;
        done+=n;at+=n;
    }
    return int32_t(bytes);
}
}
