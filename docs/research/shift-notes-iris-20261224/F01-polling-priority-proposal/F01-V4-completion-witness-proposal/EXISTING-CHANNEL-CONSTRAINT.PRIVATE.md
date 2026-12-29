# Exact frozen source: no independent named playback channel

## Outcome

V3 proved that prioritizing named progress and then real-time status can produce the initial typed Running witness, but the next ordinary M27 is delayed by the firmware queue. V3 later failed the strict Complete gate. Keeping the private R3 diagnostic witness isolated is necessary; no existing normal channel can safely supply authoritative job identity and named terminal completion across the observed file-reader lifetime and planner drain.

Source custody: exact pinned public firmware commit e9eef522aa4bae253027f2ac36e247e20b4e362c files in the sibling F01-V3-status-evidence-source directory. Actual SHA256:
- Player.cpp c3e2e8aeb16dffd4e6482082f4324dfae3cd6687b5131275b4b6b23dfe9339f5
- Consoles.cpp d16be0a461d60f599433ab1e66f467855a4b9b41f38178879fe05ad56e819c4b
- CommandShell.cpp b9504495c662f2dc73d8dd51ca92c972b281f7f3f1ac0d03d40c6b3a5d78a1de
- Robot.cpp 7452d0dedb12ff29934591f074d68cea9cb651798d065996a49181c472a72090
- web_socket.cpp 4c96913282abdbf0df2a36180460bf7c26156e1614d37cbdf0caab4ac13b20db

Frozen V3 protocol gcode_serializer.cpp SHA605151fc8590bb4b4d8eafcf94c492d5bd8a9f6ab58837971d100ea258d979ec; response_assembler.cpp SHA60b76335baedcba04a534a2a9bcfddd119e50399b1ab9418138bcf50a580e647. See SOURCE-BOUNDARY.PRIVATE.md for full frozen service/telemetry/scheduler hashes.

## Exact contrary evidence

- Consoles.cpp 275–359: ordinary newline commands enter send_message_queue; only '?' (318–319) and '$I'/'$S' (334–346) enter the separate instant-query ring. '$X' is an unlock path, not a query and not applicable. Consoles.cpp 562–582 and 669–682: instant query handling still runs in command thread, in safe_sleep or after current dispatch yields; even '?' is not guaranteed during non-yielding command.
- CommandShell.cpp 644–666: '$S' switch poll only returns named switch state ('switch ... is ...'). 928–944: '$I'/'$G' group/modal response, no playback or file name. Neither is a source of named job evidence.
- Robot.cpp 2414–2443: '?' actual mode distinguishes Alarm, Home, Hold and conveyor Idle/Run. 2547–2561: optional '|SD:elapsed,percent' appended only when Player::request("is_playing") says playing. No filename, generation, job identity, terminal marker or proof of completion. The bracket parser's current V3 status_realtime branch intentionally updates only mode freshness and revokes coordinate authority; no parsing of SD to invent name.
- Player.cpp 337–388: progress emits filename only if playing_file and file_size>0. Paused returns byte count; not playing returns nameless Not currently playing. M27 lines209–211 delegates to same handler using byte-mode. Ordinary progress and M27 share queue with machine planner traffic.
- Player.cpp 559–570: parser thread clears playing_file, filename, counters, handler and sets play_thread_exited at EOF. 470–481: cleanup sends nameless Done printing file, not a typed, named planner completion. 575–602: internal is_playing exposes boolean/elapsed/percent, not filename; get_progress is TODO. Neither is a usable independent public named channel.
- web_socket.cpp 328 onwards: decoded command payload is fed through the same process_command_buffer. A second socket or transport still feeds same queued dispatcher and creates response-ownership hazards. No concurrent socket/query workaround proposed.
- Frozen Control machine_service.cpp 615–640: single active arbiter, due query blocked until prior response terminal; before due calculation telemetry_.stale retires identity on timeout. PollingScheduler automatic V3 order named, status-only, M27. Exact V3 actual wire observed M27 blocked 38s while Player completed; status-only and named evidence stale long before nameless Done. Defer M27 alone is insufficient: repeated ordinary named progress may block; even if it returns, after file-reader EOF it truthfully reports Not currently playing. Repeated '?' can provide true machine mode but does not renew named job evidence. Preserving a stale named observation as current would violate the guard.

## Needed source-owner decision (not implemented)

A firmware-side contract would need an independently observable, typed job lifecycle whose correlation survives parser EOF until the exact submitted job's actual terminal event, with appropriate abort/restart/session invalidation and an explicit distinction between file-reader end and planner drain. Identity-bearing terminal evidence must be produced by the firmware, not inferred from a retained UI name, file reader exit, absence of SD, fresh generic Idle, or host simulation quiet. Existing normal queue/response semantics, alarms and physical controller behavior require independent design and qualification before any such interface change. No proposed product patch, build or physical operation in this review. Separate existing buffered test modes are not a substitute for the current strict Reference gate.

V4 R3 remains a private diagnostic correlation witness; it is not the missing firmware protocol, not a reason to change the original acceptance gate, and not a public Complete publication source.
