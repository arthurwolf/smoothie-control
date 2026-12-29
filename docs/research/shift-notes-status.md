# Shift notes: what was done for each note

Covers the 242 notes in `shift-notes.html`: 195 in the morning chapter and 47 in the afternoon chapter. Notes that describe behaviour worth keeping are listed as fixed when the current screens still behave that way.

- **Fixed:** the problem is gone in every interface family and size that shares the screen or control.
- **Decided:** the behaviour stays, for the reason given in the row.

How it was checked: the screens were generated again, compiled (942 of 942 documents) and rendered in the web app against a simulated controller. The pictures were looked at for the display size in the note and for the other sizes where the layout differs (round 360, square 480, 800×480, 1024×600, bar 640×172, 256×144, portrait 172×640 and 480×800). The final run took 2,917 page views in 171 groups covering every interface set and the printer demo, and measured every button caption: none is cut or wraps outside its button, apart from the demo job's "Stop…" caption, whose ellipsis is intended (it opens a confirmation). Pages whose shared layout changed were also looked at for regressions at other sizes it serves (for example the printer demo at 480×480 keeps its symbols, absolute move keeps one footer row on wide displays and the demo absolute move at 480×480 keeps Back and XY); the automatic caption check covers every page at every listed size, but not every page was compared picture by picture with its earlier version. The caption check does not detect a whole button clipped out of its row: one such case (Stop on the universal-small absolute move at 172×640) was found afterwards, fixed and re-rendered in 20 views; that page with Go visible was not rendered. No physical display was flashed and no machine was connected.

## Morning chapter

| Note | Title | Result | What the interface does now |
|---|---|---|---|
| 1 | A message moves the entire panel | Fixed | Messages sit over reserved space and no longer move the panel or cover Back and Stop. Each stays on the screen it belongs to and can be dismissed. |
| 2 | The message is written for a developer | Fixed | Developer wording replaced by the request and its result. |
| 3 | Refresh has a focus ring but no visible progress | Fixed | Refresh shows Checking…, then the result, No reply or Not sent. |
| 4 | Reference turns into Home | Fixed | Reference axes is the name on every route. Home means only the dashboard. |
| 5 | Two almost identical pickers do different jobs | Fixed | One three-column G54 to G59.3 picker in a constant order, with larger codes and the active one marked. |
| 6 | What does X work belong to? | Fixed | Each system page says whether it is the active one and why a reading is missing. |
| 7 | The shortcut always names G54 | Fixed | The origin shortcut names the active system. |
| 8 | Z looks less important | Fixed | Axis buttons share one size and one label style. |
| 9 | An axis-specific promise opens a generic chooser | Fixed | A Z route opens a Z-only page in the active system. Its links are complete. |
| 10 | Material contains no material information | Fixed | The page is called Enclosure everywhere. A missing door reading says No reading. |
| 11 | A dash makes me guess | Fixed | The page is called Enclosure everywhere. A missing door reading says No reading. |
| 12 | Focus status is easy to miss | Fixed | Camera and autofocus limits sit above the actions at readable size. |
| 13 | Map and Exact lose the axis | Fixed | Map, Exact and homing keep the axis they were opened from. Titles name the axis and fine or coarse. |
| 14 | Three names for one destination | Fixed | Files is the name on every route. |
| 15 | An empty list explains no cause | Fixed | Refresh shows Checking…, then the result, No reply or Not sent. |
| 16 | The fallback looks disabled | Fixed | File table with Select and Play per row. The separate path field has a visible edge and acts on its own text only. |
| 17 | First use lands in recovery | Fixed | The first connection shows Connect in view, without recovery text. |
| 18 | Which connection is failing? | Fixed | The form and its hints follow the chosen transport. One current state is shown. |
| 19 | Choose explicitly is an instruction without an object | Fixed | Saved connections name each profile, or say that none exist. |
| 20 | A whole page for one destination | Fixed | A single choice opens directly. The menu appears only when there are several operations. |
| 21 | The highlighted choice is ambiguous | Fixed | Strong fill means one thing: the recommended next action. During a job it moves to Job, which shows the percentage. |
| 22 | The dashboard loses useful context | Fixed | Home fits its readings without cut lines. Large displays use the free area for readings. |
| 23 | I can accumulate a history of the same two screens | Fixed | Re-opening the current page or a sibling adds no Back step. |
| 24 | No alarms reported gets the biggest type | Fixed | Unknown state takes priority over No alarms reported. |
| 25 | Connected twice and still unknown | Fixed | Link, firmware, configuration and panel network have separate named rows, each with its own state. |
| 26 | Three refresh labels in three steps | Fixed | One Refresh label, placed with the data it updates. |
| 27 | Recovery is visually buried | Fixed | Job recovery is a full-size action. |
| 28 | Tool selection adds another visit | Fixed | Tool details are one step from preparation and keep their links beside the tool. |
| 29 | The detail links are separated from their tools | Fixed | Tool details are one step from preparation and keep their links beside the tool. |
| 30 | The destination is just below the fold | Fixed | Rows are whole at the fold, with a scroll mark. |
| 31 | The side title loses its beginning | Fixed | Side titles use a short name that fits. |
| 32 | The clearest axis names occur only after a detour | Fixed | The first lathe movement menu says Radial X and Longitudinal Z. |
| 33 | Back hides an unapplied draft | Fixed | Parent pages show Saved draft. The editor shows one draft and one reported target. |
| 34 | Zero and Unknown describe the same draft | Fixed | Parent pages show Saved draft. The editor shows one draft and one reported target. |
| 35 | Filament preparation offers heat and flow | Fixed | Filament pages name manual loading. Heat and flow are separate, secondary controls. |
| 36 | The temperature field looks like a label | Fixed | Number fields have a visible edge and steps of equal height. On 256×144 the reading cards fit on one line. |
| 37 | Technical metadata creates scrolling | Fixed | Repeated unit metadata removed. |
| 38 | Stale gives no age | Fixed | Stale readings show their age. |
| 39 | A proposed value dominates an unknown reading | Fixed | Current and proposed override sit side by side in percent. |
| 40 | There is a path past the disabled presets with no explanation | Fixed | The reason a preset or Apply is unavailable appears above it on both pages. Until a percentage is chosen, the line says Choose a value. |
| 41 | Precision looks limited to five points | Fixed | Number fields have a visible edge and steps of equal height. On 256×144 the reading cards fit on one line. |
| 42 | Two routes, three meanings | Fixed | Detection has one name and one destination. |
| 43 | The useful result is below four negative rows | Fixed | The machine type and its equipment come first, as words instead of true and false. |
| 44 | True and false compete with their labels | Fixed | The machine type and its equipment come first, as words instead of true and false. |
| 45 | Service tools start on a clipped line | Fixed | Rows are whole at the fold, with a scroll mark. |
| 46 | The preference does not explain its scope | Fixed | The jog step preference names its scope, marks the selected value and is reachable from Motion. |
| 47 | A mode switch behaves like navigation | Fixed | Map, Exact and homing keep the axis they were opened from. Titles name the axis and fine or coarse. |
| 48 | The selected step loses its outline | Fixed | The jog step preference names its scope, marks the selected value and is reachable from Motion. |
| 49 | The service label hides a motion preference | Fixed | The jog step preference names its scope, marks the selected value and is reachable from Motion. |
| 50 | Load media has no media-specific action | Fixed | Media and pen pages name missing registration or pen lift above their buttons. |
| 51 | Pen becomes a numbered tool list | Fixed | Media and pen pages name missing registration or pen lift above their buttons. |
| 52 | Paper coordinates turn into machine terminology | Fixed | Drawing pages use origin and work system names. The complete list is a secondary page. |
| 53 | Large cells, tiny numerals | Fixed | One three-column G54 to G59.3 picker in a constant order, with larger codes and the active one marked. |
| 54 | Three files, only two legible rows | Fixed | File rows stay legible at every size. The selected name stays in the title beside Start. |
| 55 | Highlighting moves the list | Fixed | Selecting marks the row in place. The name is not repeated. |
| 56 | Two different jobs, two checks | Fixed | File table with Select and Play per row. The separate path field has a visible edge and acts on its own text only. |
| 57 | Typing alone leaves the action muted | Fixed | File table with Select and Play per row. The separate path field has a visible edge and acts on its own text only. |
| 58 | A failed selection hides the way out | Fixed | Messages sit over reserved space and no longer move the panel or cover Back and Stop. Each stays on the screen it belongs to and can be dismissed. |
| 59 | Print means three things in one minute | Fixed | Files, Review and Job are separate names for separate pages. |
| 60 | Two almost identical destinations | Fixed | Files, Review and Job are separate names for separate pages. |
| 61 | Ready is stronger than the evidence | Fixed | Ready to start is gone. Missing checks are listed first and Start is disabled until the required ones are known. |
| 62 | The path disappears at cancellation | Fixed | The cancel page names the job, or says that there is none. |
| 63 | The selected name appears four times | Fixed | Selecting marks the row in place. The name is not repeated. |
| 64 | A useful compact layout to preserve | Fixed | File rows stay legible at every size. The selected name stays in the title beside Start. |
| 65 | A percent control turns into raw numbers | Fixed | Fan is edited in percent, with 0–255 second. |
| 66 | Change filament does not lead to a change task | Fixed | Filament pages name manual loading. Heat and flow are separate, secondary controls. |
| 67 | The overview withholds both temperatures | Fixed | The temperature overview shows every heater reading. |
| 68 | Fan is named three times | Fixed | The fan is named once. The mapping appears only with several fans. |
| 69 | Live Z warns about a reading I cannot see | Fixed | The live Z page labels what its reading includes and why it is missing. |
| 70 | The guide opens operational screens | Fixed | Task pages lead to the real pages and lead with Files when there is no job. Empty sections are hidden. |
| 71 | No job still offers a workflow full of actions | Fixed | Task pages lead to the real pages and lead with Files when there is no job. Empty sections are hidden. |
| 72 | Custom is a dead end for a new owner | Fixed | Task pages lead to the real pages and lead with Files when there is no job. Empty sections are hidden. |
| 73 | A status screen devotes most of its space to Menu and Tune | Fixed | Progress, elapsed and remaining time sit together on each size. |
| 74 | Five steps each way | Fixed | Temperature readings on Home open their heater directly. |
| 75 | One short scroll swaps one missing piece for another | Fixed | Home fits its readings without cut lines. Large displays use the free area for readings. |
| 76 | The smallest controls set the value | Fixed | Number fields have a visible edge and steps of equal height. On 256×144 the reading cards fit on one line. |
| 77 | The sidebar highlights unrelated destinations | Fixed | The sidebar appears only where it names the current task, in a constant order. |
| 78 | The larger layout saves only one tap | Fixed | Temperature readings on Home open their heater directly. |
| 79 | The shortcuts move under the finger | Fixed | The sidebar appears only where it names the current task, in a constant order. |
| 80 | Discovery changes the setting | Fixed | Inputs have Auto, On and Off buttons. Each row names its device and the detected state. |
| 81 | Automatic tells me nothing about what was detected | Fixed | Inputs have Auto, On and Off buttons. Each row names its device and the detected state. |
| 82 | The footer changes under my hand | Fixed | Every panel page opened from Settings has Back on the left and Stop on the right, as on machine pages (on the bar, at the right edge). Larger displays start the title with "Panel". |
| 83 | Picking a network produces a wrong-password result | Fixed | Choosing a secured network moves the focus to its password and starts no connection. |
| 84 | Opposite actions have equal weight | Fixed | Connect, Disconnect, Test and Forget have different symbols and weights, and are disabled without a network. |
| 85 | The security legend scrolls away | Fixed | Security is written on each network. The error stays with the details. |
| 86 | The reason and the diagnostic data cannot be read together | Fixed | Security is written on each network. The error stays with the details. |
| 87 | Reduced motion fails on two layouts | Fixed | Reduced motion works where supported. Unavailable gesture rows are collapsed. |
| 88 | Two independent features hide under unavailable gestures | Fixed | Reduced motion works where supported. Unavailable gesture rows are collapsed. |
| 89 | The empty form wastes multiple swipes | Fixed | The gesture form and help show one compact sequence without empty rows or repeats. |
| 90 | A guide repeats one assignment while clipping another | Fixed | The gesture form and help show one compact sequence without empty rows or repeats. |
| 91 | No favorites offers no way forward | Fixed | Empty Favorites names where to add one, in Setup. |
| 92 | A field error follows me out of the form | Fixed | Focus selects the old value, leading zeros are accepted, the range is stated and the error clears on correction. |
| 93 | The default zero creates a trap | Fixed | Focus selects the old value, leading zeros are accepted, the range is stated and the error clears on correction. |
| 94 | Sound is filed under Display | Fixed | The page is called Display and sound on the menu and on itself. |
| 95 | The blank area has room for instructions | Fixed | Display settings use full-width labelled fields. |
| 96 | The fast route and the active fixture diverge | Fixed | The origin shortcut names the active system. |
| 97 | The two origin reviews use different safeguards in their wording | Fixed | Zero pages share one layout. The active system appears above the choices as G55, never as an index. |
| 98 | The detail screen already explains missing coordinates well | Fixed | Each system page says whether it is the active one and why a reading is missing. |
| 99 | The only reliable state disappears on Job | Fixed | Job shows Checking while the first answer is pending, keeps the machine state when the file is unconfirmed and never repeats an acknowledgement as a result. |
| 100 | Connection review scarcely adds information | Fixed | Connection review lists what was checked and what is missing, with Alarms. |
| 101 | The operator has to convert seconds | Fixed | Times read as hours, minutes and seconds. |
| 102 | Receipt and outcome compete | Fixed | Job shows Checking while the first answer is pending, keeps the machine state when the file is unconfirmed and never repeats an acknowledgement as a result. |
| 103 | The first screen promotes browsing during playback | Fixed | Strong fill means one thing: the recommended next action. During a job it moves to Job, which shows the percentage. |
| 104 | A temporary unknown looks like a fault | Fixed | Job shows Checking while the first answer is pending, keeps the machine state when the file is unconfirmed and never repeats an acknowledgement as a result. |
| 105 | Job has no reading beside an active report | Fixed | Job shows Checking while the first answer is pending, keeps the machine state when the file is unconfirmed and never repeats an acknowledgement as a result. |
| 106 | The active sidebar link adds history | Fixed | Re-opening the current page or a sibling adds no Back step. |
| 107 | Three labels for one position question | Fixed | Positions are labelled displayed, machine and work. Reference has one wording, and the endstop reading fits its card. |
| 108 | The interface family determines whether Pause appears | Fixed | Pause follows the same capability rule in every family. |
| 109 | Two swipes to read a time that fits elsewhere | Fixed | The bar shows elapsed, remaining, processed and total together without a swipe. The "Est. left" label lines up on narrow and round displays. |
| 110 | The label fits but the value does not | Fixed | Home fits its readings without cut lines. Large displays use the free area for readings. |
| 111 | The smaller screen is better at comparing times | Fixed | Progress, elapsed and remaining time sit together on each size. |
| 112 | Guidance is one sentence removed from the problem | Fixed | Link, firmware, configuration and panel network have separate named rows, each with its own state. |
| 113 | Configuration and firmware checks have separate outcomes | Fixed | Link, firmware, configuration and panel network have separate named rows, each with its own state. |
| 114 | An orphan Unknown sits between the link and address | Fixed | Link, firmware, configuration and panel network have separate named rows, each with its own state. |
| 115 | Health and Diagnostics split a single investigation | Fixed | Health holds connection, alarms, network, power and inputs. Unsupported inputs are named. |
| 116 | Live inputs gives me four dashes | Fixed | Health holds connection, alarms, network, power and inputs. Unsupported inputs are named. |
| 117 | The underline makes an unavailable reading look interactive | Fixed | Unavailable readings no longer look like links. |
| 118 | The diagnostic path adds another name for detection | Fixed | Detection has one name and one destination. |
| 119 | Commit means two different things to a newcomer | Fixed | Editing steps use no Commit wording. An unfinished value is called a draft. |
| 120 | A read-only question ends in a reconnection form | Fixed | A failed console query stays in the console, which offers Reopen console in place. |
| 121 | Back is the instruction and the missing control | Fixed | A failed console query stays in the console, which offers Reopen console in place. |
| 122 | Down traverses a grid in reading order | Fixed | Arrow keys move to the nearest control in that direction. Drawings are skipped. |
| 123 | A redundant Back makes focus disappear | Fixed | Back on the first screen keeps the focused control visible. |
| 124 | Focus and recommendation look like rival selections | Fixed | Strong fill means one thing: the recommended next action. During a job it moves to Job, which shows the percentage. |
| 125 | The current choice is out of sight | Fixed | The active interface is marked, switching shows Loading with its name and circular descriptions are gone. |
| 126 | The first response resembles focus | Fixed | The active interface is marked, switching shows Loading with its name and circular descriptions are gone. |
| 127 | Descriptions repeat the titles | Fixed | The active interface is marked, switching shows Loading with its name and circular descriptions are gone. |
| 128 | Settings and Setup lead to the same place | Fixed | Settings is one route with one label. |
| 129 | The map is an unexplained blank square | Fixed | Map is offered with the axes it needs. Otherwise it names the missing reading. |
| 130 | Z-only entry also loses the reported fixture | Fixed | A Z route opens a Z-only page in the active system. Its links are complete. |
| 131 | The exact task has the smallest targets | Fixed | The distance field and its action are the largest controls on Exact. |
| 132 | A default zero breaks numeric entry here too | Fixed | Focus selects the old value, leading zeros are accepted, the range is stated and the error clears on correction. |
| 133 | The selected axis does not carry into Exact | Fixed | Map, Exact and homing keep the axis they were opened from. Titles name the axis and fine or coarse. |
| 134 | Map and Move to open the same unavailable plane | Fixed | Map is offered with the axes it needs. Otherwise it names the missing reading. |
| 135 | The dial has tiny labels and unexplained brackets | Fixed | Dial step labels are larger. The selected axis is written out. |
| 136 | Home loses the obvious route to the paused job | Fixed | Home shows the paused print, its percentage and its route. |
| 137 | A new simulation can displace the paused one silently | Fixed | A new simulated print cannot start while one is paused. The confirmation names the paused print and returns to it. Choosing another file no longer renames it. |
| 138 | Advance remains available after reaching 50% | Fixed | The simulation control is disabled at its last step and looks different from job controls. |
| 139 | The demonstration has the clearest file choice | Fixed | The controller file list uses the same file, review and start order as the demonstration. |
| 140 | Two operation choices lead to the same ordered checklist | Fixed | The chooser is a menu of tasks. The job review marks the preparation that was last viewed. The order of the sections is unchanged. |
| 141 | Ready appears before unavailable observations | Fixed | Ready to start is gone. Missing checks are listed first and Start is disabled until the required ones are known. |
| 142 | One reference has two identities | Fixed | Zero pages share one layout. The active system appears above the choices as G55, never as an index. |
| 143 | Change file returns to the old selection | Fixed | Selecting marks the row in place. The name is not repeated. |
| 144 | The permission boundary appears only after a tap | Fixed | A locked panel shows machine controls disabled with the reason. Readings stay usable. |
| 145 | The denial has no recovery context | Fixed | A locked panel shows machine controls disabled with the reason. Readings stay usable. |
| 146 | The target scrolls away while the action stays | Fixed | File rows stay legible at every size. The selected name stays in the title beside Start. |
| 147 | The tiniest footer contains three very different actions | Fixed | File rows stay legible at every size. The selected name stays in the title beside Start. |
| 148 | The most legible row can be the least important one | Fixed | File rows stay legible at every size. The selected name stays in the title beside Start. |
| 149 | Unknown has no subject | Fixed | Probe signal, reference and position are named separately. |
| 150 | Did Refresh finish? | Fixed | Refresh shows Checking…, then the result, No reply or Not sent. |
| 151 | Reference tasks split across siblings | Fixed | Work origin is linked from Probe. |
| 152 | Back has two draft policies | Fixed | The home Z offset draft now survives Back, like the heater and fan drafts, and Home Z offset labels it as a draft. |
| 153 | “Commit” and “apply” sound final twice | Fixed | Editing steps use no Commit wording. An unfinished value is called a draft. |
| 154 | The biggest number comes with a caveat | Fixed | The live Z page labels what its reading includes and why it is missing. |
| 155 | Timing is separated from the decision | Fixed | Timing is stated beside each Z action. |
| 156 | Portrait space could answer a real question | Fixed | Reported Z ("Steps may not show here") and Total adjustment stand above the steps, and larger step buttons fill the portrait and round space. |
| 157 | The disappearing message moves the panel by 56 pixels | Fixed | Messages sit over reserved space and no longer move the panel or cover Back and Stop. Each stays on the screen it belongs to and can be dismissed. |
| 158 | The loading panel invites a second launch | Fixed | Loading names the package and replaces the launch button. A fixed demo says that the preview machine does not apply. |
| 159 | The first viewport is almost all setup | Fixed | The panel comes first and fits the window. Controls sit beside it. Setup scrolls into view. |
| 160 | There are two competing focus cues | Fixed | The two-button control shows one focus cue and words its shortcut as Next, then Click. |
| 161 | Switching input changes the panel position | Fixed | The panel comes first and fits the window. Controls sit beside it. Setup scrolls into view. |
| 162 | The shortcut is better than its explanation | Fixed | The two-button control shows one focus cue and words its shortcut as Next, then Click. |
| 163 | Two independent choices look like one machine | Fixed | Loading names the package and replaces the launch button. A fixed demo says that the preview machine does not apply. |
| 164 | A checked box says Not detected | Fixed | Preview on or off is written separately from Controller detected or not. |
| 165 | Fit does not mean visible | Fixed | The panel comes first and fits the window. Controls sit beside it. Setup scrolls into view. |
| 166 | Search changes the candidate but Enter leaves Home active | Fixed | Enter opens the search result. The map hides unrelated links and uses the screen title. |
| 167 | Zoom reveals more lines than destinations | Fixed | Enter opens the search result. The map hides unrelated links and uses the screen title. |
| 168 | One destination has three names | Fixed | Enter opens the search result. The map hides unrelated links and uses the screen title. |
| 169 | Two ways out compete after completion | Fixed | One Back action remains after a simulated task. |
| 170 | Setup opens out of sight | Fixed | The panel comes first and fits the window. Controls sit beside it. Setup scrolls into view. |
| 171 | The path to connection starts with importing files | Fixed | Setup starts with Connection. |
| 172 | The connection hints do not follow the transport | Fixed | The form and its hints follow the chosen transport. One current state is shown. |
| 173 | Preferences assume I know the scale | Fixed | Density and volume show their range. |
| 174 | The shortcut builder requires file knowledge | Fixed | Favorites are chosen from a list of screens. New entries start empty, say Not saved until complete and can be undone. |
| 175 | Defaults can look like finished entries | Fixed | Favorites are chosen from a list of screens. New entries start empty, say Not saved until complete and can be undone. |
| 176 | I can create a favourite I cannot inspect | Fixed | Favorites are chosen from a list of screens. New entries start empty, say Not saved until complete and can be undone. |
| 177 | A navigation target traded places with a movement control | Fixed | Refreshing or losing status no longer moves the controls. |
| 178 | The movement notice covers Stop | Fixed | The movement notice does not cover Stop. |
| 179 | Exact changes availability without an explanation | Fixed | Exact keeps its place and states why it is unavailable. |
| 180 | The shortcut fails across machine families | Fixed | Map, Exact and homing keep the axis they were opened from. Titles name the axis and fine or coarse. |
| 181 | The same editor has different escape routes | Fixed | Map, Exact and homing keep the axis they were opened from. Titles name the axis and fine or coarse. |
| 182 | The largest control is unrelated to numeric entry | Fixed | The distance field and its action are the largest controls on Exact. |
| 183 | A hundredfold change looks nearly identical | Fixed | Fine and Coarse are the only names. The title states which one is active. |
| 184 | Two Z values have unequal labels | Fixed | Positions are labelled displayed, machine and work. Reference has one wording, and the endstop reading fits its card. |
| 185 | The menu and switch use different vocabulary | Fixed | Fine and Coarse are the only names. The title states which one is active. |
| 186 | Two jobs could look identical | Fixed | Job pages show the file name, or say that it is not confirmed. |
| 187 | The operator does the conversion | Fixed | Times read as hours, minutes and seconds. |
| 188 | Loading resembles missing data | Fixed | Refresh shows Checking…, then the result, No reply or Not sent. |
| 189 | The refusal follows me Home and hides Stop | Fixed | Messages sit over reserved space and no longer move the panel or cover Back and Stop. Each stays on the screen it belongs to and can be dismissed. |
| 190 | Files gets top billing while selection is unavailable | Fixed | Strong fill means one thing: the recommended next action. During a job it moves to Job, which shows the percentage. |
| 191 | The refusal duplicates the blocked action | Fixed | File table with Select and Play per row. The separate path field has a visible edge and acts on its own text only. |
| 192 | A four-corner task remembers too little | Fixed | The corner map marks each checked corner and the count. |
| 193 | The map reads upside down from the front | Fixed | Front is at the bottom of the map. |
| 194 | The mesh has numbers but no orientation | Fixed | The mesh has front, rear, left and right labels. |
| 195 | The tutorial can finish before it starts | Fixed | Accepting the mesh requires the four corners. |

## Afternoon chapter

Note 196 is the first note of this chapter.

| Note | Title | Result | What the interface does now |
|---|---|---|---|
| 196 | The axis survives the handoff | Fixed | Map, Exact and homing keep the axis they were opened from. Titles name the axis and fine or coarse. |
| 197 | Home still outweighs the distance entry | Fixed | The distance field and its action are the largest controls on Exact. |
| 198 | Time and Pause are together | Fixed | Pause follows the same capability rule in every family. |
| 199 | The sidebar implies the entire job is unknown | Fixed | Job shows Checking while the first answer is pending, keeps the machine state when the file is unconfirmed and never repeats an acknowledgement as a result. |
| 200 | The shortcut names the active system | Fixed | The origin shortcut names the active system. |
| 201 | The last cross-check comes after the action | Fixed | Zero pages share one layout. The active system appears above the choices as G55, never as an index. |
| 202 | The panel invites a request it must deny | Fixed | A locked panel shows machine controls disabled with the reason. Readings stay usable. |
| 203 | A denied path is copied into another command | Fixed | File table with Select and Play per row. The separate path field has a visible edge and acts on its own text only. |
| 204 | Recovery stays in reach | Fixed | Messages sit over reserved space and no longer move the panel or cover Back and Stop. Each stays on the screen it belongs to and can be dismissed. |
| 205 | The destination changes its name | Fixed | The page is called Enclosure everywhere. A missing door reading says No reading. |
| 206 | The bottom edge cuts a reading in half | Fixed | Home fits its readings without cut lines. Large displays use the free area for readings. |
| 207 | A specific limitation answers the question | Fixed | Filament pages name manual loading. Heat and flow are separate, secondary controls. |
| 208 | Flow still looks like part of loading | Fixed | Filament pages name manual loading. Heat and flow are separate, secondary controls. |
| 209 | The turning menu has the vocabulary I need | Fixed | The first lathe movement menu says Radial X and Longitudinal Z. |
| 210 | The remembered tap lands correctly | Fixed | Refreshing or losing status no longer moves the controls. |
| 211 | Two uses of Home remain easy to mix up | Fixed | Reference axes is the name on every route. Home means only the dashboard. |
| 212 | Fixture identity survived but scope did not | Fixed | A Z route opens a Z-only page in the active system. Its links are complete. |
| 213 | The prompt matches the action | Fixed | Choosing a secured network moves the focus to its password and starts no connection. |
| 214 | Focus returns to Scan | Fixed | Choosing a secured network moves the focus to its password and starts no connection. |
| 215 | The current reading stays above the editor | Fixed | Parent pages show Saved draft. The editor shows one draft and one reported target. |
| 216 | The last visible line is clipped | Fixed | Repeated unit metadata removed. |
| 217 | Unavailable assignments still take up a screen | Fixed | Reduced motion works where supported. Unavailable gesture rows are collapsed. |
| 218 | A file selection sounds like machine readiness | Fixed | Ready to start is gone. Missing checks are listed first and Start is disabled until the required ones are known. |
| 219 | The fixture changes vocabulary | Fixed | Zero pages share one layout. The active system appears above the choices as G55, never as an index. |
| 220 | The example listing contains a trailing number | Fixed | Sizes are in their own column. File names are not altered. |
| 221 | The scope now survives navigation | Fixed | A Z route opens a Z-only page in the active system. Its links are complete. |
| 222 | The editor keeps its axis | Fixed | Map, Exact and homing keep the axis they were opened from. Titles name the axis and fine or coarse. |
| 223 | Two numbers still look like part of the filenames | Fixed | Sizes are in their own column. File names are not altered. |
| 224 | Selection and readiness are clearer but checking is manual | Fixed | Ready to start is gone. Missing checks are listed first and Start is disabled until the required ones are known. |
| 225 | The choice survives a return visit | Fixed | The page is called Display and sound on the menu and on itself. |
| 226 | The empty state names a place without a route | Fixed | Empty Favorites names where to add one, in Setup. |
| 227 | Setup opens below the fold | Fixed | The panel comes first and fits the window. Controls sit beside it. Setup scrolls into view. |
| 228 | The form now opens in view | Fixed | The panel comes first and fits the window. Controls sit beside it. Setup scrolls into view. |
| 229 | The link no longer trails off | Fixed | A Z route opens a Z-only page in the active system. Its links are complete. |
| 230 | The diagram remembers individual checks | Fixed | The corner map marks each checked corner and the count. |
| 231 | A partial row loses its device name | Fixed | Inputs have Auto, On and Off buttons. Each row names its device and the detected state. |
| 232 | Home returns to the paused print | Fixed | Home shows the paused print, its percentage and its route. |
| 233 | One unnecessary visit | Fixed | A single choice opens directly. The menu appears only when there are several operations. |
| 234 | A visibility rule removed the shortcut | Fixed | A single choice opens directly. The menu appears only when there are several operations. |
| 235 | One tap is enough for one operation | Fixed | A single choice opens directly. The menu appears only when there are several operations. |
| 236 | The shortcut preserves genuine choices | Fixed | A single choice opens directly. The menu appears only when there are several operations. |
| 237 | The keyboard target is hard to locate | Fixed | The focused control has an outline. The whole-panel frame after a tap is gone. |
| 238 | The action names now match the menu | Fixed | Reference axes is the name on every route. Home means only the dashboard. |
| 239 | The menu advertises sound | Fixed | The page is called Display and sound on the menu and on itself. |
| 240 | The example is readable before acceptance | Fixed | Front is at the bottom of the map. |
| 241 | The four checks accumulate | Fixed | The corner map marks each checked corner and the count. |
| 242 | The practice result is explicit | Fixed | Accepting the mesh requires the four corners. |


## P8N · 516-3 native Display settings · 27 December 2026

| Scope | Evidence | Status |
|---|---|---|
| Native 640 × 172 only | [Ten actual paired frames and retained proof](control-native-passive-p8-516-3-r5-2026-12-27.html) | Independent actual visual scoped PASS; Ready for review, not deployed |
