#pragma once

#include <smoothie_control/contracts.hpp>
#include <functional>
#include <string>
#include <string_view>

namespace smoothie_control::linux_host {

inline constexpr std::size_t max_program_bytes = 8 * 1024 * 1024;

struct V2StagingResult {
    // May name a partial remote file when verified is false.
    std::string remote_path;
    std::string error;
    bool verified = false;
    std::string verified_origin{};
};

bool verify_v2_installation_file(const std::string& origin, const std::string& installation_id,
                                 const std::function<bool()>& still_current);

// Recheck the reviewed size and digest under the generated published name.
bool verify_v2_published_program_digest(const std::string& origin, const std::string& path,
                                        std::size_t reviewed_size, std::string_view reviewed_sha256,
                                        const std::function<bool()>& still_current);

// Retain cancellation throughout the operation, but require a recent idle
// observation specifically at each transition to writing controller storage.
struct V2WriteChecks {
    std::function<bool()> current;
    std::function<bool()> idle_fresh;
    std::function<void(std::size_t)> sent_bytes{};
};

// Run on a transfer worker with exclusive authorization for this verified
// controller. The callback must become false if cancellation or authorization
// loss is observed. This operation only stages under the firmware HTTP root.
V2StagingResult stage_v2_program(const std::string& http_origin, const Bytes& reviewed_bytes,
                                 const V2WriteChecks& checks);

// Requires the same exclusive, verified controller authorization as staging.
// The returned path may exist after an uncertain result. Never replay a rename.
V2StagingResult publish_v2_program(const std::string& http_origin, const V2StagingResult& staged,
                                   const Bytes& reviewed_bytes, const V2WriteChecks& checks);

}
