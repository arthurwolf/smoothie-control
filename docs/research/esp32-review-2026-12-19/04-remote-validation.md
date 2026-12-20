# Distinguishing tests from artifact return, 2026-12-19

I compared three completed ni-build ARM jobs with the installed arm_gcc_whole_job.py dispatcher. The dispatcher checks the working snapshot after a successful command and rejects more than 512 MiB of new files. Its failure path uses the same generic message for failures before and after the command. The specific error and the actual test output establish which case occurred.

| Observed job | Dispatcher log bytes | Receipt bytes | Outcome |
| --- | ---: | ---: | --- |
| Initial navigation check | 779 | 488,581 | Shared engine warning stopped compilation |
| Six storage suites with intermediate objects | 798 | 43,606 | All suites passed, output exceeded return cap |
| Six storage suites after dropping intermediates | 1,301 | 44,291 | All suites passed and dispatcher exited successfully |

The client checks the remote identity and inventory, verifies returned artifacts, writes the receipt directly, emits a receipt event, then attempts remote cleanup. Reading the receipt as soon as its path exists risks observing a partial JSON document. The completed receipt event contains the job identity and exit code. Use that event to report execution independently of cleanup. Require a matching submission and an integer exit code. Ignore incomplete lines and unrelated jobs.

The probe should prefer a final state over process liveness. If a running owner disappears, re-read the final state before reporting a missing process. Record Linux process start time alongside boot identity and the process number so a recycled number cannot extend the wait. Missing startup evidence must remain unknown. A launcher's existence alone cannot prove that the remote compiler is running.
