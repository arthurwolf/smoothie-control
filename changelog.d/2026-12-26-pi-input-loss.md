### Fixed

- After a Pi restart, Programs on this Pi flags an unconfirmed upload or file selection. Check controller storage and playback before reviewing a program again.
- The Pi preserves a damaged interface choice and checks the destination before saving a replacement.

- Losing a Raspberry Pi input device during program transfer or selection now prompts you to check controller storage and review the program again. A delayed result can no longer restore selection permission.
- The Raspberry Pi rechecks the age of a Pause or software Stop button press when authorizing the command.
- A quick Disconnect followed by Connect now closes the old controller session before checking the controller identity again.
- Disconnect clears the verified controller label and travel comparison as soon as the panel accepts the request.
- Program transfer now rejects conflicting playback reports and out-of-order idle checks.
- Refresh and Review stay disabled while the Pi sends or selects a program. Leaving the page during the request keeps a warning to check controller storage when you return.
- A delayed upload or rename requires a new review if its idle check expires before writing.
