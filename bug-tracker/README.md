# Tanktics Bug Tracker

Open `bug-tracker/start.vbs` to launch the local tracker in your browser. It needs
the existing Node.js installation, but no internet connection, account or package
download. The service listens only on `127.0.0.1:43179`. Opening the launcher again
reuses the running tracker.

Add a report with **Add bug**. A title is enough; level, details, notes and pasted
or attached screenshots are optional. **Mark resolved** immediately removes a
report from the active list. **Resolved** retains it with a **Reopen** action.
Only the user verifying a fix should resolve it. Installed fixes awaiting the
user's check remain **Ready to check**. The imported review checklist is separate
from bug reports: verifying a review item does not silently resolve linked bugs.
If a check fails, use **Send back to Open** and add what is still wrong through
**Edit / notes**. Editing its status to **Open** and saving works too. Reopened
checklist items appear in **Active** as review follow-ups, alongside bug reports.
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
- Status values: `open`, `in_progress`, `compare`, `ready`, `resolved`.
- Priority values: `normal`, `high`, `low`.

Requests from other browser origins are rejected. Stale edits return409 rather
than overwriting a newer report. The UI polls for external edits; a failed save
keeps the editor open. The server uses no third-party packages or web assets.

Run focused persistence/API checks with `node --test bug-tracker/tracker.test.cjs`.
For an isolated test store, call exported `createTracker({dataDir, port: 0})`.

The top snapshot counts each unresolved item once: Not started (open, no recorded work), Needs more work (open after work or return, including paused items), In progress (in_progress/compare), Waiting on you (ready). Counts reflect saved tracker state, not live agent activity; imported history may be incomplete. Needs attention excludes ready items.
