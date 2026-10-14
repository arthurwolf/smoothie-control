// Real signature verification around the production approval transcript.
// Ephemeral test-only RSA keys stay in memory and never become provisioning.
#include "sc_platform/update_trust.hpp"
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <cstring>
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
struct TestKey {
    EVP_PKEY* key=nullptr;
    TestKey(){EVP_PKEY_CTX* context=EVP_PKEY_CTX_new_id(EVP_PKEY_RSA,nullptr);CHECK(context);CHECK(EVP_PKEY_keygen_init(context)>0);CHECK(EVP_PKEY_CTX_set_rsa_keygen_bits(context,2048)>0);CHECK(EVP_PKEY_keygen(context,&key)>0);EVP_PKEY_CTX_free(context);}
    ~TestKey(){EVP_PKEY_free(key);}
    std::string public_pem(){BIO* bio=BIO_new(BIO_s_mem());CHECK(PEM_write_bio_PUBKEY(bio,key)==1);char* data=nullptr;auto size=BIO_get_mem_data(bio,&data);std::string value(data,size);BIO_free(bio);return value;}
    Bytes sign(const std::string& transcript){EVP_MD_CTX* context=EVP_MD_CTX_new();CHECK(context);CHECK(EVP_DigestSignInit(context,nullptr,EVP_sha256(),nullptr,key)==1);size_t size=0;CHECK(EVP_DigestSign(context,nullptr,&size,reinterpret_cast<const uint8_t*>(transcript.data()),transcript.size())==1);Bytes out(size);CHECK(EVP_DigestSign(context,out.data(),&size,reinterpret_cast<const uint8_t*>(transcript.data()),transcript.size())==1);out.resize(size);EVP_MD_CTX_free(context);return out;}
};
int main(){
    TestKey publisher;TestKey stranger;BoardProfile board;board.complete=true;board.id="test-only-profile";
    FirmwareApproval approval;approval.board_profile=board.id;approval.project_name="test-only";approval.version="1.2.3";approval.image_digest=std::string(64,'a');approval.image_bytes=512;
    // Independent literal transcript fixes the signed field order/encoding.
    approval.signature=publisher.sign("smoothie-control-firmware-v1\ntest-only-profile\ntest-only\n1.2.3\n"+std::string(64,'a')+"\n512\n1\n1\n");
    SignedFirmwareTrust trust(publisher.public_pem());CHECK(trust.approve(approval,board).ok());esp_partition_t partition{0x20000,8192};esp_app_desc_t descriptor{};std::strcpy(descriptor.project_name,"test-only");std::strcpy(descriptor.version,"1.2.3");
    CHECK(trust.verify(&partition,approval.image_digest,512,descriptor).ok());
    CHECK(!trust.verify(nullptr,approval.image_digest,512,descriptor).ok());CHECK(!trust.verify(&partition,std::string(64,'b'),512,descriptor).ok());CHECK(!trust.verify(&partition,approval.image_digest,513,descriptor).ok());
    auto incompatible=descriptor;std::memset(incompatible.version,'x',sizeof(incompatible.version));CHECK(!trust.verify(&partition,approval.image_digest,512,incompatible).ok());
    for(unsigned mutation=0;mutation<8;++mutation){auto changed=approval;switch(mutation){case 0:changed.version="1.2.4";break;case 1:changed.project_name="different";break;case 2:changed.image_digest[0]='b';break;case 3:++changed.image_bytes;break;case 4:changed.signature[0]^=1;break;case 5:changed.settings_version=2;break;case 6:changed.content_contract_version=2;break;case 7:changed.board_profile="other-board";break;}
        CHECK(trust.approve(approval,board).ok());CHECK(!trust.approve(changed,board).ok());CHECK(!trust.verify(&partition,approval.image_digest,512,descriptor).ok());}
    SignedFirmwareTrust wrong_key(stranger.public_pem());CHECK(wrong_key.approve(approval,board).code=="firmware_signature_failed");
    SignedFirmwareTrust unconfigured("");CHECK(unconfigured.approve(approval,board).code=="firmware_trust_unavailable");
    auto invalid=approval;invalid.image_digest[0]='A';CHECK(trust.approve(invalid,board).code=="firmware_digest_invalid");invalid=approval;invalid.project_name="line\nbreak";CHECK(!trust.approve(invalid,board).ok());
    CHECK(trust.approve(approval,board).ok());trust.clear();CHECK(!trust.verify(&partition,approval.image_digest,512,descriptor).ok());
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_signed_approval\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
