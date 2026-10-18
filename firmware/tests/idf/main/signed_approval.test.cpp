// Real target mbedTLS, no flash writes or provisioning. Public vector was signed
// independently with Python cryptography over this literal UTF-8 transcript:
// smoothie-control-firmware-v1\ntest-only-profile\ntest-only\n1.2.3\n
// aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n512\n1\n1\n
#include "sc_platform/update_trust.hpp"
#include "signed_approval_vector.hpp"
#include <cstring>
#include <unity.h>
using namespace smoothie_control::platform;
TEST_CASE("target mbedTLS authenticates approval and revokes changed fields", "[platform][trust]") {
    BoardProfile board;board.complete=true;board.id="test-only-profile";
    FirmwareApproval approval;approval.board_profile=board.id;approval.project_name="test-only";approval.version="1.2.3";approval.image_digest=std::string(64,'a');approval.image_bytes=512;
    approval.signature.assign(std::begin(TEST_APPROVAL_SIGNATURE),std::end(TEST_APPROVAL_SIGNATURE));
    SignedFirmwareTrust trust(TEST_PUBLISHER_PUBLIC_KEY);
    TEST_ASSERT_TRUE(trust.approve(approval,board).ok());
    esp_partition_t partition{};partition.size=8192;esp_app_desc_t descriptor{};
    std::strcpy(descriptor.project_name,"test-only");std::strcpy(descriptor.version,"1.2.3");
    TEST_ASSERT_TRUE(trust.verify(&partition,approval.image_digest,512,descriptor).ok());
    for(unsigned mutation=0;mutation<8;++mutation){
        auto changed=approval;
        switch(mutation){
        case 0:changed.version="1.2.4";break;
        case 1:changed.project_name="different";break;
        case 2:changed.image_digest[0]='b';break;
        case 3:++changed.image_bytes;break;
        case 4:changed.signature[0]^=1;break;
        case 5:changed.settings_version=2;break;
        case 6:changed.content_contract_version=2;break;
        case 7:changed.board_profile="other-board";break;
        }
        TEST_ASSERT_TRUE(trust.approve(approval,board).ok());
        TEST_ASSERT_FALSE(trust.approve(changed,board).ok());
        TEST_ASSERT_FALSE(trust.verify(&partition,approval.image_digest,512,descriptor).ok());
    }
    TEST_ASSERT_TRUE(trust.approve(approval,board).ok());trust.clear();
    TEST_ASSERT_FALSE(trust.verify(&partition,approval.image_digest,512,descriptor).ok());
}
