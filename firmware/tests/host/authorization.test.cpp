#include "sc_platform/authorization.hpp"
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
#if defined(CONFIG_SC_S3_USB_LOCAL_ONLY) && CONFIG_SC_S3_USB_LOCAL_ONLY
int main(){
    Origin owner;owner.service=Origin::Service::core;owner.session_id=10;
    MachineIntent query;query.kind=MachineIntent::Kind::refresh_status;
    MachineIntent mutation;mutation.kind=MachineIntent::Kind::jog;mutation.axis="x";mutation.delta=1;
    Authorization before_confirmation;
    before_confirmation.configure(true,true,true);
    CHECK(!before_confirmation.mint(owner,query,0).ok);
    CHECK(!before_confirmation.mint(owner,mutation,0).ok);
    before_confirmation.shutdown();
    before_confirmation.configure(true,true,true);
    CHECK(!before_confirmation.mint(owner,query,1).ok);
    Authorization after_reboot;
    after_reboot.configure(true,true,true);
    CHECK(!after_reboot.mint(owner,query,1).ok);
    CHECK(!after_reboot.mint(owner,mutation,1).ok);
    std::cout<<"{\"type\":\"result\",\"suite\":\"local_only_machine_denial\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
#else
int main(){Authorization authority;Origin owner;owner.service=Origin::Service::core;owner.session_id=10;owner.screen_instance_id=20;owner.node_id="button";MachineIntent query;query.kind=MachineIntent::Kind::refresh_status;MachineIntent mutation;mutation.kind=MachineIntent::Kind::jog;mutation.axis="x";mutation.delta=1;
    CHECK(!authority.mint(owner,query,0).ok);authority.configure(true,false,false);CHECK(!authority.mint(owner,mutation,0).ok);
    auto grant=authority.mint(owner,query,100);CHECK(grant.ok);CHECK(authority.authorize(grant.value,owner,query,100).value.allowed);CHECK(authority.authorize(grant.value,owner,query,30099).value.allowed);CHECK(!authority.authorize(grant.value,owner,query,30100).value.allowed);
    auto impostor=owner;impostor.node_id="other";CHECK(!authority.authorize(grant.value,impostor,query,101).value.allowed);impostor=owner;impostor.screen_instance_id=21;CHECK(!authority.authorize(grant.value,impostor,query,101).value.allowed);impostor=owner;impostor.plugin_id="other";CHECK(!authority.authorize(grant.value,impostor,query,101).value.allowed);impostor=owner;impostor.service=Origin::Service::plugin;CHECK(!authority.authorize(grant.value,impostor,query,101).value.allowed);CHECK(!authority.authorize(grant.value,owner,mutation,101).value.allowed);
    authority.revoke_screen(10,21);CHECK(authority.authorize(grant.value,owner,query,101).value.allowed);authority.revoke_screen(10,20);CHECK(!authority.authorize(grant.value,owner,query,101).value.allowed);
    authority.configure(true,true,true);grant=authority.mint(owner,mutation,100);CHECK(grant.ok);CHECK(authority.authorize(grant.value,owner,mutation,101).value.allowed);
    auto changed=mutation;changed.delta=2;CHECK(!authority.authorize(grant.value,owner,changed,101).value.allowed);authority.configure(true,false,true);CHECK(!authority.authorize(grant.value,owner,mutation,101).value.allowed);
    authority.configure(true,true,true);auto console=mutation;console.kind=MachineIntent::Kind::console_command;console.text="test-only";auto console_grant=authority.mint(owner,console,100);CHECK(console_grant.ok);authority.configure(true,true,false);CHECK(!authority.authorize(console_grant.value,owner,console,101).value.allowed);
    MachineIntent unlock; unlock.kind=MachineIntent::Kind::unlock;
    authority.configure(true,true,false); CHECK(!authority.mint(owner,unlock,100).ok);
    authority.configure(true,false,true); CHECK(!authority.mint(owner,unlock,100).ok);
    authority.configure(true,true,true); auto unlock_grant=authority.mint(owner,unlock,100); CHECK(unlock_grant.ok);
    CHECK(authority.authorize(unlock_grant.value,owner,unlock,101).value.allowed);
    authority.configure(true,true,false); CHECK(!authority.authorize(unlock_grant.value,owner,unlock,101).value.allowed);
    authority.configure(true,false,true); CHECK(!authority.authorize(unlock_grant.value,owner,unlock,101).value.allowed);
    authority.configure(true,true,true);
    authority.revoke_owner(Origin::Service::core,10);CHECK(!authority.authorize(grant.value,owner,mutation,101).value.allowed);
    grant=authority.mint(owner,query,100);CHECK(grant.ok);authority.shutdown();authority.configure(true,true,true);CHECK(!authority.authorize(grant.value,owner,query,101).value.allowed);
    for(unsigned i=0;i<128;++i)CHECK(authority.mint(owner,query,100).ok);CHECK(!authority.mint(owner,query,100).ok);CHECK(authority.mint(owner,query,30100).ok);
    // Entropy failure must never return a reference to an existing grant.
    authority.shutdown();authority.configure(true,true,true);host_repeat_entropy=true;auto first=authority.mint(owner,query,100);CHECK(first.ok);auto collision=authority.mint(impostor,query,100);CHECK(!collision.ok);CHECK(authority.authorize(first.value,owner,query,101).value.allowed);
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_authorization\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
#endif
