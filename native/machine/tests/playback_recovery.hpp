#pragma once

// The harness returns wire effects as data. It has no controller transport.
void playback_recovery_tests() {
    using K = MachineIntent::Kind;
    using Generation = MachineProfile::Generation;
    for (auto generation : {Generation::v1, Generation::v2}) {
        for (auto action : {K::job_start, K::job_resume}) {
            for (const std::string fault : {"replacement", "lost reply", "revoked"}) {
                Harness player(generation, true);
                const auto link = player.open();
                auto select = intent(K::job_select);
                select.path = "/sd/reviewed.nc";
                auto reviewed = request(1, select);
                reviewed.expected_opened_bytes = 100;
                check(writes(player.dispatch(MachineRequestEvent{reviewed})) ==
                      std::vector<std::string>{"M23 reviewed.nc\n"}, "Missing reviewed selection");
                const auto opened = completions(player.data(link, "File opened:reviewed.nc Size:100\nFile selected\nok\n"));
                check(opened.size() == 1 && opened[0].result.ok, "Reviewed selection failed");
                if (action == K::job_resume) {
                    player.send(2, intent(K::query, "job_time"));
                    player.data(link, "file: /sd/reviewed.nc, 20 % complete, elapsed time: 00:00:10\nok\n");
                    check(writes(player.send(3, intent(K::job_pause))) ==
                          std::vector<std::string>{"M25\n"}, "Missing Pause before Resume");
                    player.data(link, "ok\n");
                    player.send(4, intent(K::query, "job_time"));
                    player.data(link, "SD print is paused at 20/100\nok\n");
                }
                auto play = intent(action);
                if (action == K::job_start) play.path = select.path;
                if (fault != "lost reply") {
                    const bool replacement = fault == "replacement";
                    const auto query = intent(K::query, replacement ? "job_time" : "temperature");
                    check(!writes(player.send(5, query)).empty(), "Missing observation before playback");
                    const auto queued = player.send(6, play);
                    check(writes(queued).empty() && completions(queued).empty(), "Playback was not queued");
                    if (!replacement) player.authority.allowed = false;
                    const auto result = player.data(link, replacement ?
                        "file: /sd/other.nc, 1 % complete, elapsed time: 00:00:01\nok\n" : "T:20 /0\nok\n");
                    const auto done = completions(result);
                    check(writes(result).empty() && std::any_of(done.begin(), done.end(), [](const auto& reply) {
                        return reply.key.request_id == 6 && !reply.result.ok &&
                               reply.delivery_state == DeliveryState::not_sent;
                    }), "Playback escaped after replacement or revocation");
                    continue;
                }
                const auto sent = player.send(6, play);
                check(writes(sent) == std::vector<std::string>{"M24\n"}, "Expected one playback command");
                for (const auto& effect : sent) {
                    if (const auto* wire = std::get_if<WriteBytes>(&effect))
                        player.dispatch(TransportWriteCompleted{wire->key, wire->bytes.size(),
                                        DeliveryState::sent_unacknowledged}, 2);
                }
                const auto timeout = player.dispatch(Tick{}, 103);
                const auto done = completions(timeout);
                check(closes(timeout) && writes(timeout).empty() && done.size() == 1 &&
                      done[0].key.request_id == 6 && !done[0].result.ok &&
                      done[0].result.error.code == "outcome_unknown" &&
                      done[0].delivery_state == DeliveryState::sent_unacknowledged,
                      "Unanswered playback command did not retire the connection as uncertain");
                const auto late = player.data(link, "ok\nDone printing file\n", 104);
                check(writes(late).empty() && completions(late).empty(), "Late playback reply reopened the request");
                check(writes(player.send(7, play, 105)).empty(), "Playback repeated after lost reply");
            }
        }
    }
}
