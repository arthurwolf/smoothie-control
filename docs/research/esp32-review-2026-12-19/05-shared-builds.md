# Keeping screen test builds small, 2026-12-19

Four sanitizer executables use the same C++ engine. Keep them in one make invocation so each shared object has one producer. The compiler service and background checker do not link the loader. The screen source does. Preserve those distinctions so an accidental dependency can still fail at link time.

[GNU Make manual, sections 4.9, 5.5 and 10.4](https://www.gnu.org/software/make/manual/make.pdf#page=48) distinguishes two lifetimes. Marking objects intermediate lets make discard generated intermediates when they are no longer needed. Deletion on error covers a different case. When a recipe changes its output and exits unsuccessfully, the target could look current on a subsequent invocation. Enable deletion on error for the test makefile. It cannot remove a successfully linked executable whose test fails later in the shell.

The host runner already knows which four executables it requested. Use that exact array for cleanup after all four tests pass. Leave individual binaries and failed test evidence available. Preserve the shell's immediate exit on a failed test. The tests use a fresh remote snapshot, so intermediate files should stay within one invocation. Reusing the directory across revisions would require header dependency tracking.

The grouped run passed with receipt 227be5503eb64256a7fa0054e8c24f47 before this cleanup review. That receipt covers successful linking and execution. It does not exercise a failed link. The return limit and observed failure are recorded in [the dispatcher notes](04-remote-validation.md).

A separate inventory check found that only screen_source.test.cpp opens themes/light.yaml directly. All four include content_store_fakes.hpp. Keep the fixture in the grouped snapshot. Further splitting the source list between Python and Make would duplicate the link graph for little saving.
