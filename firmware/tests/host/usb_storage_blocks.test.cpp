#include "sc_platform/usb_storage_blocks.hpp"
#include <array>
#include <cassert>
#include <iostream>
using namespace smoothie_control::platform;
int main() {
    usb_blocks::HostAccess access;
    using usb_blocks::HostMode;
    assert(access.compatible(true,HostMode::read_only));
    access.commit(true,HostMode::read_only);
    assert(access.host && !access.writable);
    assert(!access.compatible(true,HostMode::writable));
    assert(access.compatible(true,HostMode::preserve));
    access.commit(false,HostMode::preserve);
    assert(!access.host && !access.writable);
    access.commit(true,HostMode::preserve);
    assert(access.host && !access.writable);
    access.commit(false,HostMode::preserve);
    assert(access.compatible(true,HostMode::writable));
    access.commit(true,HostMode::writable);
    assert(access.host && access.writable);
    uint64_t at=0;
    assert(usb_blocks::range(16,15,511,1,at) && at==8191);
    assert(!usb_blocks::range(16,15,511,2,at));
    assert(!usb_blocks::range(16,0,512,1,at));
    assert(!usb_blocks::range(16,UINT32_MAX,0,512,at));
    assert(!usb_blocks::range(UINT32_MAX,0,0,UINT32_MAX,at));
    std::array<uint8_t,8192> disk;disk.fill(0x35);
    std::array<uint8_t,700> data;data.fill(0x7a);
    unsigned reads=0,writes=0;
    auto read=[&](uint64_t base,void* out,size_t n){++reads;memcpy(out,disk.data()+base,n);return true;};
    auto write=[&](uint64_t base,const void* input,size_t n){++writes;memcpy(disk.data()+base,input,n);return true;};
    // A host write against a read-only handoff must not reach either disk callback.
    assert(usb_blocks::write(false,16,7,400,data.data(),data.size(),4096,read,write)==-1);
    assert(reads==0 && writes==0);
    for(auto byte:disk)assert(byte==0x35);
    assert(usb_blocks::write(true,16,7,400,data.data(),data.size(),4096,read,write)==700);
    assert(reads==2 && writes==2);
    for(size_t i=0;i<disk.size();++i)assert(disk[i]==(i>=3984 && i<4684?0x7a:0x35));
    reads=writes=0;
    assert(usb_blocks::write(true,16,15,511,data.data(),2,4096,read,write)==-1);
    assert(reads==0 && writes==0);
    assert(usb_blocks::write(true,16,0,0,nullptr,1,4096,read,write)==-1);
    assert(usb_blocks::write(true,16,0,0,data.data(),1,1023,read,write)==-1);
    auto fail_read=[](uint64_t,void*,size_t){return false;};
    assert(usb_blocks::write(true,16,0,0,data.data(),1,4096,fail_read,write)==-1);
    assert(writes==0);
    auto fail_write=[](uint64_t,const void*,size_t){return false;};
    assert(usb_blocks::write(true,16,0,0,data.data(),1,512,read,fail_write)==-1);
    assert(disk[0]==0x35);
    std::cout<<"USB storage bounds, neighbouring-sector preservation, and I/O failure regressions passed\n";
}
