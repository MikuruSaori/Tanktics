# Tanktics Bug Tracker

Open `bug-tracker/start.vbs` to launch the tracker in your browser. It uses the existing Node.js installation and needs no internet account. The launcher enables home-Wi-Fi mode (`--lan`); direct `node bug-tracker/server.cjs` remains loopback-only by default. Opening the launcher again reuses the running tracker.

Add a report with **Add bug**. A title is enough; level, details and pasted/attached images or MP4s are optional. Open **Waiting on you** to **Works as expected** or **Still an issue** with what still fails. **Resolved archive** retains verified reports with **Reopen**. **Edit report** changes report details, never AI workflow state. AI manages progress/comparisons/deferrals through the API. Imported review checks remain separate from linked bugs.

Sent-back reports have an orange edge and a **Sent back** badge. The send-back
form accepts an optional description of what still fails. Expand **History**
to see dated status transitions, return notes and the number of returns. Earlier
Ready-to-check → Open edits are recognized too; no migration overwrites them.
When offered for verification again they show **Ready again**, retaining history.
Development must consider all open/in-progress/compare items, including review
follow-ups; do not filter the work queue to only items whose kind is `bug`.

All actual user data is in `bug-tracker-data/issues.json`, screenshots in
`bug-tracker-data/attachments/`. Atomic saves retain the preceding state in
`issues.json.previous`; do not commit any of these runtime files. There is no
automatic synchronization with the old ChatGPT Page, which remains historical.

## Development handoff

Read the local data before choosing a bug, including the latest return reason in
its history. Preserve user notes, IDs and statuses. Adding/editing a report does
not itself pause or resume game development; follow the user's current core-work
instructions. Changes to this tracker do not change the playable game.

Prefer the local API over manually overwriting the JSON file while it is open:

- `GET /api/state` reads all reports and their revisions.
- `POST /api/items` adds a report.
- `PATCH /api/items/:id` updates one report; pass its current `revision`.
- A minimal status update is `{ "revision": 1, "status": "ready" }`.
- Sending back uses `status: "open"` and optional `reason`; the previous ready
  status makes it a dated `returned` history event without replacing report notes.
- Full edits include `title`, `details`, `level`, `notes`, `priority`, `status`
  and `attachments` (an array of existing attachment IDs).
- Status values: `open`, `in_progress`, `compare`, `ready`, `deferred`, `resolved`.
- Priority values: `normal`, `high`, `low`.

Requests from other browser origins are rejected. Stale edits return409 rather
than overwriting a newer report. The UI polls for external edits; a failed save
keeps the editor open. The server uses no third-party packages or web assets.

Run focused persistence/API checks with `node --test bug-tracker/tracker.test.cjs`.
For an isolated test store, call exported `createTracker({dataDir, port: 0})`.

The top snapshot has three non-overlapping clickable categories: Needs work (open/in_progress/compare), Waiting on you (ready), Deferred (postponed and unfinished). Resolved stays in its separate archive. Detailed statuses and history remain inside reports.


## Tracker deferral authority (user 2026-11-01)
Core development may defer and resume bug/feature work using engineering judgment when a concrete missing dependency or feasibility blocker prevents faithful implementation. No individual approval is required for these scheduling calls. Use status deferred, record why and the dependency/milestone that triggers revisiting, preserve dated history, and reassess when the blocker changes. Deferred means unfinished, never resolved or delivered. User-only verification/resolution and existing acceptance/release rules remain in force. This authority does not resume explicitly paused work or authorize abandoning features, guessed behavior, or gameplay redesign.

AI sets deferred via PATCH with revision, status:"deferred", deferralReason and revisit. Both text fields are required. Deferred cards display those fields read-only. AI resumes through the backend, retaining dated history.


## Tracker ticket references (user 2026-11-01)
Use the visible permanent ticketId (for example TKT-001 or TKT-002) in development updates, handoffs and user questions. The tracker API exposes ticketId on each item; find that item, then use its unchanged internal id and current revision for API updates. Never renumber tickets when their title/status changes. Preserve legacy IDs/history.

Each card displays a prominent selectable ID with Copy ID. Search accepts the full ID. Editor/send-back headings show it too. ticketId uses one persistent sequential series (TKT-001, TKT-002, etc.) for all bugs and review checks. Existing reports receive a number once; new reports take nextTicketNumber. Status/title edits or sorting never renumber them. Old internal IDs and their search aliases remain valid. GET state and create/update responses expose the same identifier; clients cannot change it.

## Appearance and deletion
The tracker uses a charcoal dark theme with muted green accents, including dialogs and native form controls. To remove an erroneous/outdated ticket, open Edit report, choose Delete ticket, then confirm the displayed ticket ID/title. It is removed from all lists and history, not archived as resolved, with no UI Undo. Ticket numbers are never reused. Local attachment files and the rolling previous-state backup are retained; this is ticket removal, not secure file erasure. DELETE /api/items/:id requires current revision and confirmTicketId matching the public ticket number; stale edits/origin restrictions apply. Core development must not delete real tickets without a specific user instruction.

## Simple user interface
The three summary boxes are the only category navigation, with a separate Resolved archive button; the duplicate tab row/status filter is removed. User report editing exposes title, level, details and screenshots only. It uses PATCH editDetails:true and preserves server-side status/priority/development notes/deferral; new UI reports start Open/normal. User actions are Edit report, Delete ticket (confirmed), Verify fix/Send back only for ready items, and Reopen only for resolved items. Development notes are read-only under a disclosure. AI manages in_progress/compare/ready/deferred/priority/notes through existing API and preserves user verification/explicit pauses.

Pasted/uploaded images appear immediately as editor thumbnails, including existing attachments when editing. Click a thumbnail to enlarge it in a dismissible dark preview dialog; Remove detaches it from the pending report edit. Save report commits the attachment list. Cancel leaves the saved report unchanged.

## MP4 recordings
Choose files accepts MP4 videos up to1 GB each, compressing recordings over100 MB locally, alongside images up to12 MB (15 total attachments per ticket). Images still paste directly; file selection is the reliable path for recordings. MP4s have native inline players in both the editor and saved tickets, with play/pause, seeking, volume and fullscreen. Clips stay local; recordings over100 MB are transcoded to a smaller preview copy while the original file remains unchanged. Attachment API stores type:video/mp4, checks MP4 file brands, and serves byte-range/HEAD requests for seeking. Codec playback depends on the browser; the supplied ScreenSketch MP4 was verified. Normal saved-status text is hidden; connection errors remain visible.

The whole tracker uses a restrained Tanktics menu-inspired dark palette: muted navy/blue panels, thin red trim, gold headings/IDs, cyan edges and yellow focus accents, including dialogs and media attachments. No game artwork/font assets are bundled.

The Bug Tracker heading uses the original local NEWHEAD large menu glyphs/palette, rendered at /branding/title.svg from native-prototype/assets. No original font data is committed or embedded in authored source. The heading retains accessible text and a plain-text fallback when local assets are unavailable.

Tracker branding uses the original32x32 tank-over-checkmark icon recovered from the verified game executable, placed on a distinct red/gold surround. /branding/icon.png and /branding/icon.ico provide header/favicon and16/32/48/64/128 Windows icon sizes. The generated local bug-tracker-data/tracker-icon.ico can be used for shortcut icons; original art remains uncommitted. Subtitle: The sheep found a few bugs.

## Home Wi-Fi access
With --lan, the service listens on IPv4 and admits only loopback or peers in a discovered private LAN interface subnet. Host must exactly match localhost/loopback/an actual private interface IP with the service port, and a supplied Origin must match that address. Public-IP interfaces, other subnets, unrelated hostnames and foreign/null origins are refused. This is trusted home-LAN access, not internet hosting or authentication: permitted home devices can edit tickets. The laptop must be awake and tracker running. Current phone URL: http://192.168.1.113:43179 (may change after DHCP reassignment).
Windows firewall exception is scoped to Node, TCP43179, Wi-Fi, local192.168.1.113 and remote192.168.1.0/24; network profile unchanged. Administrator approval is required to add the rule. If the address/subnet changes, reassess/update that narrow rule. No remote-access software or router port forwarding configured.

## Explicit validation queue
Waiting on you contains only status:ready tickets whose validation.outcome is pending. Bare ready coding tickets, optional comparisons and validation drafts stay in the development queue. Each request displays What to do / What should happen / Build to use with Works as expected and Still an issue actions. Ticket number/history remain the same. No automatic user acceptance is inferred from developer tests.

Backend handoff: POST /api/items/:id/validation with {revision,steps,expected,build}; all three text fields are required. Records a validation_requested history snapshot and makes the ticket ready. The user passing sets resolved/passed; sending back sets open/failed and retains their reason. A subsequent plain ready status does not reactivate the old request; submit fresh instructions through the handoff endpoint. User detail edits preserve the request. Standalone feature validation tickets can be created with POST /api/items kind:validation, followed by the handoff endpoint.


## Explicit validation handoff (user 2026-11-04)
Ready coding work alone must not be treated as waiting on the user. When an installed fix or feature materially needs human validation, use POST /api/items/:id/validation with current revision plus concrete steps, expected result and actual playable build/shortcut to use. This creates a dated pending validation request under the same permanent ticketId and places it in Waiting on you. For a new feature with no bug record, POST /api/items with kind:validation, then request validation. Unfinished/optional original comparisons remain development work until an actionable manual check is deliberately requested. Do not manufacture validation requests for every milestone. Send-back outcomes return to development; a fresh structured request is needed after the next fix. Preserve user-only pass/resolution and explicit pauses.

The tracker opens to Waiting on you by default; Development is a separate summary button. Sending a failed check back keeps the user in their validation inbox. New comparisons/coding work never imply an immediate user action.

## Task ownership and original comparisons
Explicit user tasks include original-game investigations, not only verification of installed coding fixes. POST /api/items/:id/validation with purpose:comparison plus steps/expected/build assigns the task to the user and makes it ready now. expected describes what observations to report; build names the original game/course. Requests persist assignee:user; new coding tickets default to assignee:development. User cards show Assigned to you and Original-game comparison, with What to report/Where to check and Add findings. Saving required observations completes the comparison (validation.outcome:completed), not a fix pass, with findings/history preserved. Coding cards show AI work. Do not infer that all compare tickets are for AI or for later; honor explicit user intent. TKT-025/026/027 were all explicitly assigned to the user and ready now on November4.

## Automatic gameplay failure reports (2026-11-08)

Detected gameplay exceptions save a complete JSON report in the project `crash-reports` folder before returning to the menu. The local tracker imports completed reports at startup and every two seconds. No internet connection is used. If the tracker is closed, the reports wait on disk until it starts. Tickets include level, error, compiled build and installed executable hash when available, plus a downloadable live-state report. Repeated errors in the same level and build append evidence to one unresolved ticket; imported-report IDs survive ticket deletion so replaying old files cannot recreate deleted reports. Original files remain as `.json.imported`.

This initial capture handles detected C++ gameplay failures, including the reported return-to-menu errors. It does not claim to capture forced process termination, power loss, or every Windows access violation.


## Phone alerts and crash monitoring (2026-11-09)
Phone alerts uses ntfy.sh with a 192-bit random topic stored only in ignored bug-tracker-data/phone-alerts.json. Configure on the host PC through Phone alerts; install ntfy Android, permit notifications, subscribe on ntfy.sh, and send a test. Only ticket numbers and generic readiness text are published; no descriptions, attachments, filesystem paths or LAN links. Channels are unlisted-by-random-name, not authenticated. Background server polls every five seconds independently of browser tabs. PC must be awake/service running; open tracker once after restarting Windows. No login startup, remote tracker access or internet hosting was added. Enabling seeds existing requests to avoid backlog. New request timestamps notify once, batched, persisted across service restarts; failures retry after one minute. Delivery is at-least-once across uncertain network responses. Setup endpoints are host-loopback-only.

Automatically captured crash fixes go to monitoring, never routine user validation. Both the explicit fix handoff and ready status route captured crashes there, preserving history and withdrawing pending checks. Monitoring is a small separate archive view. Recurrence of the same error/level reopens the ticket for AI even across builds; exact original report evidence is retained. Comparison-purpose requests remain explicit human investigation tasks. This is monitoring for recurrence, not proof that all possible crashes are solved.


## Automatic build records on check results (2026-11-09)
Check pass/send-back stores the installed executable SHA256, byte count, modified/capture times in validation.buildRecord and immutable result history. UI shows a short identity with full SHA in hover text. Comparison findings use their original-game reference, never attribute the local port build to original observations. Fresh requests/undo restore clear only the current record; prior result snapshots remain. Missing/changing executable yields an explicit unavailable record rather than blocking feedback or inventing identity. Historical checks are not backfilled.
User confirmed always launching the normal Tanktics shortcut. Verified Start Menu `Tanktics.lnk` targets `native-prototype/bin/tanktics.exe` with `--unlock-campaign`. Port result records include launchReference:Tanktics.lnk and launchBasis:user-confirmed-normal-shortcut; build hashes and crash records are captured from that same canonical executable. A replacement during an already-running session is not independently detected.
Validation: 11 isolated tracker tests pass, including exact hashes across successive installed builds, immutable prior results, reset on retest, unavailable target and original-reference distinction; frontend/server syntax checks pass. Tracker-only installation; no game source/build, real ticket outcomes or phone preferences changed.


## Findings are input, not a fix approval (2026-11-09)
Add findings now saves the observation and returns the ticket to Development. PATCH {revision,status:open,submitFindings:true,reason} completes only validation.outcome, while ticket.status remains open and assignee is development. History records findings_received. Legacy comparison status:resolved submissions also return to open, so a cached page cannot archive the bug by answering a question. Existing resolved tickets are not automatically migrated.


## Larger recordings and automatic compression (2026-11-09)
MP4 selection/paste now uploads raw streamed bytes to POST/api/videos instead of allocating a base64 JSON copy. Accept up to1GiB input, retain ordinary <=100MiB clips byte-for-byte, and locally compress larger clips to an MP4 under100MiB. FFmpeg H264/AAC preserves the complete clip/audio and aspect ratio, caps dimensions1280x720 and frame rate30 without upscaling, uses duration-derived bitrate budget, two encoder threads, timeout and one active video job. No cloud processing, cropping, trimming or original-source edits. Upload percentage and compression/final-size status appear in editor. Unreadable/excessively long/still-oversized clips get actionable errors; temporary upload/output files clean up on success/failure. Original input remains on user device. Also fixed the legacy base64 string cap17MiB that contradicted advertised100MiB videos.
Local ignored dependency: tools/bug-tracker-video/ffmpeg.exe extracted from official imageio-ffmpeg0.6.0 Windows wheel after SHA256 verification against PyPI metadata; wheel retained locally, no dependency binary committed. Source install on another machine needs this local tool for >100MiB clips; smaller videos remain usable without it.
Validation: final12 tracker tests ACTUALpass/no skips, including a generated playable MP4 with audio padded to101MiB, actual streaming/compression, preserved original bytes/size, final preview MIME, full duration/audio/320x180 proportions/10fps preserved, invalid-format refusal and temp cleanup. No real ticket records modified by tests. Server/frontend syntax pass; root policy261/no unexpected/missing files. Tracker service installation only; no gameplay source or executable changed.


## Android automatic crash reports

Paired phones post bounded reports to `/api/mobile/crashes` on the enabled home-network tracker. A per-tracker upload key is stored only in excluded `bug-tracker-data/mobile-crash-key.json`; loopback-only `/api/mobile/config` supplies one-time phone provisioning. Never commit or print it. Android keeps a durable private pending queue and retries after network/server failure. The tracker confirms a permanent ticket ID only after the normal importer commits the report. Repeated uploads do not create duplicate tickets; Android and PC fingerprints are separate. Captured Android crashes use the existing monitoring/automatic recurrence policy, never routine user reproduction queues.

Phone reports retain capture-time APK/source/native-library identity and available play history. Do not infer a phone build from the PC shortcut. Native tombstones are retained as base64 protobuf plus crashing-thread frame summaries when Android supplies them; preserve corresponding unstripped native symbols with installed APK records. Background Android scheduling may defer uploads; opening the game retries promptly. Ordinary app exit, updates, force-stop and background memory reclamation are not crashes. Existing C++ originals remain on the phone; normal gameplay never waits for uploads.
