## Smooth Motion: Android pan cadence correction — 2026-12-10

TKT-344 user-authorized correction to the optional Smooth Motion modernization. The normal Android presenter averages at most three recent manual-pan camera samples to remove the native49ms pulse visible in a recorded60FPS pan. This is displayed-camera state only; original49ms simulation, crane input, physics, missions and native palette rendering remain. It adds roughly one rendered frame of display smoothing, settles after two stationary frames, and resets/bypasses for automatic flight, cutscenes, pauses, stale frames, zoom/viewport changes and discontinuities. PC gameplay view is unchanged. Existing Smooth Motion setting owns the behavior; no new menu option. Candidate tested/replayed but not yet installed or user-accepted.

## Smart Tanks: pending departure is not a parked obstacle — 2026-12-10

TKT-343 correction to the optional Smart Tanks modernization: a tank with an active submitted movement route awaiting native path service is treated as intending to depart, even while its motors are still braked. This prevents opposite-end patrols from blocking each other's destinations before either can start. Actually parked, cancelled, failed and completed orders keep their existing obstacle behavior. Native routes, physical collisions, baseline AI, acid/undiscovered-quicksand rules and explicit weapon-range stopping remain unchanged. Installed and focused-validated on PC3d781b49 and Androidfb260cf7; user review remains pending under TKT-343.

## Combined menu update — PC installed / Android prepared 2026-12-08

PC10da2073 now uses bounded optional placement searches to avoid backdrop hitches, permits normal native return fire in every movement role, and restores all4central Medieval patrols/all10original enemies. Android7c088eea matching signed package is prepared, not installed because debugging is disconnected. Native collision/range/status/weapon rules and campaign/Smart Tanks AI remain unchanged; generated extras may skip failed placement rather than spend a long frame searching. Fresh timing/native/frontend evidence in PROGRESS.md; user acceptance pending.

## Menu placement budget, free combat and full patrol restoration — 2026-12-08

Intentional backdrop-only behavior: reject impossible entry candidates cheaply and bound optional placement searches to protect frame time; failed extras may be omitted/retried. All admitted routes still use native collision checks. Every choreography role runs normal native target acquisition while travelling; an out-of-range scripted quarry no longer prevents engaging another native-registry enemy within firing range. Native minimum ranges, aiming, firing clocks, damage, statuses and enemy sheep behavior remain. All four previously omitted Medieval patrols are restored (all10original enemies retained). Campaign and Smart Tanks AI are unchanged. Timing/native regressions passed; delivery pending.

## Menu destruction voice correction installed — 2026-12-07

PC eb78df27 / Android 4bd9c6e0 mute native friendly part-loss6 and tank-loss5 calls in the backdrop. Explosions, destruction effects and campaign voices remain unchanged. Real visible friendly native death603 checks and normal frontend66 passed; save/settings readbacks unchanged. User audio acceptance pending.

## Menu destruction voices — 2026-12-07

User requests explosion effects retained but friendly part-destroyed calls removed from backdrop. Menu voice filter now includes component-loss6 and final-loss5 alongside existing damage/power responses7/8/10. Native explosion sound/effects and all campaign voices remain unchanged. Actual friendly native destruction witness passed603checks; delivery pending.

## Original menu patrol update installed — 2026-12-07

PCac83bb84/Android650090f0 now repeat original menu patrol waypoints, fixing the snow tank stopping after one leg, and restore the requested opposite-corner Medieval pair (two others remain removed). Native simulation and campaign AI unchanged. Focused original patrol/actor checks, full StoneAge menu pan and normal frontend passed; private saves/settings readback unchanged. User appearance acceptance pending.

## Menu original patrols and pair restoration — 2026-12-07

Authored menu scenes now repeat retained original patrol waypoints through native movement packets while campaign objective scripts remain disabled. Original combat temporarily takes precedence. This repairs one-leg stopping in the StoneAge snow patrol without changing campaign AI. The Medieval menu now restores two opposite-corner original patrols and keeps the other two omitted. Focused actual native checks passed; combined delivery pending.

## Menu combat completion installed — 2026-12-07

PCa778e19c and Androide88ff0da now stop targeting defeated tanks immediately after radar destruction, resume their routes/valid live combat, and ignore defeated tank wreck parts for menu acquisition. User-requested menu modernization only; normal gameplay targeting/AI unchanged. Focused friendly/enemy native death/movement tests, full Industrial pan and actual frontend passed; save/settings readback unchanged. User appearance acceptance pending.

## Menu combat completion — 2026-12-07

Intentional Live Menu Backdrop behavior: tanks stop attacking a defeated tank as soon as its radar is destroyed, even while native death cleanup retains the wrapper. Survivors resume ordinary routes or engage a different live target; destroyed wreck parts are not new menu combat targets. Applies only to authored menu scenery, preserving gameplay AI. Implemented and focused native regressions passed; installation pending.

## Latest menu refinements installed — 2026-12-07

PC900cf9ff and Android64ee84dc now implement weighted menu-entry start followed by fixed chronological cycling, era-pure native teams with original enemy acquisition/traits, and the requested four original central Medieval patrol removals. Other original enemies remain. This is menu-only authoring within optional Live Menu Backdrop; baseline campaign unchanged. New validation/actual installed identities in PROGRESS.md; user acceptance pending.

## Weighted eras, varied menu formations and restored liquid surfaces —2026-12-07

User-approved Live Menu Backdrop changes: shuffled20visit bag with Stone Age50percent,Medieval25,Industrial15,Future10; repeat eras may be adjacent and every visit still gets a new pan. This supersedes equal four-era no-repeat bags. Private spectator catalogue adds compact4part, medium5–7part and tall8–10part builds using prepared native components and only first-level weapons, respecting motor load. Compact-biased50/30/20size selection and compact fallback retain traffic flow. Normal liquid surfaces are now composited before native objects as in gameplay; no physics/hazard changes or added discovery. No new toggles or gameplay changes; delivery identity in PROGRESS.md.

## Menu follow-up installed PC/Android —2026-12-07

The approved cleanup, forward traffic/recovery, native incidental combat/occasional knockout damage and menu-only audio balancing/muting are installed as PCd2c9a2fa/Android346cb30e. Crates/decorative signs remain. No gameplay rules/audio changes; optional backdrop toggle retained. User appearance/audio acceptance remains pending; no main/public promotion. Exact validation and installed artifacts in PROGRESS.md.

## Menu cleanup, traffic flow and cinematic casualties —2026-12-07

Approved menu-only changes: forward single-destination/staggered traffic with actual no-progress recovery; incidental native combat across arrivals; occasional visible actual-hit knockout damage through normal part death/breakup. Remove initial friendly tanks, factories/output, receivers, loose/protected parts and powerups, rank signs/nearby buttons and stray dishes. Keep resource crates, decorative signs and all unlisted scenery/objects. Stop campaign objective updates after menu initialization while retaining native patrol/combat/scenery systems. Menu effects get per-clip quiet/loud balancing and peak limits; damage/power-off/power-on voices muted. Gameplay audio/damage/AI and menu OST unchanged. This remains part of optional default-on Live Menu Backdrop; installed build identity/pending delivery in PROGRESS.md.

## Recurring Live Menu Backdrop delivered —2026-12-07

Installed PCf745625d and Androidc667a25b: native spectator events every10–20seconds, randomized friendly/enemy singles/groups, combat and two-way pursuits. Entire assemblies stage offscreen, weapons stay within each first-level inventory, and later arrivals avoid actually encountered acid/quicksand pools. This changes menu choreography only; normal gameplay AI/hazards remain. Optional Live Menu Backdrop stays default on, off restores black; saved choices retained. First/next preload and readiness-gated menu/OST retained; PC opening preloading corrected. Native and actual frontend validation completed, TKT337 appearance review pending; not main/public/user-accepted. Exact evidence/identities in PROGRESS.md.
## Recurring backdrop encounters — implemented/tested, pending delivery2026-12-07

Within optional Live Menu Backdrop only: native friendly/enemy singles, varied-size groups, crossings and two-way pursuits at randomized10–20second intervals. All weapons restricted to original first-level inventory. Actual acid/quicksand encounters are allowed; later arrivals avoid observed pools. Entire assemblies start offscreen and depart offscreen; source-native teardown waits if not admitted. Every era still uses its first campaign level, shuffled with new pans, quiet Effects and unchanged OST. This is authored spectator choreography, not a change to baseline or Smart Tanks gameplay AI.32seeded setup coverage plus3PC canvas checks; final normal-host/Android validation and installation pending. Exact results in PROGRESS.md.
## Menu readiness correction and encounter expansion — 2026-12-07

Live Menu Backdrop remains optional/default on. Current installed PC95796af9 and Androidd4a39d98 now withhold menu and OST until the enabled backdrop is ready; PC explicitly invokes background preparation during opening-movie playback, both platforms kick first load before playback. The New Stuff eighth row is clipped and bounds/hit/navigation checked. Existing settings preserved. TKT338 automatic menu crash is monitoring; TKT337 stays development for requested randomized added spectator encounters. New traffic is not yet installed and does not alter normal gameplay AI. Source-backed immediate teardown is used for offscreen spectator unloads, separate from normal deferred battle death policy. See PROGRESS.md for actual delivery identities and ongoing tests.
## Live Menu Backdrop and fresh defaults — installed 2026-12-07

User-authorized optional modernization, default on: genuine first-level campaign backgrounds from four eras, shuffled no-repeat order and fresh pan crossing each visit. First/next world preloading, native motion interpolation, terrain-covered camera bounds and physical-edge object drawing. Backdrop effects capped at10percent of selected Effects underneath unchanged menu OST. New eighth New Stuff checkbox in main/pause on PC and Android; off restores black behind menu. PC original cursor spans whole window. Camera Zoom now defaults on only for fresh/missing preferences; existing explicit settings remain. Installed PC61d45110/4CE32D45 and Android645b10cd/25AF0761; TKT337 user review pending. Earlier fixed-era and one-fifth audio entries are historical.

## Stone Age 1 terminal assault Android delivery — 2026-12-07

Prior user-authorized safeguard now installed on Android03ec595f/24C6E387 (PC70c9a51a/C0427117 includes samea4bbd5f5 policy). Supersedes held7dd4365c candidate, no extra install needed. TKT335 user review remains pending. TKT336 cached magnet cancellation in same batch restores original behavior; it is a bug fix, not a new modernization toggle. All difficulty colors/Standard-only courses retained.

## StoneAge1 terminal assault safeguard delivery — 2026-12-07

User-authorized built-in protocol, no toggle. After receivers destroyed, all surviving enemies including unarmed receive native Part-o-Matic assault; Smart patrol/retaliation/planning and stale patrol orders cannot supersede. Original terrain/physical collision/range retained. PCa4bbd5f5/CE3C5AAE installed; Android7dd4365c/94F3A04F prepared and held for current live session (phone still02ef66cc/F257A264). Optimized250 terminal and normal Smart588+643+13+675 regressions pass. Exact reported cause not proven, safeguard expressly authorized; user review pending.

## Campaign difficulty completion colors installed — 2026-12-07

Built-in user-requested modernization, no UI toggle or New Stuff entry. PC88a90d20/4EE60AEC and Android02ef66cc/F257A264 installed. Legacy campaign wins Standard/green; per-stage Tough orange permanently. Complete-era border green unless every stage has a Tough win, then orange. Training/Time Trials always Standard with green completion. Same-save extension retains native prefix;5891color/migration +938result-save +111codec checks pass. TKT334 review pending.

## Difficulty completion colors — 2026-12-07

Built-in user-requested modernization; no New Stuff entry/toggle. Campaign Tough wins permanently orange; all6 Tough makes era orange, otherwise complete era green. Legacy wins Standard. Training/Time Trials always Standard with green completion. Native72byte prefix retained within same save; extension records difficulty wins. Tested source; delivery pending.

## Smart Tanks disarmed patrol return installed — 2026-12-07

Optional Smart Tanks refinement now installed PCbd02c251/79806481 and Androidc8655c90/FF123CE3. Actual final weapon loss clears retaliation and resumes authored patrol; subsequent hits while unarmed cannot restart pursuit. Focused nearby-attacker and armed/native regressions pass. TKT-333 user review pending; no baseline AI change or new toggle.

## Smart Tanks disarmed patrol return — 2026-12-07

With Smart Tanks enabled, an enemy patrol that loses all attached weapons clears retaliation and returns to its authored patrol route. Further hits do not restart pursuit while it remains unarmed. Actual weapon membership is used; native cached range, temporary firing restrictions and Smart-off behavior are preserved. TKT-333 development tested, delivery pending.

## Controlled receiver docking delivered — 2026-12-06

Always-on direct-socket modernization installed PCbe0ff04b/A9A06DA4 and Android5f6a760e/3A5D9CB7. Real click priority, per-carrier interaction admission and fixed-pose native maneuver replace the incomplete earlier alignment. Only a direct command inside the actual socket footprint invokes it; actual path/contact/cargo/unload owners remain native. Android explicit ground input keeps its touched point; forced attacks and additive holds stay separate. Final24focused scenarios pass; user acceptance pending underTKT328. This is intentional modernization, not a recovered original behavior claim.

## Treadless hover-tank settling correction — 2026-12-06

Always-on user-requested bug correction: supported motor stacks left after hover-tread loss use existing ground friction on dry flat solid ground and reach actual rest. Original inherited hover/free-mode flag remains unchanged. This support-based correction is intentional port behavior; air/water/slopes/tracked movement and Smart Tanks remain separate. Installed PC78fd70fc/7A330B60 and Android2e76307d/AC68A861. TKT305 awaits user confirmation.

## Direct receiver command footprint correction — 2026-12-06

Always-on guidance applies only when the commanded point is inside the matching socket's actual native model895 footprint, including its visible edges. Passing routes and destinations outside that footprint do not invoke it. This supersedes historical broader interception text below. Installed PC615dbb5a/A1904115 and Android99002f91/DD691348; TKT328 awaits user acceptance. Native movement/cargo/unload remain authoritative; this remains intentional modernization.

## Boss targeting and narrowed receiver assistance — 2026-12-05

User authorizes always-on friendly automatic acquisition of the vulnerable final boss, without Smart Tanks or a new toggle. Use existing weapon acquisition ranges and preserve explicit attack commands. The original separate boss registry was not part of ordinary tank acquisition; this is intentional modernization.

Receiver docking supersedes the broader trigger documented below: offer guidance only for an order directly on the socket's own ground cell. Do not intercept passing routes, slightly-past clicks or destinations elsewhere. Correct the final native waypoint tolerance so actual carried-origin alignment completes original unload/activation. No cargo teleport. Latest follow-up is implemented and under focused validation; not newly installed.

## Built-in receiver docking and invisible-mine removal — 2026-12-05

User-approved intentional modernizations, always on in PC and Android with no New Stuff toggle. Transmitter-carrying tanks correct their final approach to empty receiver slots for direct/nearby orders and actual nearby passing routes, using native movement/cargo/unload/activation. New orders override docking. Remove the two original invisible authored mines in Future6; the complete 40-map inventory contains no other placements. Keep weapon-deployed mines. Installed PC 49c7510d/B42AFDD5 and Android bab437c1/0005FB3B; TKT-328/329 await user acceptance. These changes deliberately improve original behavior rather than claim original-game fidelity.

## 2026-12-03 — Smart shortest routes and opening shortcuts delivered

Installed PC551d5fae/BDCFBDA5 and Android8e792379/A8B2E556. Controlled actual StoneAge1 opening replaces62.2843-unit active route with27.7279, retains one acknowledgement/goal/cohort and completes normally. Spatial filter reduces candidate searches99to5; new orders keep priority. Fresh optimized route/group/gate/patrol checks pass; Android ARM64/Java/signature/readback/private preservation verified independently. TKT317 user review pending; modernization not original behavior, no main/public release promotion.

## 2026-12-03 — Smart Tanks shortest travel and newly opened shortcuts

User-approved Smart Tanks extension: compare geometric travel (diagonal sqrt(2), straight1) using existing native footprint/capability/arrival rules. When physical passages open, bounded background checks may shorten an active route without a new command; stale collision witnesses expire when their cells become passable. Supersedes prior keep-valid-route policy. Original AI when disabled, acid traversal, owner-discovered quicksand, friendly longest-range attack stops and existing group/gate/patrol rules retained. Implementation in development, final optimized/platform verification and installation pending; no acceptance/main/public release implied.

## 2026-12-02 — Up-front Smart Tanks routes delivered to Android

Installed Androidb4490e83/APK828758F2 verified by exact readback,78privatefiles/2saves unchanged, leftclosed. PC65f522e1/8F8B78AC and Android now both have known-obstacle/stopped-tank up-front planning. Existing hazard, queue/gate, attack range and mobile controls preserved. User review remains pending; no public release/main merge.
## 2026-12-02 — Smart routing delivered on PC

Installed PC65f522e1/8F8B78AC; Androidb4490e83/828758F2 signed/prepared only, phone disconnected (actual0e48c28c/F3533532 unchanged). Smart Tanks now includes known physical obstacles and stopped friendly/enemy tanks in its existing native whole-route planner, while retaining moving/group peers and gate waits. Acid and quicksand knowledge flags unchanged; original AI with SmartOFF unchanged. Final optimized real Future2 cargo route improves204to182updates,5to0blocked-cell witnesses; existing group/gate/patrol regression gates pass. TKT317 PC-only review pending; no user acceptance/main/public release.
## 2026-12-02 — Smart Tanks up-front known-obstacle routes

User-approved extension: existing complete native solver plans around currently known physical obstacles, including stopped friendly/enemy tanks, before driving rather than discovering static blockers through local retries. Same Smart Tanks switch; OFF retains native admission. Moving tanks and active/arrived group peers retain waiting/queuing; moving gates retain bounded offers. Keep longest-range friendly attack stopping, acid traversal and first encounter with hidden quicksand. Terrain/knowledge flags, physical collisions and actual reservations are unchanged. O0Future2starter/crate benchmark improves204to182updates and eliminates5blocked-cell witnesses; stationary tank classification passes. Implemented, final optimized/platform verification and installation pending.
## 2026-12-01 — Minimap timing delivered; palette command defect corrected

Android0e48c28c/APKF3533532 installed/readback verified,78privatefiles2saves unchanged; leftclosed. Minimap deselect hold250ms now live, quicktap Home unchanged; preparedce4b3272 superseded. TKT318 is a mobile input defect correction (erase released palette opener), not new AI/cargo behavior.3547SDL+61group checks pass after failing regression. User review pending; PC/publicrelease unchanged.
## 2026-12-01 — Minimap250ms package ready

Androidce4b3272/APK156C135E prepared and signed,3526SDL+61group checks passed. Not installed because phone went offline before app/private-state access; actual installed1c187b1c/212A7840 unchanged. Retry guarded delivery on reconnection. PC unchanged.
## 2026-12-01 — Quicker mobile minimap deselection

Requested minimap hold threshold reduced400ms to250ms. A shorter tap still returns Home; drag/cancellation and post-hold release cannot issue Home or duplicate deselection. Color assignment holds remain400ms. Existing SDL regression passes3526touch/gesture checks plus61control-group checks (run from android/app/build for retained preview artwork); first invocation from worktree root lacked that fixture, not a runtime defect. Source tested; package/install next.
## 2026-12-01 — Android delivery complete

Installed Android1c187b1c/APK212A7840, exact readback and78privatefiles/2saves unchanged; leftclosed. Empty boxes preserve selected tanks, latest Smart Tanks attacker-retention rules and night-sky parallax now match current PC gameplay. Previous prepared/offline records are historical; user acceptance and public release remain separate.
## 2026-12-01 — Night parallax delivered

Installed PC0c4703f1/0A3C2883; Android1c187b1c/212A7840 prepared only, device offline. Existing Skyboxes now pans night stars at the same gentle rates as day skies, preserving pause/stationary and zoom anchoring. Fresh104sky checks plus90each actual Stone3/Future2 compositor checks passed. No additional assets/setting. User acceptance not inferred; public release unchanged.
## 2026-12-01 — Night-sky parallax requested

Extend existing Skyboxes parallax to every night profile, using the same pan rates as day/evening skies. Keep current stars, palettes, stationary/paused behavior and zoom anchoring. This is intentional presentation modernization; no additional setting. Source implemented; focused platform verification and delivery pending.
## 2026-12-01 — Smart Tanks retention and selection refinement

Installed PC2b59ad86/112FB01C; Androidc91d639d/F1AE2179 prepared, phone offline (actual phone2A48A3FF). Smart Tanks retains its current eligible attacker, remembers other actual damaging attackers and falls back to the newest eligible one when current leaves. Native targeting remains unchanged. When all leave pursuit range, history clears and original patrol resumes. Empty group boxes preserve existing selection. Intentional modernizations, not claims about original behavior; TKT-317 review pending.
## Smart Tanks return-to-patrol correction — installed2026-12-01; user review pending

TKT-317 user found a snow tank returned but then stopped. Smart Tanks now hands a returning tank back to its original mission as soon as the script issues its next patrol movement; only active pursuit holds those commands. This repairs the modernization handoff, not original AI. Real unchanged-script snow and second patrol regressions now require continued original patrol legs, rather than only an internal phase flag. Attack range, hazards and other Smart Tanks behavior unchanged. Exact installed builds in PROGRESS.md.

## Smart Tanks installed PC/Android — user modernization,2026-12-01

Optional New Stuff setting, enabled by default. Friendly tanks wait/queue through temporary teammate bottlenecks; authored campaign enemy patrols react to confirmed damaging attacks, approach to return fire within a limited patrol band, then return to their retained patrol route. Both sides can briefly wait for nearby observed moving gates, falling back to normal routing when the wait expires. Physical collisions and terrain restrictions remain. Preserve friendly longest-range attack stopping, acid traversal and undiscovered quicksand first crossing. No new control gesture. Future AI adjustments require clarification Smart Tanks versus original-behavior correction. Installed PCc2ad57dc/985AB3CA and Android22ea463d/37C875E3; TKT-317 user review pending.

## Grounded boulder driving contact — TKT-316 installed PC/Android,2026-12-01

Tanks driving against grounded boulders keep physical collision without breaking the boulder. A descending top impact retains original dropped-rock damage. Requested intentional correction, always enabled by ordinary host; original-reference fixtures retain original behavior. User review pending; exact builds and checks in PROGRESS.md.

## Nonplanar liquid-cut face safety — installed PC/Android; 2026-11-30

TKT-314: original402000 assumes adjacent inside corners on a liquid-cut quad; a real model560 face can instead alternate above/below. The original then reads UV bytes as a fifth vertex index. Where that extra read has no valid geometry owner, the port now clips the known four corners as triangles0-1-2 and0-2-3 using the existing triangle cutters and parent material/shading. Valid original branches remain unchanged. This is an explicit rendering safety correction, not a claim of equivalence to original out-of-bounds reads, and changes no gameplay physics, damage or clocks. No new setting. Actual-model preflight/commit and normal Future1 validation recorded in PROGRESS.md; user acceptance not inferred.


## Mobile crane sensitivity scale — user requested2026-11-30; installed Android

New100% matches old175%, with25%..200% range and5% steps. Preserves actual saved gain/custom layout through version7 migration, except the newminimum clamp. Intentional mobile input modernization; no PC sensitivity change. Installedsource7e38c396/APKEA5C0A3D;3520 SDL+61group checks pass,74privatefiles unchanged. See PROGRESS.md for exact evidence.

## Loose-part side contact with boulders — installed PC/Android 2026-11-29; user review pending

TKT-309 is an intentional modernization requested by the user regardless of original behavior. A single loose tank part sliding against a grounded boulder's side keeps native contact/backout/momentum and is not squashed. Loose class0 squash requires a genuine downward top impact: the boulder is descending relative to the part and was previously above its top. Falling top hits, attached tank-member damage/crush and other resource classes keep existing behavior. Enabled by the ordinary PC/Android host with no new setting; original-reference fixtures leave the policy off. Both query orders and actual joined contact response pass the final301 optimized checks. Installed PC b79241a4/34CC397D and Android6d4188fe/BE7D65C7; structured TKT-309 validation pending. No main merge or user acceptance inferred.

## Softer home teleport cue — user approved 2026-11-27

Home teleport applies gain0.8 to its own sound event on PC and Android, through the existing positional mixer and FX-volume setting. Other uses of original sample4:92, other effects, the sound asset, pan/distance/pitch and departure graphics retain native behavior. This is an intentional cue-specific volume modernization; default sound-event gain remains1. Delivery state is recorded in PROGRESS.md.

## Precise stop at map boundaries — user requested 2026-11-27

Idle mouse input or released mobile input at a known map boundary explicitly stops horizontal rig velocity and clears retained input-filter history. Camera follow stops until fresh movement, preventing boundary contact glide or follow easing after release. Held direction/thrust/cruise or nonzero analog movement retains control, and off-boundary native flight remains unchanged. This is an intentional precision refinement to the native idle/contact behavior, shared by PC/mobile; delivery and focused validation recorded in PROGRESS.md.

## Assignment activates the full color group — user approved 2026-11-27

PC keyboard/controller and mobile assignment add the current selection to the chosen color, activate its sidebar swatch and select its entire group. Previously assigned tanks remain, moved tanks leave their previous color, focus stays with the assigning tank. Empty assignment recalls existing members. Original replacement/list-order/lifetime primitive is retained under this intentional modernization; one assignment acknowledgment, existing bindings, ownership and radar identity rules remain. Implemented delivery state in PROGRESS.md; no main acceptance inferred.

## Friendly explosive source/target lifetime safety — user approved; installed PC/Android 2026-11-25

Normal friendly-fired damaging area projectiles retain launch collision allegiance after their firing weapon detaches, dies or its raw UID is reused. This preserves existing same-team collision immunity without changing each weapon's object, scenery, terrain or liquid collision response. The genuine shared constructor captures host-only metadata; no native-private layout or saved data changes. Existing type7 stable allegiance for both teams remains; other enemy/neutral projectiles retain original allegiance rules. Friendly airborne explosive target loss cannot request an early explosion: type7 already has approved target-loss survival; type60 now retains flight/fuse when its original seeker finds no target. Original lifetime expiry, prior death flags, blast damage/radius/credit and ordinary detonation triggers remain. No Homing loose-part/tree/scenery collision policy is extended to other weapon families.

User expressly keeps the attached sticky-charge exception: destroying its attached target part also destroys the charge. Original common release, body retirement, tree squash and electrical teardown are unchanged. Airborne sticky charges still benefit from stable firing-source allegiance and retain their original fuse.

Recovered table audit covers all61projectile records:13area types,11with positive damage (7,17,27,37,46,47,48,49,50,51,60);39/54have no damage packet. Only7and60among damaging-area class callbacks have absent-target death paths. Returning55and guided57are nonarea and outside this requested explosive change. Source retention, focused normal-level validation and actual delivery recorded in PROGRESS.md. This is intentional modernization, not recovered native behavior or user implementation acceptance.

## Homing Rocks: only live enemy tank contact detonates friendly rocks — user approved; installed PC/Android 2026-11-25

Friendly-fired type7 Homing Rocks retain native physical collision responses without contact detonation for all admitted objects except actual live enemy tanks. Eligibility follows the contacted leaf's generation-safe physical root: a live class2 tank, not marked dead, with an opposing nonneutral owner. Non-tank structures/devices, boulders/resources, loose or attached nonenemy objects and powerups do not independently trigger contact detonation. Trees/grid scenery retain native backout/reflection without detonation. Existing native contact admission and same-team filtering remain; this adds no obstacle pathfinding. Physical liquid droplets remain nonblocking. Both teams' launch allegiance remains stable. Enemy/neutral fired rocks, other weapons, existing death flags, original lifetime expiry and eventual area damage retain prior rules. Blast damage still affects eligible nearby loose parts. Earlier part-only metadata and exclusions are removed, superseding the narrower policies below. Intentional modernization, not original developer intent; delivery evidence in PROGRESS.md.

## Homing Rocks stable allegiance and nonexplosive incidental contacts — user approved 2026-11-25

Both teams' type7 projectiles retain collision allegiance captured through the genuine emitter ownership reader at birth. Friendly-fired rocks physically collide with independent tank parts and damage-protected loose pickups, but those contacts do not cause detonation. Trees and solid grid scenery retain native backout/reflection without contact detonation for friendly rocks. These are physical deflections, not obstacle pathfinding. Physical liquid droplets are nonblocking for friendly rocks. Enemy/neutral incidental contacts, attached tank members, boulders/resources, structures/devices, ordinary ground, existing death flags, original lifetime, blast damage and damage credit retain their prior rules. The eventual blast still damages eligible nearby loose parts. Normal PC/Android hosts enable these intentional modernizations; source-fidelity fixtures default off. Delivery state is in PROGRESS.md.

The earlier friendly loose-part pass-through implementation is superseded: its admission exclusion and unused hook were removed in favor of genuine native physical response with detonation suppression. Historical installed records remain below/in PROGRESS.md; no competing collision owner is retained.

## Homing Rocks survive target loss — user approved 2026-11-25

Intentional gameplay modernization requested after original492780 behavior was explained: a deployed Homing Rock does not explode solely because its tracked target becomes invalid/dies. Normal PC/Android hosts enable the same policy for friendly and enemy weapons. Loss clears the copied target to the existing absent reference, leaves current velocity and all existing lifetime/death flags intact, and lets ordinary physics/contact/expiry continue. No retargeting, new collision immunity, changed explosion damage or reset fuse. Original-source fixtures can retain default policy off. Implementation/delivery/validation recorded in PROGRESS.md; this is not claimed native behavior or main acceptance.

## Normal-world shadow storage for modern viewports (TKT-275, 2026-11-24)

The normal renderer extends the original96-shadow scratch buffer to the genuine live graphic count (bounded1424) and retains16-bit host indices. This prevents dense widescreen/zoom views losing visible shadows; canonical original initial storage remains96. Geometry, terrain/water sampling, style, blending and source depth sort remain unchanged. This is a rendering-capacity adaptation to modern viewports, not recovered original capacity or a rule preventing overlapping ground shadows. Delivery and user validation state are recorded in PROGRESS.md.

## Mobile Training 1 screen advance (2026-11-24)

The added Magnet instruction uses the original input predicate and timer commands with the ordinary one-second guard before advancing to build-wait. Natural ten-second display remains. Opening-only rules retire before later lesson timers reuse their registers; desktop/controller source program remains unchanged. Regression checks bound the advance delay rather than merely checking eventual message order.

## Mobile Training 1 instruction sequence (user 2026-11-24)

Approved mobile opening teaches construction through radar, then crane dragging and Magnet operation as separate timed screens before the build-wait/GO handoff. Camera focus and the native radar arrow accompany the radar sentence and clear before movement instruction. This is an intentional mobile teaching adaptation; PC/controller original script is unchanged. Uses original mission interpreter and marker/camera actions, with one added ten-second presentation interval; later objective/failure logic unchanged. Exact validation and installed state are recorded in PROGRESS.md.

## Mobile gesture Help (user 2026-11-23; implemented/tested, not installed)

HELP beside BUTTON LAYOUT in shared mobile Controls opens a concise gesture guide from both the main menu and Pause. Existing menu frame, original button/X artwork and MenuListScroll are reused. Body uses the original credits font; GESTURES and bottom HELP retain the existing menu font. All-caps American spelling, bullets, no line-ending periods; explicit tank selection before two-finger force attack, separate drag/joystick instructions. Help changes no gameplay, preference or layout state, and Back returns to Controls while gameplay remains paused. This is an intentional requested usability addition. User is reviewing wording; Android installer packaging is explicitly paused. Tests/source delivery details are in PROGRESS.md; implementation is not installation or user acceptance.
## Fresh-install New Stuff defaults (user 2026-11-23)

User explicitly requests every New Stuff preference enabled by default except Camera Zoom. Shared fresh defaults: Part Highlight, Smooth Motion, Skyboxes, Tanks Push Parts and Group Selection ON; Camera Zoom OFF. Existing serialized choices still override defaults individually, without a forced settings migration or user-state rewrite. Applies to fresh PC/Android configurations and the requested standalone Android test APK. This is an approved preference modernization, not recovered 1999 behavior. No new controller/mobile minimap binding is added.
## Desktop Group Selection gesture revision (user 2026-11-23; installed PC)

User requests L2+Cross then drag on controller instead of modifier alone, so existing selection no longer prevents starting a group box. Keyboard counterpart is Shift+left-click then drag. Fresh modified primary-button down starts from the existing crane ground point with or without selected tanks; primary release consumes/completes the box, stationary press uses the original additive tank-selection click. Modifier alone remains available for ordinary interactions. Mobile long-press gesture unchanged. Host handles genuine controller Cross before normal click remapping, preserving commands outside group drags; focus/pause/disconnect cancels. Tests and delivery are recorded in PROGRESS; no acceptance inferred.

## Direct hits preserve loose-object motion (user2026-11-23, TKT-272; installed PC and Android)

User requests loose parts/boulders should not bounce on weapon hits, retaining damage and white feedback; confirmed catapult. Original497f70/496130transfer impact momentum. Requested policy retains existing velocity/motion of independent class0components and class9/subtype0boulders during direct projectile response; native damage/flash, projectile response/effects/audio, held loads/tank members and ordinary collisions/drops/rolling/blast forces stay unchanged. Enabled in normal PC/mobile host, no extra setting; original reference fixtures preserve baseline. Validation/delivery in PROGRESS; implementation is not user acceptance or main merge permission.

## Group Arrival — approved always-active modernization (user 2026-11-23, TKT-269)

User clarified Just make it default and Update android too. Ordinary gameplay always applies same-command group arrival, without a separate menu option. The earlier optional/off switch and GROUPARRIVAL setting are removed; the existing six-option New Stuff page is preserved. Followers may finish behind satisfied peers from their admitted group gesture, including a queue beyond native destination radius. Terrain, unrelated actors/orders and reservations stay blocking; native cleanup remains sole movement stop owner. This is intentional approved modernization, not observed original behavior. Original baseline is retained only for source-fidelity fixtures. Delivery/tests/actual installed identities are in PROGRESS; policy approval is not user fix verification or main merge acceptance.

## Opaque shield production miniature (user TKT-271,2026-11-23; candidate)

User explicitly requested cosmetic improvement to the original transparent centre in the Part-o-Matic next-up display. Only shield subtype7production miniature remaps source white255to an exact matching non-key palette entry (original palettes102), through the existing native cached-sprite reader. Background scratch key255and source transparent0edges remain. Original textures/palettes, world shield, HEALTH views and all other previews stay native. This is intentional modernization, not a claimed original bug. Candidate validation/promotion recorded in PROGRESS.

## Group Selection and scrolling — approved modernization (2026-11-22)

User approved a new OPTIONAL modernization named Group Selection in New Stuff for PC and mobile. Keyboard: holding Shift when no tank is selected anchors the rectangle; controller: L2 when no tank is selected. Existing selected-tank modifier mappings remain unchanged. Proposed/accepted mobile gesture is one-finger hold250ms then drag; immediate drag remains crane movement, chosen mode stays locked until release, stationary hold retains multi-select and a second finger cancels box without firing. The box may begin on empty play area, not necessarily a tank. Release selects friendly selectable tanks in the region through existing native selection/membership/radar-generation/feedback owners, not a parallel control group.

User refinement: box starts at the displayed crane ground selection point on every device. Mobile box dragging retains normal crane movement and follow-camera behavior; the anchor remains fixed while the endpoint follows the ground marker. Finger location only admits the world gesture, never determines the anchor.

User additionally requires New Stuff SCROLLING in main and pause menus: mobile drag, PC wheel, controller D-pad focus moves through list and scrolls it into view. Fixed header/Back, clipped list, no checkbox activation after drag. Existing button outlines/push feedback, hot-swap text and settings preserved. Add saved independent opt-in flag; no master modernization mode. This is approved intentional modern UI behavior, not claimed original behavior.

Primary benchmark: normal StoneAge1or3 -> enable Group Selection from New Stuff -> box two friendly tanks, excluding enemies/incomplete or stale actors -> ordinary selected-group move/attack/assignment remains usable. Test cancellation, focus/pause/disable and joystick/two-finger ownership. Existing playable baseline PC97af/E592shield; mobile synchronized sourcea03d7254 includes full5dancestry and verified shared shield/shadow functions with eight mobile owners unchanged.3387SDL+55group checks PASS; Android source merge only, not built/installed. Actual phone290/10FE and ready377/D30remain protected. One combined Android build after feature verification avoids duplicate packaging. Preserve current BLEMPY3save and no-phone-screenshot-without-asking restriction. Main remains unmerged; active core branch codex/group-selection. Defeat/retry audit waits for this explicit user feature;268PCvalidation remains user-owned.

## TKT-267 — magnet-drop-only tank powerup activation (2026-11-22)

Explicitly approved intentional modernization, always enabled by the normal PC/mobile host: tank contact alone must not consume/apply a powerup, including items previously selected/armed by magnet. Both tank sides retain the existing native rigid bump/push; Tanks push parts still controls navigation filtering. Deliberate magnet release supplies a separate runtime drop eligibility state; new selection and first ground/liquid/scenery/other-object landing clear it. Eligibility requires a live matching actor, no current magnet selection/parent, and actual clearance above ground. Original private armed byte, native timed effects/repair/rank, delivery particles/audio, deferred retirement and deployment crush are retained. Factory-specific intake remains its own original behavior. There is no new menu setting or invented native provenance claim.

Candidate implemented and final O2three-scope tested: actual friendly/enemy slowdown/ceasefire ground-push and deliberate-drop paths, ordinary promotion recipients, singleton/both-query rigid admission and original adjacent contact/crush cleanup pass. Normal PC054d50c5/85365E0D and Android290e880d/APK10FE5319 installed/readback audited, private state preserved, no launch. TKT-267 is USER-passed/resolved at revision4 against normal PC85365E0D on2026-11-23T00:14:03.934Z. Later installed PC4e8a20f9/7CEA7B93 preserves the same rule. This acceptance is specific to the modernization, not wholesale branch/main acceptance. Existing original-behavior fixtures retain explicit default policy opt-out while the ordinary host always enables the user rule. Core owns coordinated PC/Android delivery; no main merge or user verification inferred.

## Mobile palette terminology follow-up (user2026-11-22)

User requested CYAN instead of BLUE for the first mobile palette label. This is a display-name modernization only; original group index, swatch artwork, radar colour mapping and native membership are unchanged. All-caps styling is preserved.

## Mobile instruction wording and readability (user2026-11-22)

User requested touch-accurate training instructions and modest MOBILE-only enlargement of training text, group palette text, timer, score and bottom object labels. All eight original training text tables are retained; touch-only presentation translates ten control lines. Keyboard/controller wording and original dialogue timing remain intact. Instructions describe real existing touch targets/gestures: Magnet button; crane placement followed by play-area tap; on-screen joystick for fast flight; two-finger forced-attack toggle; Part-o-Matic supply-panel tap for health/line mode. This is approved presentation modernization, not recovered original input wording.

Training and normal bottom readout glyphs retain indexed colours/transparency and grow8/7; palette title/colour/help text grows proportionally, with the exact hold-to-assign-selected-tanks-to-group instruction on two lines and the tap reminder removed. PC presentation remains unchanged. Development/build/install/acceptance states are in PROGRESS.md; source tests alone do not claim phone acceptance.

## Confirmed-hit mobile feedback and menu visibility (2026-11-21)

User-requested mobile haptics observe actual projectile damage while the firing weapon is visible, plus on-screen rock destruction. Feedback is bounded and coalesced; UI presses use a firmer system effect. This is presentation modernization, not a recovered damage rule. Menu cameo tanks target only exposed sheep instead of animals covered by the menu. Source/build/validation state is recorded in PROGRESS.md; hardware feel requires the installed phone update.

## Mobile gesture simplification (2026-11-21)

User-authorized touch Attack refinement: remove ATTACK text near Magnet, require live local-tank selection to latch two-finger Attack, auto-clear latch when selection becomes empty, and clear selection callback before scene teardown. Independent physical controller/keyboard modifiers retained. Tested but not installed; source/build state in PROGRESS.md. Stronger UI and on-screen-weapon confirmed-damage haptics (including factory targets) separately requested and pending source-hook integration.

User-defined palette terminology now Blue, White, Yellow, Red, Pink, Green (Grey/Purple renamed White/Pink). This is wording only; source group numbering and original colours/artwork remain intact. TKT246/247 native ownership/face-colour corrections are faithful bug fixes; friendly hover modernization remains available.

Current installed97bb8ecb/APKA77EF4A1 includes these palette refinements plus full verified coreb3afd1c1 bug fixes. Shared shadow/field/overload behavior is recovered native correction, not a new modernization. Prior user pass for TKT245 remains attached to its original build; latest minor follow-up delivery does not manufacture a new user verdict.

Latest user refinements: both completed palette tap/hold actions play menu sound0 only (omit click-up); third group label Yellow; entire sidebar gap below minimap and above Part-o-Matic Tab shortcut opens palette, including space around swatches. Minimap/supply targets retain priority and original Q/Tab shortcuts. No changes to group-number mapping or native group membership.

User requested highlighted original swatch colours in the expanded palette: normal sidebar publishes state2 rather than dim state0, preserving each era's artwork and actual world palette. Installed d8397532/APK6BA03298; human touch/haptic/gesture validation TKT-245 pending. No change to native sidebar's selection rules or group ownership semantics.

Palette follow-up: user requests original menu click feedback on both short-tap group recall and long-hold assignment; completed actions emit existing menu0/1 sounds, canceled/outside touches silent. Normal frontend binds sound at gameplay entry and pumps existing queued release audio during play. No new sound design or group-state semantics.

User subsequently authorized implementation of enlarged group palette: tap anywhere across original colour strip; six larger choices reuse current era's exact indexed artwork and actual world palette. Tap recalls,400ms stationary hold assigns through native number/Shift-number actions. No Assign/Recall/Cancel buttons, no selected-group subtitle or yellow outline around original strip; outside press cancels without leaking world actions. Original NEWHEAD typography retained. Assign layout slot remains file-compatible but retired from hits/drawing/editor. Light system haptics for Magnet touchdown, command/selection and menu activation; no dragging or continuous slider feedback. Uses Android View KEYBOARD_TAP without overriding system touch-feedback settings or requesting vibration permission. Intentional mobile modernization, not claimed original behavior. Final build/delivery state in PROGRESS.md; phone install paused by user.

User-authorized intentional touchscreen modernization:250ms stationary world hold for scoped Shift/Multi-click; fresh stationary two-finger tap toggles Attack and replaces Attack button. Implemented/tested/packaged in9818ffcf, not installed due explicit Wi-Fi pause. Existing tap/drag/pinch safeguards and physical modifiers retained. Enlarged colour-strip palette to replace Assign is review-only mockup, not approved or queued for implementation. Exact delivery state in PROGRESS.md.

## Shared Android / PC delivery ownership (2026-11-20)

User requested that core development keep Android current with PC, preserving occasional Android-specific controls/menu changes. Shared fixes are integrated on codex/android-core-sync; platform delivery remains separate from main acceptance. Original Smooth Motion remains selected on both platforms.


## PC controller haptic feedback — disabled; repair explicitly paused (2026-11-22)

User requests mobile-equivalent feedback for PC controllers. Existing native post-commit damage/rock presentation observers are reused; feedback never changes damage, RNG, collision, credit, lifetime or mission rules. Supported already-open last-input controllers receive light UI pulses and visible-source confirmed-hit pulses, bounded/coalesced like mobile. Keyboard/mouse, pause damage, focus loss, offscreen source, invalid generations and unsupported hardware remain silent. UI amplitude/duration are a controller presentation choice; impact strength and spacing use the existing mobile mapping. Backend disabled on Android so its accepted phone behavior retains one owner. Historical implementation passed17SDL +30native endpoint checks. The user later reported incorrect controller vibration and explicitly requested disablement with repair paused until they ask again. Current PC backend stays disabled (TKT-264/deferred); do not tune or re-enable it. Preserve the backend/history for that pause, and keep Android phone haptics enabled and separate.

## Tanks push parts — expanded candidate (2026-11-22)

User names setting exactly 'Tanks push parts' and extends it to enemy tanks and loose powerups, with tanks able to start beside clutter. UI renders original ALL CAPS. New TANKPARTPUSH saved key reads the old FRIENDLYPARTPUSH key for compatibility. Eligible route requests now cover every actual active tank owner and only independent singleton tank components/class20 powerups (including native unpromoted scene objects); parented/captured/held/seeking/protected objects and assembled groups remain obstacles. Native collision, damage and assembly behavior stay unchanged. The original private arming field remains, while current tank-contact activation follows the user-accepted TKT-267 magnet-drop-only rule above. Airborne/wet mode no longer independently blocks loose-object route filtering: source factory ejection genuinely leaves a fresh independent part free in flight, and a free flag does not itself mean parented or unpushable. Native geometry still determines whether actual contact/push occurs, and original terrain/liquid restrictions remain authoritative. This is intentional modernization, not an original-game rule.

O0 actual normal routes prove friendly powerup pushing, enemy part/powerup contact, four adjacent starting part kinds, actual radar pickup/drop rebuild beside clutter, and unpicked original StoneAge2 fresh pebble cannon output. Simple settled factory case already worked before this extension; exact user obstruction remains un-reproduced, so do not claim a separately proven original factory physics fix. Final optimized/combined mobile validation pending.

## Friendly tanks push loose tank parts — implemented candidate (2026-11-22)

User replaces pass-through proposal with physical pushing. Opt-in FRIENDLY PART PUSHING in both New Stuff menus; default off. Only local friendly route queries omit dry grounded singleton tank parts, leaving genuine original native contact response to push them. Original occupancy stays authoritative for enemies and noneligible objects; held/falling/carried/assembled/protected parts remain obstacles. All four part kinds complete actual StoneAge1 controlled-placement route without health loss in O0 checks. Final optimized validation and installation pending; no user acceptance/main merge claimed.

## Friendly part pushing — user requested, candidate only (2026-11-22)

Friendly tanks should route through loose grounded tank-part clutter and physically push it aside. This supersedes the same user's initial request to ignore those collisions entirely; no pass-through code was implemented. Optional New Stuff control, initially opt-in; original navigation/collision mode retained. Use genuine contact response where suitable; preserve construction/magnet/cargo, falling-part interactions, enemies, rocks/resources, terrain/water and combat. Eligibility, physical viability, implementation and normal-level tests are still pending. Do not present this as original behavior or an installed feature. Current running/background apps must not be interrupted for delivery without user's finished-session confirmation.
2026-11-20 native world-canvas prerequisite (tested, not installed): approved smooth redraws retain one native chrome progression per real game tick using a port-only graphic-allocation-owned redraw stamp. Native reveal program/percentages and explicit raw clock stepping remain unchanged. Training1/StoneAge1 repeated-frame and viewport tests verify stable source anchors/reveal state; padding does not expose offscreen water. This implements the existing smooth-presentation convention rather than a new gameplay rule.

2026-11-20 TKT133 renderer integration prerequisite (implemented/tested, not installed): preserve user-accepted TKT155 final-color palette pulse through original cached/polygon queues by exact live graphic/packet ownership and one post-shading remap. Native shade/mode bytes and physical pickup eligibility are unchanged. Training1 actual mission objects exercise37 main packets/1956 covered changed pixels; cached/polygon blend, opaque overwrite, distortion and stale-generation checks pass. Normal playable identity remains6352d828 until full object-host activation is verified.

2026-11-19 shared native renderer portability: existing accepted widescreen/zoom requires a variable visible world rectangle while keeping original polygon/cached sprite pixel proportions. Native framebuffer border remains48 horizontal/36 vertical pixels. Merely changing405310 output extent would scale polygons but leave cached sprites unscaled; preserve the original736x552 orthographic scale/camera reference and translate the bottom-up pixel origin for the taller padded destination, with actual source view/clip bounds reflecting the new viewport. This is implementation of the accepted variable viewport, not newly observed original widescreen support. Default640x480 must retain original arithmetic. Validation/installation state is in PROGRESS.md.

2026-11-15 TKT-201 installed in normal sourceb9466810/SHA50F17386: loaded native save label now prefills qualifying campaign/TimeTrial score name entry through existing glyph/editor/store rules. Cross or Options confirms on release; Circle removes one letter on down only; keyboard editing/Escape remains. Long labels are restricted to supported glyphs and visible field width; unnamed saves remain blank. No separate persisted name/profile system. Nine optimized UI/course/retained-feature gates pass; explicit user/controller validation pending, no acceptance/main merge inferred. TKT-200visible-world outcome/retry centering is installed in the same build as a user-requested modern viewport layout correction, using original artwork/fonts/audio/timing. It is not claimed as observed original behavior in every modern aspect/zoom configuration.

2026-11-15 TKT-201 (explicit user-requested; candidate, not installed): prefill qualifying leaderboard name entry with the label of the currently loaded native save. Cross or Options confirms; Circle removes one letter while editing; keyboard editing/cancellation remains available. Reuse the existing name editor, native glyph/width rules and high-score store. This is an intentional controller accessibility modernization, not observed original behavior. TKT-200separatelyrequests end artwork centered in the current visible world aperture, excluding sidebar; original artwork/audio/timing remain unchanged.

2026-11-13 TKT-163 installed source1f2a7a2f/SHA14659DE3 with exact coverage mask122C5858. Actual Future6 pixel/sky and normal host checks passed; structured visual validation pending. Skyboxes default, chosen profile/art/colors and protected menu buttons unchanged; TKT-164 original boss icon installed alongside it.

2026-11-13 TKT-163 (repair of existing approved skybox modernization; source verified, executable installation pending): Future6's existing Final Inferno profile was suppressed by a missing coverage cache despite Skyboxes enabled. Generate the exact original terrain-blitter coverage mask for final terrain and automatically include masks with future level preparation. No sky art/color changes, black color-keying, gameplay rules or new default setting. Actual Future6 frame checks preserve every covered terrain pixel when toggled. Boss minimap TKT-164 is recovered original behavior and is not a modernization.

2026-11-12 TKT-155 user-verified after correcting the stale taskbar launch path to installedBD65BC97. User confirmed the highlight displays properly; ticket146/TKT-155 revision13 resolved/passed. No further intensity change was needed. This acceptance concerns the requested pickup-glow modernization only.

2026-11-12 TKT-155 corrected contrast installed inBD65BC97:34 focused checks establish brighter actual composed pixels for all requested categories; original52 enemy hover regressions pass. Fresh structured validation requested; user visual acceptance pending.

2026-11-12 TKT-155 reopened: correct the compositor pulse to use native palette row24+strength for already-shaded pixels, with no remap at strength0. Earlier16+strength reapplied the base lighting range and did not establish visible brightening. This remains the requested pickup-glow modernization; no change to physical eligibility, original enemy lighting, or stored artwork. Candidate pixel contrast checks added; not installed yet.

2026-11-12 TKT-155 installed development build86082177: eligible pickup-object whitish pulse uses existing enemy phase/strength and native palette in a transient exact-instance compositor override. Stored artwork/base lighting, transparency/shadows, pickup rules and hit feedback retain their owners.26 focused pickup and52 enemy hover checks plus world/frontend regressions pass. Structured user visual validation pending; no acceptance/main merge inferred.

2026-11-12 TKT-155 (user-requested; candidate, not installed): extend the existing enemy whitish hover glow only to actually magnet-pickable loose parts, boulders, sheep and powerups. Arbitrary green-arrow destinations are excluded. Pickup rules, base lighting, hit/recovery feedback and stable actor identity remain authoritative. Implementation/validation pending.

# Intentional modernizations

2026-11-11 TKT-139 installation: normal sourceb317d40a/SHA9B9FC04F now supplies the sidebar-aware timer/score/name anchor. Optimized build and existing735 HUD,15 sidebar-view/framing and375510 sidebar checks pass. Structured visual validation is pending in TKT-139; no user acceptance or main merge inferred.

2026-11-11 TKT-139 (user-requested; candidate, not installed): hiding the left sidebar shifts the timer and score left by160 logical pixels, retaining the12-pixel inset from the world aperture. The delayed hover name shares the timer anchor. Showing the sidebar restores the original180/400 HUD positions. The existing T/controller view action, mission time, score and original font/palette retain their current owners. This is a requested layout modernization, not observed original behavior.

2026-11-10 TKT-129 (user-requested; installed source053d487d/SHA AADAEC77, explicit user validation pending): keyboard Esc follows existing menu Back routes and opens the original quit confirmation from the main menu. Held repeats are consumed; a current confirmation/save-name edit is cancelled before leaving its screen. Pending button actions are cancelled when navigating back. Controller Back behavior remains its existing separate behavior. This is a requested keyboard modernization, not observed original behavior.

2026-11-10 TKT-124 (user-requested; installed sourcec2b44de0/SHAD9C414F1, explicit user validation pending): Return and keypad Enter press/release the focused frontend menu button through the existing click/audio/action path. Repeats and unarmed releases do not activate items; Alt+Enter retains fullscreen behavior, and save-name/confirmation input keeps its existing controls. This extends TKT-122 keyboard navigation and is not claimed as original keyboard behavior.

2026-11-10 TKT-122 (user-requested; installed frontend sourcea46b5ee6/SHA62BBF0DF, user validation pending): arrow keys navigate frontend menus through the same existing controller focus graph, including row-by-row campaign/training order. Existing gameplay pause arrow adjacency remains shared with controller input. This is a keyboard accessibility modernization, not observed original behavior.

2026-11-10 TKT-116 (user-requested, implementation under test): delayed HUD names may identify the actual item inside an active forcefield. The ordinary two-second name delay and original source name tables are reused. A separate read-only candidate query admits protected components and serialized powerups for naming; ordinary cursor, click, pickup and attack eligibility retain their existing rules. This is an intentional information-display modernization, not claimed original behavior. Installed in normal source4eb60b87/SHA13B70C92 after protected names33 and shared optimized checks; explicit user verification is pending in TKT-116.

2026-11-10 approved green-cursor movement improvement (TKT-114): when hovering scenery near a valid travel point, movement uses the ground coordinates under the green cursor instead of snapping to the scenery center. The user explicitly approved this after reviewing that original43f350 snaps scenery clicks to its origin, original4a2790 blocks occupied scenery cells, and43f250 gives one selected tank zero extra arrival radius. This is an intentional interaction modernization, not recovered original leniency. Water/tread admission, original single/group arrival radii, pathfinding and Ctrl point-attack targeting remain unchanged. Installed in normal build1BE96609/source8e1d5d8e after focused and shared navigation/campaign/menu checks; user gameplay validation is pending in TKT-114.

2026-11-10 boulder stacking decision — superseded by TKT-130 native-game observation: the user verified that the lower stationary boulder slides aside while the dropped upper boulder falls almost vertically. Replicate that as native behavior. The earlier isolated exact-center stacking result is retained as historical test evidence, not proof of correct full-game behavior. This is a fidelity correction, not an anti-stacking modernization. The verified incline-jam fix remains.

Keep recovered original behavior separate from requested changes and temporary approximations. The user will identify which category they intend for future requests; record that explicitly instead of silently treating a change as original behavior.

2026-11-10 TKT-103 (user-requested controller refinement, acceptance pending): on campaign selection, left/right traverses enabled campaign emblems in visible row order. It finishes the top row before continuing to the next row; left reverses that sequence. This replaces the nearest-direction choice that could jump from Time Trial to Industrial before Stone Age. It retains original artwork, hover/click/audio paths, campaign availability and numbered mission selection. The user specifically identified campaign selection rather than the first Standard/Tough Game screen. This is a controller modernization, not recovered original keyboard/mouse behavior.

Installed in the normal combined copy as source1b95ae36/SHA785CAD1B;110 controller navigation checks andretained menu/gameplay lifecycle gates pass. Structured TKT-103 user validation pending;main merge andmanual acceptance are not inferred.

2026-10-24 decision: the user approved merging the DualSense controller trial into ongoing core development. The controller mappings, menu navigation/click timing, cursor handoff and launch skip described below are accepted input modernizations for the native game. Haptic and adaptive-trigger output remain deferred.

2026-10-24 forgiving sheep placement (requested, verified140 actual L0/L1 placement checks): the user asks for greater leniency between putting sheep on the treadmill and recycling them. For useful independent sheep near the intake, drops outside the central half-width favor treadmill attachment; ambiguous inner-edge placements move to a stable radius just outside intake/body clearance. Clearly centered drops can still recycle sheep, and exhausted/ineligible sheep keep existing rules. This is an intentional interaction modernization. It does not resize original intake geometry or change intake handling for parts, crates or powerups.
2026-11-14 integration correction: forgiving treadmill placement stores its selected radius as the native signed fixed-point word, rather than leaving an arbitrary floating radius that the original treadmill class cannot consume. The accepted wider safe placement policy is retained; this is representation repair at the modernization producer, not a new original-game rule.
2026-11-18 native attachment integration: the same approved placement test and selected fixed-point radius/angle now feed the shared original local pose, physical/spatial parent, animation and worker-count commit. That explicit placement input bypasses the source-only fit/occupied-child decision, preserving the already approved policy. Ordinary base contacts use original43c870/4233e0 fit/rejection rules. This changes the attachment implementation, not the approved placement policy.
2026-11-18 physical-root connection: native factory leaf contacts and the portable contact path now share preferredSheepTreadmillPlacement. The same approved center/clearance/radius/angle policy reaches the native attachment plan before ordinary intake/base routing; full native physics does not silently bypass the modernization. No new placement policy was introduced.
2026-10-24 controller quit prompt and launch skip (pending manual acceptance): A controller-activated quit prompt displays `ARE YOU SURE? X/O` for the existing Cross confirm and Circle cancel controls. The recovered mouse prompt remains `Y/N`, and keyboard Y/N still works. Any fresh key, mouse button or controller button skips the complete launch animation sequence. These are user-requested input modernizations, not recovered original menu behavior.

2026-10-24 DualSense menu click timing (pending manual acceptance): Cross holds the highlighted menu button down for the physical press, releases it with the controller, then allows the menu action after the released frame has appeared. A quick tap gets one rendered frame in each state, with no fixed hold time, to stay close to mouse-click pace. Rapid click-up audio is queued behind the click-down sample so both can be heard. This is a user-requested controller interaction refinement, not recovered original timing.

2026-10-24 DualSense main-menu trial (pending manual acceptance): D-pad or either stick moves the existing menu highlight among enabled choices, with a short stick-held repeat; Cross activates the highlighted original widget and Circle returns to the preceding menu or cancels quit confirmation. Campaign, training, time-trial, credits and sound-option screens use the same navigation; sound sliders remain controllable through their original arrow widgets. This shares the original hover, click, help and sound paths, hides the software mouse icon after controller input, and leaves mouse input available. It is a user-requested input modernization, not recovered original menu behavior.

2026-10-24 current DualSense trial mapping (pending manual acceptance): either stick steers the crane and context pointer through the same 3.6-exponent curve, Max 12; the stronger deflection wins. Holding R1 or R2 activates V flight, retaining its built-up speed and heading through a centered stick; a small directional tilt changes heading without slowing. L1 or L2 supplies Shift, including modified command clicks. Cross sends command/left click and Square toggles the magnet/right click. D-pad left/right highlights a swatch, up recalls it, Shift+up replaces it with selected tanks, and down toggles the sidebar. Circle removes selected tanks from groups, Triangle returns to factory, and Options pauses or fully skips dialogue; any other controller button advances dialogue one text step. L2/R2 activate at 25% travel and release at 15% to avoid repeat activation. The in-game tuning editor remains removed. Controller input hides the software/system mouse icon until keyboard or mouse input; gameplay targeting stays visible. Haptics and adaptive triggers were investigated but explicitly deferred by the user. This supersedes earlier controller trial mappings below; it is user-directed modernization, not recovered original behavior.

2026-10-24 DualSense trial (pending manual acceptance): user-selected controller mapping is an optional input modernization. Left stick steers the crane and its existing context pointer together; right stick is unused. After the first live trial, the user requested an exponential radial stick curve: the initial 18-pixel response is near the curve midpoint and full deflection defaults to the recovered C hold-speed ceiling of 20 fixed flight units. Controller steering feeds the existing physical view-vector packet directly to retain smooth diagonal control; the original mouse filter remains unchanged. Live trial tuning uses R2+D-pad up/down for exponent (1.0-8.0, default 4.1, steps of 0.2) and L2+D-pad up/down for full-stick flight speed (4-40, default 20, steps of 1); the user requested that the values and editing instructions stay onscreen during gameplay instead of expiring, and the values reset when the game restarts. L1/R1 are now right/left click, respectively. L2 ramps toward fast V flight, and R2 acts as Shift for left-click and group assignment. D-pad left/right changes a highlighted one of six swatches; Cross recalls it, R2+Cross replaces its membership with selected tanks. Circle removes selected tanks from groups, Square toggles the sidebar, and Triangle returns to factory. While a dialogue sequence has control, any controller button advances one step and Options skips the entire sequence; Options opens/closes pause during normal play. No separate C button binding exists. After controller input, the software/system mouse icon is hidden in pause, dialogue and frontend menus until real mouse or keyboard input arrives; the gameplay targeting marker remains visible. The controller branch builds a separately named trial executable and leaves the standard game executable unchanged. This mapping is user-directed, not recovered original controls; revised play feel and acceptance are pending.

2026-10-24 temporary campaign testing access: at the user's explicit request, implemented campaign entries remain available by default throughout development, including direct executable launches without shortcut arguments. This does not award completion or change earned sequential progress. --lock-campaign restores original campaign admission for comparisons; --unlock-campaign remains supported. Unimplemented levels cannot start. This is temporary development access, not recovered save/profile functionality or a permanent campaign-design change. This default supersedes the earlier shortcut-only opt-in rule.

2026-10-21 context-marker smoothing: at the user's request, the saved Smooth motion option now also blends cursor/crane-context marker position, analytic yaw and pulse scale, plus range-ring point positions. Both levels use shared fixed-tick snapshots; compatible displayed marker positions also carry interpolated depth into ordinary scene sorting. Mode/target/visibility changes, large jumps and pause/focus/option resets snap rather than bridge unrelated interactions. Original target queries, click colors, simulation cursorPoint, spin clocks and authored model-sequence timing remain authoritative. This extends the retained presentation modernization; fresh manual acceptance of markers is pending. The user explicitly deferred projectile interpolation for later.

2026-10-21 smoothing retained by user request: after trying camera/crane and object interpolation, the user explicitly wants to keep it and be able to turn it off later. Adopt this presentation modernization in the development build with Smooth motion On by default. Both pause menus now expose Smooth motion: On/Off; selection saves immediately to the existing local native-settings.ini and carries across levels and later runs. Original simulation/input/physics and authored animation clocks remain unchanged. This accepts the scoped interpolation feature, not unrelated pending campaign or physics work; main/release promotion is not implied. Older opt-in/default-off descriptions below are historical.

2026-10-21 object-motion extension: the user says they strongly prefer the carrier/camera interpolation and asks to apply it to other objects, specifically including boulders. The optional shared trial now also interpolates registered tank-member and independent-body translations and selected-radar marker positions. Body histories use stable component indices plus group membership, model/type/incarnation, contact flags and visual-override transitions; new/dead/regrouped/relocated bodies snap. This does not change boulder collisions or solve reported stacking physics. Projectiles, transients, mesh poses and painter depth order remain on their existing presentation. The camera/crane preference is user-confirmed; extension acceptance, default adoption and merge are still pending.

2026-10-21 optional smoothing trial: the user requested implementation and testing of render interpolation. `--smooth-motion` opts into camera follow and crane/magnet/carried-component translation interpolation in Stone Age 1 and normal Training 1. The original49ms simulation, input sampling, physics, commands and animation sequences remain intact. This is a presentation-change trial, not recovered original behavior or accepted default presentation; the user's final classification/adoption is pending. Previous/current snapshots add up to49ms display latency, and meshes still use original discrete yaw/banking/wing poses. Tanks, loose-body/projectile motion and render depth ordering are not interpolated in this first pass. Pause/focus handoffs, changed held identity/visibility, camera relocation and large actor jumps snap to authoritative state. No separate review executable or new in-game inspection control was created.

| Change | Classification | Status |
|---|---|---|
| Alt + WASD pans the shared world camera at three times its normal speed | **Modernization, explicitly requested by the user** | Historical adapter retained in Training; removed from Stone Age on2026-10-20 at the user?s direction after checking original input bindings |
| Mouse-wheel world zoom, with fixed-size HUD and cursor anchoring | **Modernization, explicitly requested by the user** | Deferred: needs variable world viewport rendering and a shared inverse input transform; no partial zoom installed |
| Enter skips the current Training dialogue/camera sequence to the next playable control handoff | **Modernization, explicitly requested by the user** | Accepted in v0.3.12; feature retained |
| Music/FX knob dragging remains active when the pointer leaves the knob's vertical hitbox; ends on release, focus loss or screen change | **Modernization, explicitly confirmed by the user** | Accepted in v0.1.1; retained in v0.2.0 |

The slider change retains recovered value formulas, endpoint clamps, artwork and arrow/track behavior. Original held-input evidence did not establish independent knob capture; the extended drag tolerance is intentional.

2026-10-19 gameplay-priority decision: keep zoom deferred through Stone Age contact, activation, movement and crane integration. The recommended milestone is shared world-rendering/input transforms, after those gameplay paths are stable enough to exercise together. That milestone may come substantially later; no large rendering refactor is authorized solely for zoom in this gameplay session. Preserve default1x scale, wheel-up/in and wheel-down/out, fixed HUD, accurate picking/targeting and preferably cursor-centered anchoring. Stretching the complete frame is not an implementation. Alt+WASD remains unchanged and pending manual acceptance.

Camera controls (2026-10-19): normal WASD and arrow speeds remain unchanged (Training240 logical pixels/s, development preview500); either Alt key triples WASD axes while held, with simultaneous directions and ordinary bounds. Arrow-only input retains normal speed. This changes camera input only, without changing map scale, mouse/world transforms, HUD, selection, crane or combat controls. Zoom remains a separate follow-up: current frame/water/scenery rasterizers assume640x480, Training bakes sidebar/dialogue into that buffer, and crane/drive/combat pointers and overlays assume unscaled camera offsets. A reliable implementation must parameterize the world viewport, composite it inside the fixed HUD aperture, and share forward/inverse transforms with all picking, targeting, markers, culling and camera bounds. It should reuse prepared assets, begin at1x, clamp zoom, anchor at the cursor where bounds permit, and verify each interaction at multiple window shapes before acceptance. No application-wide stretch or zoom-only picking approximation was added.

Original progression locks are a reconstruction requirement, not an unlock modernization. The temporary SDL help/credits font is an approximation, not a recovered font. Credits spacing and larger-window/file-logging choices are documented in their feature records; this table does not invent a user classification for them.

A standalone pre-mission briefing screen is not currently established by original-build evidence and has not been approved or implemented as a modernization. See [mission-briefing research](MISSION-BRIEFING.md).

Training script test controls (G three-part fixture, U disassembly, keyboard movement and Space narration-skip signal) and SDL message presentation are temporary inspection approximations. They have not been classified or approved as modernizations; see [Training integration limits](TRAINING-PROGRESSION.md).

The first crane grabbing slice uses a temporary right-click toggle, pixel targeting, pointer carry, integer landing and simplified falling. These are inspection approximations, not recovered original controls/physics or approved modernizations. Original top-member detachment, protection/control gating and release offsets are documented separately in [crane findings](CRANE-GRABBING.md).

The contact-physics branch replaces simplified falling in the interactive crane modes with recovered force/contact rules and a portable partial solver. Its box geometry, penetration rollback, portable slope-vector rounding/support thresholds, tree contact approximation and inspection movement remain temporary approximations, not approved modernizations. Legacy capture fixtures retain the older isolated fall path. See [contact physics](WORLD-CONTACT-PHYSICS.md).

The user reported a low crane sightline during physics testing. Interactive hover/carry clearance is raised to3.2 world units as a temporary inspection adjustment. Original crane flight height remains unresolved; this is not classified as a modernization. Ground friction and switch sensor-only collision flags are corrections supported by original evidence; see the contact physics follow-up.

The radar/tree lock repair adds temporary canopy support and side-contact depenetration to the portable solver. These are reconstruction approximations, not recovered original tree landing rules or approved modernizations. Physical modes also remove the earlier inspection restriction that blocked all pickups while any release was falling; one carried part and tutorial protection remain.

The user subsequently confirmed that items always slide off trees in the original game. The temporary permanent-canopy resting state is superseded by slide-off behavior. This outcome is a reconstruction requirement based on that comparison; bounded escape-direction search, temporary contact plane and slide speed remain approximations pending exact recovery, not approved modernizations.

The user clarified that part pitch/roll on slopes is original behavior to reconstruct. Terrain alignment now uses the recovered five-point/table path and rotation order; initial pickup preserves orientation rather than inventing a reset. Runtime mesh rasterization, yaw-only collision bounds and stack tilt propagation remain approximations. Adjacent solid contact resolution/escape-route checks also remain portable solver approximations. See [terrain alignment](TERRAIN-ALIGNMENT.md); no new modernization is classified.

Continuous incline reversal now bypasses the low-speed snap/sleep in the portable adapter while downhill motion is unblocked; this matches the user request but is not a recovered exception in the original force function. Carried/tree angular motion uses recovered velocity-driven rotation, with sampled pointer displacement, viewport culling, generated trig and retained canopy response explicitly approximate. These are reconstruction work, not newly approved modernizations; see TERRAIN-ALIGNMENT.md.

Carrier recovery supersedes continuous held rolling: original attachment parents the part and excludes free physics. The viewer now separates pre-contact attraction and captured translation. Fixed-yaw pointer carrier,3.2-unit clearance, approximate seeking/contact point and capture tolerance, and zero release momentum remain inspection approximations. Opposing-bank support uses recovered restitution with approximate multi-contact geometry. Neither change is a newly approved modernization; see CRANE-GRABBING.md.

World action SFX use recovered original samples and event mappings, with the original silent pickup callback retained. SDL playback, estimated camera listener and partial-contact impact timing are reconstruction approximations, not newly approved modernizations. See WORLD-ACTION-AUDIO.md.

Moving-part pickup removes a temporary airborne-flag inspection restriction, as requested and accepted by the user. Basic tank activation/driving uses recovered statistics, radar rates and steering with temporary left-click controls, selection/destination markers, grid navigation and partial grounded propulsion. These are reconstruction/inspection adapters, not newly approved modernizations. See [tank movement](TANK-MOVEMENT.md).

Tank sounds use recovered original ready/selection/order/radar-removal responses and movement-engine clips/policies. Estimating force from the portable driver, observing ownership at simulation boundaries, source-key allocation, stale-response cleanup and SDL continuous playback remain explicit reconstruction adapters. None is a newly approved modernization. See [tank audio](TANK-AUDIO.md).

The bird/magnet visual rig uses original discrete meshes, wing sequence and active squash/stretch transforms. Pointer-derived flight velocity/banking, existing carrier height/targeting, adapter magnet-state binding and portable rasterization remain reconstruction approximations. No new modernization is classified; see [bird/magnet findings](BIRD-MAGNET.md).

Bird wingbeat events and Training protection wrappers reconstruct original behavior. Fixed forcefield lighting, tick-based chromatic timing, portable palette rendering and shared box contacts remain reconstruction approximations, not newly approved modernizations. See TRAINING-FORCEFIELDS.md.

2026-10-16 audio balance: the original wingbeat sample and event timing stay intact. The SDL viewer applies a 0.6 per-bird playback gain after the user reported that wingbeats were too loud. This is an inspection mix adjustment, not measured original Miles gain or a new approved modernization.

Tutorial highlights reconstruct the original sequence7 arrow sprites above script-selected objects. The current viewport/bounds and tick phase, unchanged inspection picking and unresolved alternate original bounds branch remain reconstruction limits, not newly approved modernizations. See TUTORIAL-HIGHLIGHTS.md.

Training presentation follow-up: original 3D command cursor meshes, click palette sequence and selected-radar sprite replace temporary green/yellow inspection overlays. Original font3 is recovered; centering the complete message is user-requested viewer placement, not established original layout. Requiring the plate center beneath a complete grounded tank's tracks was a user-requested inspection boundary adjustment: original Training condition2 queries coarse spatial buckets. On2026-10-22 the user approved withdrawing that stricter adapter and restoring original bucket occupancy after reporting small button contact areas; this restoration is original-behavior fidelity, not an enlarged modernized hitbox. The interpolated top-entry assembly fix corrects a reproduced miss in our discrete contact solver without enlarging hitboxes; the original full half-step solver remains unported. No new modernization classification is assumed. See TRAINING-PRESENTATION.md.

Training text/sidebar follow-up supersedes centered text: the user corrected placement to the top and described gradual reveal with sound. Further recovery resolves original panel-mode text rectangle as x170,y10 to630,250 (the prior conditional170 interpretation as Y was incorrect). Original font7 cursor, two-character reveal, four-entry history and typing samples/policy are reconstructed. A49ms display clock, separate typing RNG, partial history wrapping and static-only sidebar remain explicit adapter limits, not newly approved modernizations. The sidebar restores source artwork; live minimap, health and Partomatic logic remain pending. See TRAINING-PRESENTATION.md and GAMEPLAY-SIDEBAR.md.

Enter-to-playable-scene (2026-10-16): Enter/keypad Enter silently advances the existing Training scheduler with ordinary skip input while control is disabled, then stops when control returns. Real tank/terrain/button observations remain unchanged; gameplay objectives are never synthesized. At an already playable point Enter dismisses the current text without additional fast-forward script ticks. Key repeats are ignored, and a bounded incomplete cutscene cannot force control on. This is explicitly modern behavior, separate from the recovered per-message Space signal. Displaying only the current instruction follows the user's correction of the accumulating-text preview; it is not separately classified as a modernization.

2026-10-19 physical source-control integration: Stone Age relative mouse input, armed magnet toggling, body-context commands and source quarter-error camera preparation replace the prior live pointer-placement adapter. Training remains on its accepted controls. No zoom refactor was made. Native device-burst saturation, safety refusal of unsupported input arithmetic, nominal collision envelopes and keyboard-pan suspension of follow are documented portable boundaries/compatibility policy in CRANE-GRABBING.md; they are not newly classified user-approved modernizations. Existing Alt+WASD speed logic is unchanged. A focused original/native comparison is pending for this significant live control change.

2026-10-19 acceptance: the user confirmed physical crane/magnet/context controls and camera following functional and similar to the original, and authorized merging the milestone. This does not establish exact animated collision equivalence or accept the entire mission. Zoom remains deferred.

2026-10-20 input correction: the user requested original pause/C/V behavior and removal of WASD if it is not part of the base game. Stone Age now restores original P pause, C hold-speed and V acceleration; these are recovered behavior, not new modernizations. SDL mouse release/recapture and queued-input clearing are explicit portable lifecycle adapters. The Stone Age WASD/Alt+WASD modernization is withdrawn; Training retains its earlier camera adapter. Arrow/inspection panning remains an identified compatibility path.


2026-10-21 shared crane/camera: at the user's explicit request, normal Training now uses the same recovered relative mouse, physical crane, armed magnet, C/V and quarter-error follow services as Stone Age. Gameplay loops and Training script restrictions remain separate. Training's earlier WASD/Alt+WASD live camera adapter is withdrawn as part of the requested Stone Age control parity; legacy captures retain it. Original P pause is also connected in Training. Manual acceptance of Training interactions is pending. The user further requested Esc as an additional pause key in both levels, with Resume/Main Menu while paused; that binding/navigation is an intentional modernization and is the next implementation.


2026-10-21 shared pause implemented: user confirmed P and Esc should both toggle pause/resume in Training and Stone Age, replacing Esc immediate gameplay exit, with Resume/Main Menu while paused. Keyboard/mouse navigation and the native panel are intentional modernizations; original P pause state/clock behavior remains recovered behavior. Water/blink presentation clocks now freeze with simulation, and pending input/transition elapsed time are discarded at pause handoffs. Original pause artwork remains unported. Automated verification passes; manual acceptance is pending.


2026-10-22 control restoration: normal Stone Age1 and Training1 now use the recovered42d490/4254c0 arrow-key direction/acceleration path to move the bird, with shared camera follow. Camera-only arrow panning is confined to historical inspection/capture paths. T restores the original sidebar/wide-aperture toggle (416e40/447f20), retaining the8-pixel border and shared crane framing. Neither restoration is classified as a modernization. The user separately requested a modest C/V direction-smoothing trial that preserves physics/capture; it remains pending and will be documented as a modernization when implemented.

### Shared Enter-to-skip extension (2026-10-22)

The user requests the existing Training Enter-to-skip improvement in every level, including the original Stone Age1 briefing when reconstructed. This extends an intentional modernization; it is not claimed as recovered original Enter behavior. Shared mission presentation dependencies are verified. The shared Enter gesture and Stone Age1 scheduler/UI integration are verified on codex/stoneage-mission-briefing across the currently playable source/Training adapters, including actual SDL Enter handoff and retained Training regressions. This is installed for review and still pending user acceptance; additional unreconstructed levels will use the shared hook when their scenes are integrated. Original camera/text/timer/Space behavior remains distinct from this requested modernization; future level adapters will reuse the same gesture and real-observation skip contract.


### Requested pause presentation and widescreen (2026-10-22)

The user requests a pause-menu redesign using original NEWHEAD glyphs, an animated frontend tank, and the main menu's standard blue color scheme. The user likes the layout sample and requested an in-game trial. Their latest clarification specifies the MAIN MENU's standard blue scheme; an intermediate warm-palette interpretation was corrected. Keep the original font colors. Updated native presentation and original animated menu cursor pass source/Training lifecycle validation and are installed as working-branch trial1E09D483; the user subsequently accepted it in-game with "pause looks good". Pause state, actions and simulation timing retain the existing shared behavior. The generated APNG/PNG sample is local review material, not recovered original pause artwork.

The user also explicitly authorizes an optional saved16:9 menu setting. Implemented as a fourth shared pause-menu option with saved WIDESCREEN setting, default4:3. The854x480 viewport reveals more world horizontally with original pixel proportions; sidebar borders extend and pause/result UI recenters. Camera framing, actual SDL pointer transforms, pause timing, source/Training lifecycle, settings persistence and CPU native sprite clipping are verified; installedF54DDF7B3 is available for user review. Original main-menu layout remains640x480 and the scene scope restores it on return. This is an intentional modernization, not recovered original widescreen support.


2026-10-22 pause refinement: user accepted optional widescreen and requests the complete original Tanktics logo with its animated frontend tank, larger Resume/Main Menu actions and smaller checkbox rows for Smooth Motion and16:9 Widescreen. The original indexed header and widget are composited together before scaling; the shared panel uses one geometry definition for drawing and pointer admission. Checkbox presentation preserves the existing saved settings and pause semantics. This remains requested modern pause artwork/layout, not a recovered original pause screen. The initial proposal generator is explicitly retained as historical; current source UI captures represent the live design.

2026-10-23 pause refinement follow-up: user likes the menu and requests removing the red panel stripe and surrounding main-menu frame from the logo. The requested logo silhouette is the long oval banner joined to its center circle; complete crop now applies to both top and bottom, preserving the animated tank. This is a presentation modernization using original art.


### Display modes and pause audio (2026-10-23)

User requests aspect-shaped windows, fullscreen widescreen startup defaults, a16:10 option alongside16:9, and Borderless Fullscreen as a pause option. The aspect row has two mutually exclusive checkboxes; clearing the active checkbox restores4:3. Native canvases are640x480,854x480 and768x480; artwork keeps its pixel proportions. Windowed dimensions follow the chosen aspect and stay within usable desktop bounds. Borderless fullscreen uses the desktop display mode without changing its resolution; F11/Alt Enter also toggle it. Defaults are fullscreen16:9; explicit saved selections persist. Original640x480 frontend art remains proportional. The user also requests original menu effects for pause interactions: shared hover3, press0 and release/keyboard activation1 use the original MenuAudio clips, policy and FX volume. These are requested presentation modernizations, not original gameplay pause/display behavior. Validation/install status is recorded in PROGRESS.md.

2026-10-23 user approves display/menu addition and requests fullscreen16:10 as the new startup default. Updated default and current local selection accordingly; explicit saved choices remain supported. This supersedes the initial16:9 startup default above.

2026-10-25 user requests both prior16:9 and16:10 checkboxes again for use on a standard TV. Restore mutually exclusive aspect choices in the shared pause menu, with the current aspect checked, and preserve the selected aspect across settings reload. Clicking the checked aspect retains the earlier ability to return to4:3. This is an explicit display modernization; the existing fullscreen16:10 new-settings default remains unless the user selects another ratio.

2026-10-25 user changes controller modifiers: L2 supplies Ctrl for context clicks and hover targeting; L1 retains Shift and R1 retains flight. R2 is unassigned in gameplay, including no initial swatch selection or dialogue-advance action. L2 no longer supplies Shift or a dialogue-advance action. This supersedes the earlier L1/L2 Shift and R1/R2 flight mapping.

2026-10-25 user requests sequential Left/Right navigation in numbered level menus (e.g. Training2 Right goes to3, not6). Apply numeric ordering to enabled Training, campaign and Time Trial level widgets; keep spatial Up/Down navigation and existing navigation outside numbered selectors. This is requested controller navigation behavior, not original keyboard behavior.

2026-10-25 user reports minor frame drops during V flight and asks for consistent60fps. Candidate presentation prefers scoped SDL display synchronization near60Hz multiples, with rational60Hz deadlines and precise waits as a fallback and nanosecond interpolation timing; synchronization and the deadline wait are never combined. The native49ms simulation step is retained. Automated scene checks bypass pacing; this is a requested presentation modernization under investigation, not recovered original behavior or a measured guarantee of60fps on the user's display. Physical flight acceptance and any remaining rendering spikes remain to be checked.

2026-10-23 user-requested keyboard aliases: Q returns the crane to the owning live Part-o-Matic through the existing Home/keypad7 action. WASD aliases arrow-key crane movement in the shared CarrierControls input path, including diagonals, native opposing-direction flags and existing C/V speed modes. These are intentional modernizations, not recovered original bindings. Q is consumed before legacy Training inspection rotation; Home/keypad7 remain available, and levels without a factory retain the existing no-op. Verified in source and Training gates and installed in the combined build4345618E; user acceptance pending.

2026-10-23 Smooth image: user explicitly requests a test of the simplest optional image-smoothing setting. The shared checkbox uses SDL linear scaling for the final menus/world/pause/cursor image and saves SMOOTHIMAGE independently of Smooth motion, aspect, fullscreen and audio. Off restores nearest-neighbor pixels; fresh configurations remain Off. This is an intentional presentation modernization trial, not original renderer behavior, object anti-aliasing or anisotropic filtering. User acceptance and default adoption pending.

2026-10-23 user rejected the Smooth image linear-filter trial as blurry and requests removal. Trial history is retained; default adoption is declined. User also requests a single Widescreen checkbox using this laptop16:10 aspect, replacing the separate16:9/16:10 menu choices. Filtering alternatives move to the separate Tanktics image filtering discussion chat; further trials require a user choice there. Accepted temporal Smooth motion is unaffected.

2026-10-23 pause font readability: the user tried and accepted larger original NEWHEAD labels for the three pause settings and the resume hint. This is a presentation modernization within the existing blue panel; glyph artwork, action geometry and pointer targets remain unchanged.

2026-10-24 user-requested pause Main Menu confirmation: choosing Main Menu now opens ARE YOU SURE? with Y / N using the existing original-font blue pause presentation. Y confirms; N or Esc returns to paused options. Pointer actions, other keys and repeated keydown cannot bypass confirmation. This is an intentional navigation modernization, not recovered original level-pause behavior. Verified29 shared input checks and50 actual scene lifecycle checks; installed7295DFF8.

2026-10-24 crane map-edge sliding: user requests that shallow deflection from a map boundary preserve movement along that edge, especially during V flight. The portable crane contact adapter now consumes the residual simulation step along the boundary plane, checking the complete crane/load on every leg and preserving scene-object contact responses. This is a requested control modernization; original equivalence has not been established. It changes neither input acceleration/speed constants nor capture/release inheritance. Initial-overlap recovery and map corners remain collision-checked. Validation and acceptance are recorded in PROGRESS.md.

2026-10-25 wall-slide continuity follow-up: user reports intermittent snagging while continuously leaning into the map edge with a small tangent input; previous implementation is not accepted. Map-only contact is separated from the original solid-impact flag so a projected boundary velocity does not attenuate/accumulate the following input through the solid-collision acceleration branch. Original scene-object rebound and impulses remain on that branch. This extends the requested edge-slide modernization; it is not recovered original-game equivalence. Validation and pending physical acceptance are recorded in PROGRESS.md.

2026-10-24 Smooth motion magnet handoff: user requests fluid pickup and release, especially with controller input. Camera/bird snapshots survive held-identity transitions; seeking/captured/released cargo renders its own physical translation. Singleton pickup ownership transitions may blend while incarnation/flag/teleport/other topology guards remain. This refines the accepted optional presentation modernization and does not change magnet or release physics.

2026-10-24 controller pause confirmation: user requests the pause Main Menu confirmation match accepted frontend X/O controls. Cross confirms and Circle cancels; controller-active prompts show X/O, while keyboard/mouse retain Y/N and Esc. This extends accepted controller navigation modernization.

2026-10-25 controller swatch simplification: user requests D-pad left/right immediately recall adjacent swatches, with Shift+Up assigning the currently selected swatch. Removed the redundant yellow trial outline and unmodified Up confirmation. Cycling follows current native keyboard/mouse swatch state. This is an intentional controller mapping modernization using recovered group behavior.

2026-10-25 controller pause/options actions now use original menu press0 on button down and release1 on button up; controller activation occurs on release and is cancelled on focus loss. Cross confirms and Circle cancels the modal prompt through the same path. This refines accepted controller navigation; no original gamepad support is claimed.

2026-10-25 requested controller fine-stick trial: reduce normal dead zone to~6% and use the remaining first20% for gentle movement up to0.5 view-input units, then exponential3.6 growth to unchanged maximum12. The requested trial changes only controller response mapping, preserving physical crane/magnet behavior and V flight ramp. Acceptance remains pending; previous E200A028 curve/build remains recoverable.

2026-10-25 user approves unmodified D-pad Up as a gameplay assignment shortcut for selected tanks/current swatch. Shift+Up remains an alias. This supersedes the previous unmodified-Up no-op, without altering pause/frontend navigation. Left/right still recall groups, so choose swatch before selecting tanks for assignment.

2026-10-25 user explicitly approves translucent friendly rank on hover after the original selection-only friendly path was explained. Unselected friendly tanks show the neutral rank artwork and original enemy caret transparency; selected tanks retain their native swatch-colored rank without a duplicate preview. Applies to source gameplay and Training1, preserving green hover palettes, weapon ranges, controls and rank mechanics. This is an intentional modernization, not recovered original friendly hover behavior.

2026-10-25 user requests geometric pause-option navigation: Smooth Motion Down ->16:9, aspect-row Down ->Borderless Fullscreen, and Left/Right switches16:9/16:10. Keyboard arrows and controller D-pad share the row graph; Tab still visits all six actions. This refines the requested pause/controller modernization.

### 2026-10-29 — Requested enhanced media adoption

The user explicitly requested integrating all seven supplied enhanced animations and the soundtrack into the playable build, superseding the earlier asset-preparation-only scope. Use the approved1280x960 movie artwork with original timing and embedded sound. Preserve native startup and scripted campaign movie events. The supplied exit clip is a promotional outro and is adopted for confirmed program exit; it is distinct from the absent native campaign-ending end.avi. Direct Windows Media Foundation decoding is a platform implementation choice. CD soundtrack content, track assignments and Music-volume linkage are fidelity work, not a musical redesign. Native pause/outcome fade envelopes remain a separate uncompleted detail.


### 2026-10-31 — Opening-video window fill

User requested removal of the first startup video's black border in the current playable build. Interplay playback now trims the embedded matte and uses aspect-preserving cover of the current window, with centered cropping where necessary. The menu viewport is restored afterward. This is a requested presentation modernization, not original observed scaling behavior. Other clips and original/enhanced source files remain unchanged. The accompanying alternate-menu-theme return fixes a missing context transition without claiming new original-source evidence. HD menu/cursor enhancements remain separate.


### 2026-10-31 - Playable exit promo disabled; age-menu return clarified

User accepted the opening border correction, clarified alternate menu music starts upon returning to age selection, and requested removal of the demo outro trigger on normal exit. The promotional video files and slot mapping remain preserved; only automatic exit playback is removed. This supersedes the prior requested exit-video integration. HD presentation remains separate.


### 2026-10-31 - Campaign dialogue left-click shortcut

User requested LMB match Space for single-dialogue advancement. During campaign cinematics, a left-button press in the scene window now uses the existing Space input/narration-finish path; it does not trigger the full-scene skip. Mouse release and other buttons are excluded, and gameplay/pause clicks retain their existing handling. This is an intentional input modernization.


### 2026-10-31 - Credits font restoration supersedes temporary typography

The normal credits now use original FENDFNT1/FENDFNT2 glyph pixels, advances and palette colours, including normal-mode '*'/'*0' selection. This is recovered original presentation, not a modernization or HD enhancement. Original18px font height now determines19px line pitch, superseding the temporary SDL8px/16px spacing. The previously accepted uniform row-insertion improvement remains; exact original insertion quirks and optional M-key special mode are not claimed reproduced.


### 2026-10-31 - Training submenu music exception

User specifically requested returning from Training selection preserve the currently playing menu track without restarting it. Training is excluded from the requested alternate-theme return transition; age selection and Time Trial keep that transition. This is a user-directed menu-music policy, not a new recovered-original timing claim. Actual Training gameplay exit remains outside this submenu change.


### 2026-10-31 - Main-menu framed pause overlay (review pending)

User requested an in-play version of the pause mockup with original menu edge graphics, visible surrounding gameplay and clean transparency while keeping original font pixels. Candidate reuses original art as modular frame pieces and native-size NEWHEAD text; new layout/frame/matte treatment and lighter backdrop are intentional presentation modernizations. Pause actions and simulation freezing are retained. Source is isolated on codex/pause-menu-frame and the normal playable is not replaced pending visual acceptance.

### 2026-10-31 - Pause review: original surround proportions and checkbox hover

User authorized replacing the custom assembled border with the complete original640x480 main-menu surround uniformly scaled to576x432, with original footer/help artwork and its label bounds. Original logo/emblem frames and transparent exterior are retained; NEWHEAD letters remain native pixel size. Central controls fit the original proportions; Resume/Main Menu keep their existing button styling. Settings hover changes only the checkbox outline to yellow; full row targets remain interactive. This is a presentation modernization awaiting visual acceptance on codex/pause-menu-frame; normal playable and HD experiment are separate.

### 2026-10-31 - Explicit pause surround mask (review)

User requested preserving black pixels at logo joins and below the footer. The surround now uses a fixed geometric outer rail/footer silhouette with a small drop-shadow allowance, independent of RGB darkness. Original interior black pixels remain opaque. Banner cleanup now follows its original red silhouette per column and retains a two-source-pixel black edge instead of flood-clearing dark edge shading. Bright checkerboard compositor inspected; native font/button styling and full-row settings targets retained. Intentional presentation modernization, awaiting review on codex/pause-menu-frame; no normal playable promotion.

### 2026-10-31 - Pause contour/shadow refinement (review)

User requested removing the left exterior black line, reducing the footer shadow to follow the label curve and restoring missing lower-right emblem black edge pixels using the left side as reference. Replaced approximate rounded surround geometry with explicit filled scanlines derived from the original colored outer silhouette; dark interior pixels remain opaque. Footer alone receives a2px-right/3px-down contour shadow, superseding the broad previous black allowance. Emblem lower shadow uses the symmetric maximum contour about source x320; source red/blue pixels are retained. Original-sized fonts, controls and gameplay targets unchanged. Magenta/checkerboard image inspected. Remains intentional presentation modernization on codex/pause-menu-frame, pending visual acceptance; normal playable not replaced.


### 2026-10-31 - Framed pause menu accepted and installed

User accepted the final contour-refined menu and explicitly requested it as the default. Original main-menu art/logo and NEWHEAD font pixels are reused; new pause layout, exterior alpha silhouette, symmetric emblem shadow repair, short contour-following footer shadow and checkbox-only hover are accepted presentation modernizations. Prior pause-review pending statuses are superseded. Normal playable3ABBE337 now includes this menu; original/enhanced HD presentation switch remains separate.

### 2026-10-31 - User-specified pause banner pixel cleanup

User supplied manually cleaned banner-edge pixels in red circles and requested right outer rail/shadow continue behind the logo through the green-circled notch. Matched the straight black lower banner edge on both sides, retained the actual curved corner contour instead of the previous119px minimum, and continued the right rail from the unobscured original source row160 while preserving foreground logo pixels and its two-pixel shadow. Explicit alpha reaches the rail's actual628px edge through source y40..159; no extra outer width is added. Original fonts/buttons/footer remain unchanged. This refines the accepted presentation modernization, not recovered original behavior.

### 2026-10-31 - Two missed red-circle pixel contours

User clarified the prior banner correction matched only the middle red circle. Re-examined all three distinct areas in the supplied edited screenshot. Added explicit local lower-edge pixel contours for left source x40..56 and far-right x584..604: black stepped edge and tapered curved termination, respectively. Retained the already corrected middle edge and green-circle vertical rail continuation. These are user-authored presentation edits, not recovered original art. Fast actual-compositor checks cover black/blue boundaries in both local profiles plus the middle run across all10 emblem frames; checkerboard image inspected. Full build validation and installation receipt to follow.

### 2026-10-31 - Original dark medallion and right-rail pixels

User supplied a replacement original-menu screenshot with both green circles, requesting original darker terminal medallion contour and missing right-trim shadow. Original composed header pixels now restore the medallion's actual red/dark-red/near-black terminal rows through source y159. Row contours exclude neighboring menu-button outlines; a first rectangular crop exposed one border sliver in the fast preview and was replaced before final compilation. This supersedes the approximate mirrored/black medallion repair. The right rail now copies its actual source shading, with alpha retaining original dark columns629..631; the former bright row160 continuation is superseded. Preserved the three user-edited red-circle profiles and original footer/control/font geometry. This is original artwork restoration within the accepted modernized pause layout; no new original pause layout behavior is claimed. Fast compositor checks cover both source regions across10 emblem frames, plus absence of the adjacent button-border sliver; checkerboard inspected. Final build/check/install receipt follows.

### 2026-10-31 - Lower-right pause rail shadow join

User identified the last sharp cutoff at the lower-right rail-to-footer curve. Cause: opaque dark rail restoration ended at source y417 while subsequent scanlines retained only brighter curve pixels. Continued the same three dark source pixels beyond the original cyan edge for rows418..448, until the curve disappears behind the footer. Original pixel colors are preserved; no rectangle or new shadow color is drawn. Left side, footer shadow, medallion restoration and all three user-edited banner profiles remain unchanged. Fast actual-compositor checks cover start, middle and end of the arc across10 frames; checkerboard inspected. Final full build/lifecycle and installation receipt follows.

### 2026-10-31 - Exact lower-left pause curve cutout

User requested making only the yellow-marked square transparent, asking for clarification if uncertain. First screenshot did not show the mark clearly; user supplied the red-circled replacement. Matched screenshot pixel blocks against the actual compositor: yellow display block x422..425/y244..247 is logical menu x41/y416, sampled from source x10/y435. Explicitly clears only that source alpha pixel on all10 emblem frames; neighboring curve colors/alpha remain unchanged. This is the user's intentional artwork cleanup, not an original-game restoration. Added actual rendered pixel and adjacent source pixel checks. Final build and installation receipt follows.


### 2026-10-31 - Input-aware pause resume help

User explicitly requested the pause footer to follow the last input device, showing Options for controller use and restoring Esc/P for keyboard or mouse. Installed implementation uses the existing shared device detector and existing texture-cache invalidation; no new controls or simulation state. The original NEWHEAD font and accepted pause layout remain. Equivalent controller wording OPTIONS TO RESUME is333px; PRESS OPTIONS TO RESUME would be438px and exceed the419px footer label. This is an intentional, user-requested presentation modernization, not recovered original controller behavior.


## 2026-11-01 — Controller training wording and R2 sidebar toggle (user approved)

The user explicitly approved omitting Cruise Control from controller instructions and using R1 for Thrust. R2, previously unassigned, now supplies the existing Tab HEALTH/Part-o-Matic LINE toggle on a fresh trigger press in active gameplay. It does not advance dialogue or activate pause-menu items; release is required before another toggle. L2 remains Ctrl, L1 remains Shift and R1 remains flight. Controller training wording uses Cross for left-click, Square for magnet/right-click, L2 plus Cross for forced targeting, R1 Thrust and R2 HEALTH/LINE. Keyboard/mouse input restores original text; input changes preserve the source reveal/lifetime clock rather than replaying instructions. These are requested controller modernizations, not recovered original controls. Training3's original Tab line is adapted in the shared text layer but Training3 is not yet menu-playable.


### Opening movie skip handoff (user requested 2026-11-01)

Consume the opening skip gesture across mouse, keyboard and controller before allowing main-menu activation. Require the queue to drain, a350ms minimum settling interval and release of held buttons. This is an intentional input-safety modernization, not a claim about recovered original behavior.


### 2026-11-01 - Loss retry input captions

The original common-text5 retry caption is Play Again? Y/N in font4. Under the user-requested controller translation, last-used controller input displays Play Again? X/O and Cross/Circle answers Yes/No; keyboard/mouse restores the original caption. The earlier requested audio-finished Space/face/Options outcome dismissal may reveal the retry prompt, consumes that gesture, and requires a separate Yes/No answer. Original automatic100-visit loss retry timing and the audio-finished admission requirement remain separate. This is controller/input modernization, not claimed original controller behavior.


## Approved renderer memory-safety correction — 2026-10-30

The original46a600 polygon renderer reads actor-layout liquid fields from transient/effect owners. For the final two live effect slots910/911, those reads fall beyond the original912-record allocation; their values are undefined and cannot be recovered as stable original behavior. A real native catapult-fragment rendering regression encountered this boundary.

The user-approved correction treats only those two out-of-allocation liquid reads as zero/dry, preventing a native frame failure without inventing liquid state. All in-range reads continue to use actual native memory/history, with the existing unknown-state refusals; invalid/stale owners still refuse. This is a narrowly bounded stability modernization, not recovered original behavior or a general dry fallback. Catapult destruction and17 exact visible redraw comparisons pass with it. The user explicitly accepted this safety fix on2026-10-30. It remains on the feature/integration branch; the normal playable executable and main are unchanged, and this acceptance does not promote unfinished native integration work.

2026-11-05 integration continuation: the reviewed transient-layout reader and this already accepted two-slot bound are now imported into codex/playable-integration.931 focused cold/known/imported/used/stale/terminal-owner and actual L2 polygon clipping checks pass. This is prerequisite source integration; no new safety policy or general dry fallback was introduced. It does not make native polygon effects fully connected to normal drawing.

## User-requested TKT-044 verification setup (2026-11-07)

The user explicitly requested an easy toolbox check without earning rank or unlocking its receiver. Opt-in --toolbox-check on the existing normal executable prepares original StoneAge1: real friendly tank at preset rank2/kill3/experience17, damaged members, and existing authored toolbox unlocked and placed nearby. Original slowdown/speed/weapon items seed their actual delivery handlers; remaining timers are extended to18000 only in this requested setup, giving time to inspect. Normal magnet pickup/drop and original repair/cancellation/copy cleanup remain the behavior under test. Opening is skipped, ordinary controls/controller wording retained, and this setup awards no campaign/training progress. This is a user-authorized verification aid, not recovered native starting conditions or a change to standard missions. No separate executable or shortcut.


## Original campaign saves: controller and platform integration (2026-11-08)

The72byte campaign/profile format,ten named slots,original layouts/fonts,overwrite prompt,name limits and empty-name fallback are recovered original behavior. This is not a battlefield snapshot feature. Existing user-requested controller menu translation extends to these menus:Cross selects/confirms,Circle cancels/returns,Dpad navigates,with X/O or Y/N based on last input. A fresh gesture is required after opening the name editor,consistent with the accepted input-safety policy. These are controller/input modernizations,not original controller behavior.

The working port owns its saves in native-prototype/saves and preserves original game/Downloads material. SDL text input translates to the original UTF16 name field. Bounded invalid-file/slot checks prevent partial live-state replacement;file errors retain the edit and display a short message. These are port safety/error-handling boundaries,not recovered original malformed-input semantics or a gameplay redesign. Source tests pass;normal installation and user validation are recorded separately in PROGRESS.md.


2026-11-08 delivery:original campaign Save/Load plus the existing requested controller translation are installed as source1a50869/SHA1F1D7000. Structured user validationTKT-056 is pending;no acceptance/main merge inferred. Source/installed immutable checkpoints and the previous normal executable are preserved.

## Local automatic crash reporting (user requested 2026-11-08)

Development observability modernization: caught gameplay/frontend exceptions save local reports;the local tracker imports them into development-owned tickets with downloadable diagnostics and duplicate suppression. Offline reports wait on disk. This adds no gameplay behavior and sends nothing to external services. Initial capture does not claim every Windows-level fault is handled.


## Options and media galleries (user-approved 2026-11-10)
The user approved expanding Sound Settings into Options with the same pause display-control arrangement and side-by-side Animation/Music galleries. Original menu artwork/NEWHEAD controls and mixed-case original credits captions are reused. This is intentional frontend modernization, not recovered original layout. Implementation is installed for user review; main/release acceptance remains unchanged.

User-directed Options polish2026-11-10: original loading panel during actual gallery/movie preparation, no artificial wait; symmetric inset, arrow masks, raised tiles and smaller Stop text. Intentional frontend modernization.

User-directed Options presentation refinement2026-11-10: slightly larger labels and lower controls raised8px.

User-directed Options typography2026-11-10: larger pause-like labels capped to their available widths.

## 2026-11-11 — Credits direction and L1/L2 swap (user requested)

TKT-141 explicitly requests Right from the main-menu Credits icon to select Options instead of Exit. The existing direction handler applies this to keyboard/controller navigation; original artwork and mouse targets remain. TKT-142 explicitly requests swapping L1 and L2: L1 is now Ctrl/forced targeting and L2 is Shift/additive selection; R1 remains Thrust and R2 remains the sidebar Tab action. Existing controller training translation follows the new binding (Training1 line51 names L1); original keyboard/mouse script wording remains unchanged and hot-swaps by last input. These supersede the older L2=Ctrl/L1=Shift binding decision and are intentional controller/menu modernizations, not recovered original behavior.


### Credits horizontal navigation follow-up (2026-11-11)

User TKT-141 send-back requests Left from Credits to behave like Right. Both horizontal directions now select Options in the candidate. This extends the requested menu-navigation modernization; not claimed as original behavior. Installation/validation tracked in PROGRESS.md.

### Options Left to Credits follow-up (2026-11-11)

TKT-141 reopened feedback explicitly requests Options Left to select Credits. The shared keyboard/controller focus graph now provides this reciprocal direction, retaining Credits Left and Right to Options. This is a user-requested navigation modernization, not observed original controller behavior. Optimized controller selection/back tests and existing menu/Options checks pass; user acceptance remains pending.

2026-11-11 installation: reciprocal Options Left to Credits is installed sourcec04a4bab/EXE AAC380F5 with frontendCB35DD25. TKT-141 revision9 has a fresh explicit user verification request for the reciprocal route and retained Credits horizontal routes. Main merge and user acceptance remain pending.

User2026-11-11 approved safe cosmetic omission recovery plus bounded local proactive play logging. Specific presentation-only guards, no broad exception suppression;8 rotating sessions/128 breadcrumbs/64 recent game inputs. Source6519a981. Native physics/damage/cleanup/mission failures retain back-out behavior.

## Safe cosmetic omissions and proactive local diagnostics (user2026-11-11)
Explicit safe pre-draw presentation failures may log and continue; missing individual sound clips are flagged. No general exception suppression or skipped gameplay/ownership operations. Bounded local play history records successful actions and outcomes as well as errors:8 rotating sessions,128 breadcrumbs and64 recent inputs; periodic writes no more than every10sec. No new UI or network telemetry. This is approved resilience/diagnostics modernization, not recovered original behavior.


## Optional world camera zoom (user2026-11-11; feature branch)
Explicitly requested optional100/85/75percent mouse-wheel zoom. Render more world into fixed HUD aperture; native physics and crane/controller flight remain unchanged. Starts at100percent per level; wheel up restores it. Feature implementation/acceptance pending, not recovered original world zoom. Original minimap zoom remains separate.

### Continuous zoom, touchpad and near-preserving audio refinement (user2026-11-11)
Supersedes initial stepped75% limit: continuous eased50–100% world-only zoom; one-finger DualSense swipe down zooms out/up zooms in. Wheel retargets smoothly. HUD stays native size, native physics/flight unchanged, each level begins100%. The recovered audio listener is camera-view terrain center, not crane. Intentional requested audio modernization preserves original near-field volume/panning and adds quiet farther positional sounds as view expands, retaining actual-distance voice priority/Doppler and native near sound quotas. Music/nonpositional responses unchanged. Isolated feature trial only; no normal installation/main acceptance inferred. See PROGRESS for actual tests and performance limits.

### Zoom minimap viewport indicator (user2026-11-11)
The existing owner-colored camera rectangle now takes the sampled world aperture dimensions, including eased world zoom and output aspect. It stretches the recovered empty-center footprint while retaining its original one-pixel outline/colors and classic100% dimensions; marker and minimap terrain sizes stay unchanged. Intentional requested camera-zoom companion modernization; feature trial validation pending.


User audio refinement2026-11-11: added distant zoom audio is bounded by actual sampled camera rectangle (source projection includes height). Original native hearing remains baseline; zoom grants no additional offscreen sound. Supersedes unbounded quiet radial tail.


User2026-11-11 adds right-stick linear zoom down/out and up/in, with6% drift deadzone and50 percentage-points/sec at full deflection. Left stick alone steers crane; prior dual-stick movement is superseded in this feature branch. Touchpad/wheel remain available.

User2026-11-11 requests faster right-stick maximum: doubled linear zoom rate to100 percentage-points/sec, retaining deadzone, easing and bounds. Supersedes prior50 percentage-points/sec setting; feature branch only.

2026-11-11 TKT-152 border restoration: the original 640x480 panel-hidden BRDN artwork is recovered behavior. Its 16:9/16:10 extension belongs to the existing approved widescreen modernization: retain both source corner caps and the vertical edges, repeating only the horizontal interior. It does not claim original widescreen behavior.


2026-11-11 user accepts zoom trial and authorizes normal-build integration, including doubled linear right-stick rate, left-only crane, touchpad/wheel, fixed HUD, viewport minimap and screen-bounded extra positional audio. Trial-only window titles removed. Integration validation/installation recorded separately in PROGRESS.

### Zoom-scaled crane movement (user request, TKT-156; 2026-11-11)
When zoomed out, increase player crane movement speed for all input paths. Use linear scaling: 1x at 100%, 1.5x at 75%, 2x at 50%, interpolated between those points. Scale uses the current eased zoom so movement changes smoothly during zoom. This is an intentional modernization, not recovered native behavior. Candidate implementation and validation state are recorded in `docs/PROGRESS.md`; normal playable installation and user acceptance are pending.

## Isolated sky backdrop experiment (user2026-11-12)
Intentional user-requested replacement of the black out-of-map void with a soft blue, distant-cloud backdrop. The camera remains isometric: this is a background layer, not a recovered original sky or a 3D engine conversion. Exact original terrain blitter coverage preserves opaque black terrain, with a terrain fingerprint guarding stale masks. Far clouds move slowly with camera motion; physics, targeting, zoom/HUD and map bounds remain unchanged. Optional mask sidecars fall back to original black when absent. Separate feature branch; no normal installation or acceptance inferred.


The sky is fitted to the world's original256-color palette so existing scenery/shadow/water blending stays on its recovered indexed path. The normal terrain indices/caches remain intact.

User2026-11-12 resumes isolated sky experiment to try gentle crane-driven cloud parallax. Ground-plane crane displacement drives a slow distant sky scroll using the existing smoothed visual position; camera-only pan and altitude bob do not drive it. No physics, timers or RNG change.

User2026-11-12 requests starry night and eventually24 unique campaign skyboxes. The isolated trial now selects one of24 named deterministic profiles by original era/mission identity; Future4 uses Starry Night. Each profile has separate theme/colors/seed and cached texture, quantized to the original palette. Night stars use a local deterministic generator, independent of game RNG/time. Training retains the original cloud fallback. These are unapproved starting design concepts; configuring future mission skies does not unlock unreconstructed missions or promote sky to normal gameplay.

User2026-11-12 supersedes prior sky motion: only cloud-type skies respond to camera pan; night textures stay screen-fixed; zoom affects neither backdrop size nor phase. Layout inverse sampling preserves original indexed blending. Campaign recipes evenly distribute8 daytime/8 evening/8 night (2 each per era), with final Future6 an orange-red evening and Future4 retained for night review. Isolated concepts, not promoted.

2026-11-12 user-directed Modern/Vintage settings: exactly pickup-part hover highlight, smooth motion, skyboxes and camera zoom. Vintage temporarily bypasses these preferences without clearing them; Modern restores the saved choices. Controller support, fixes and independent Display settings remain available. Implemented on codex/modernization-options; validation pending, normal installation unchanged by this workstream.

2026-11-12 subsequent user review accepts the sandbox presentation with Customize beside Modern and slightly smaller labels, then explicitly requests combining the latest sandbox updates with the normal playable build. This supersedes the isolated/unapproved presentation status above for these menus and sky profiles. Integration and installed identity are recorded in PROGRESS.md; Git main and the broader paused development goal remain separate.

2026-11-12 user requests Options buttons use the same thick original-art border slices as the accepted pause menu. Apply to ordinary Options/gallery buttons, preserving checkbox style and existing control geometry. This is a presentation modernization; validation and delivery are recorded in PROGRESS.md.

2026-11-12 user supersedes Modern/Vintage selectors with a single New Stuff button opening the existing four-feature submenu. Apply consistently to Options and pause; remove the global mode switch so each checkbox controls its feature directly. Preserve saved individual preferences and ignore obsolete MODERN values on migration. Display and galleries remain separate.

2026-11-12 user refines menu layout: match/align New Stuff and Display with adjacent gallery buttons, pad labels inside borders, and place Main Menu last in pause. Options uses an equal two-column grid; pause emphasizes Resume/Main Menu with slightly taller buttons than New Stuff/Display. Navigation follows that visual order.

2026-11-12 user also requests pause push animations. Use the original button's pressed artwork while holding mouse/keyboard/controller activation, then activate on release; a pointer release outside its original button cancels. This interaction refinement complements the accepted pause presentation.

2026-11-13 user-requested controller focus (source536d4df0, installed): detect controller once in frontend, auto-focus first selectable entry on subsequent pages; mouse-button down overrides until next meaningful pad input. Session-only, no settings persistence. Pause pointer-hover exit cleanup is a separate bug fix preserving navigation focus.

2026-11-13 source413679db installed controller menu history/direct neighbor navigation. Per-page session memory replaces always-first on revisits; first visit still starts first. Mouse-click override remains. Era Up/Down chooses next enabled row.

2026-11-13 user explicitly requires keeping the current button improvements in subsequent builds. Preserve installed shared Options/pause artwork, native outlines and pressed/release behavior, alignment, pointer-hover cleanup, controller first-entry focus, per-page selection history and direct neighbor navigation. Exact retained UI source is413679db (including4af842f5/536d4df0); current normal executable45AF7E87. This retention requirement applies when consolidating later gameplay work.


### Recovered loose-component contact sequence (2026-11-14 UTC)

The isolated codex/native-component-contact-continuation candidate connects original49ca20 refusal/backout/radial/496920 behavior for independent class0 pairs that cannot form an initial tracks/motor or motor/weapon assembly. Their contact snapshot, forces and single49ae00 integration share the original class0/9 frame order. This is recovered behavior, not an intentional modernization. Valid initial assemblies, compound contacts and the remaining ordinary carry adapters retain their existing boundaries; this does not claim the whole native physical frame or magnet backend is complete. No new clearance bypass, damping threshold or velocity cap was introduced. This candidate is not installed: short-tread capture still blocks faithful promotion. See PROGRESS.md for actual candidate tests and its revisit gate.

2026-11-14 normal carry boundary: retained the existing user-verified vertical-drop policy when the recovered sheep class automatically releases a newly black load. Preserve the carried object's actual own velocity, excluding inherited parent travel, exactly as the normal release button already does. A moving-crane threshold test exposed and verifies this missing boundary. The shared native release procedure remains unchanged and receives its actual rig velocity. This retains the existing normal-play decision; it is not a new throwing rule or a claim that the old inspection approximation represents every original carrier state.


2026-11-17 user explicitly requests controller stick sensitivity increased by20percent for BOTHregular movement and V/R1flight. Apply one1.2outputgain after the existing stick curve/flight ramp, retaining deadzones, curve shape, ramp timing, heading retention and existing zoom scaling. Nominal regular peak12->14.4and Vpeak20->24 before original native packet quantization. Mouse/keyboard and right-stick zoom tuning are unchanged. This is an accepted intentional controller modernization; actual validation/installation state is recorded in PROGRESS.md.

## Android prototype input adaptation (2026-11-17)
User requested an isolated Android prototype, targeting Samsung Galaxy S24 Ultra. Landscape touch movement/action overlay and Android Back-to-Escape mapping are intentional platform adaptations, not recovered original controls. They feed the existing SDL/controller gameplay handlers. App-private storage is a platform dependency. Skipped Windows-only movies and absent Android thumbnails are temporary prototype limitations, not accepted replacements or mainline feature removals. Normal PC game unchanged; no main merge or user acceptance inferred.
2026-11-17 Android revision: user authorizes phone-ratio gameplay, screen-wide drag, isolated tap command, two-gesture-finger magnet, kinetic release panning and crane-image touch alignment, actual icon/swatch/minimap navigation, held Shift/Ctrl touch controls, and removing desktop Display and obsolete touch buttons. User delegates initial distant-touch handling; chosen smooth camera anchor preserves authoritative crane/cargo physics instead of teleporting actors. Touch-only pause confirmation is an Android platform completion. These are intentional mobile adaptations; original PC behavior remains unchanged.

2026-11-17 user supersedes mobile image anchoring and second-finger magnet: drags steer the ground-hover destination; edge scrolling frees camera movement. Default single tap zips bird to touched terrain then magnet on arrival; drag release needs a new tap. Persistent Command toggle makes taps direct ground-context selection/orders. Minimap taps and drags update view and zip destination at twice original V maximum, without magnet. Touch mode/modifier controls must sit outside sidebar. These remain isolated Android modernizations, not recovered PC behavior.
2026-11-18 Android-only menu cursor removal and native touch Yes/No frontend exit/overwrite confirmation requested; gameplay pause keeps original-styled touch confirmation. Device verification of exit postponed at user's request to keep playing.

2026-11-18 user removes swipe-release slide from mobile controls, requires no pause cursor, widens camera edge activation40->96logicalpx and raises held-edge pan480->1440logicalpx/sec. Minimap catch-up40->80view units (4x original V20), ground magnet zip stays40; mode toggle label is only Magnet/Command. Release must stop drag steering without magnet. These supersede the earlier inertial-glide preference and remain Android-only.
2026-11-18 Android magnet tap refinement: user reports premature visible release. Both activate/release now require1/16world-unit arrival plus two stationary fixed updates (<1/64world-unit change), with zero movement commanded while settling. This supersedes the earlier0.20single-sample gate and preserves native physics/release ownership.

2026-11-18 user requests physical Bluetooth-controller mode on Android: connected standard SDL gamepads take precedence over our touch virtual device, use the existing PC bindings/flight/zoom/camera/menu/confirmation behavior, hide mobile controls and cancel touch actions. Disconnect returns to touch. Phone aspect and removed Display buttons remain exceptions. Bluetooth transport is handled by Android input; no separate remapping or haptic behavior introduced.

### 2026-11-18 — Android media and dual-input menus

User requests the isolated Android app play the supplied videos/full soundtrack and accept touch menu navigation regardless of controller connection. Android hardware decoding of the approved enhanced movies is a platform adaptation; original movie timing/embedded audio and existing campaign routes are retained. All 11 native soundtrack tracks were already connected; no new musical behavior is introduced. Touchable nonblocking Yes/No confirmations alongside existing controller actions are an intentional mobile input adaptation. Gameplay controller priority, phone aspect ratio and removed Display buttons remain; desktop/core is unchanged. Hardware verification and installation remain separate delivery states in PROGRESS.md.

### 2026-11-18 — Relative touch controls and editable layout

User replaces mobile ground-target/command-mode navigation with relative mouse-style crane movement and native camera follow, with3x touch gain as initial high-sensitivity trial. Separate world tap issues native command at current crane target; drag release never clicks. Magnet button acts immediately; Attack toggles Ctrl and Multi-Click toggles Shift. Group assigns selected tanks to the actual highlighted native color, Home sends crane to factory, minimap tap/drag retains ultra-speed travel. Buttons appear only without a physical controller; native sticks and desktop remain unchanged. User also requested pause Controls in place of Display, showing their StoneAge1 spawn image with draggable blue/yellow buttons and persistent layout, Done and Reset. This is an intentional mobile interaction/presentation modernization, not recovered original controls. Prior rejected latency-pacing code remains excluded.

2026-11-18 user refinements: Android touch strokes gain a fine0.75x centre-to-large3x response, right-side hold-direction native V-flight joystick, crane-only minimap navigation, intro Pause=Enter, and aligned saved-layout defaults. Reset restores Group/Attack/Multi-Click/Magnet vertically and Pause/joystick/Home on the right; customization remains. No desktop input/physics/frame-pacing change.

2026-11-18 user supersedes adaptive touch/minimap navigation: swipe gain is constant1.5x (half previous large-stroke3x), with no stroke-size acceleration/history. V-flight default copied from actual phone saved control6 (.884575248,.645364702); V Flight text removed, joystick remains customizable. Existing vertical-column defaults retained. Minimap hit region consumes taps/drags without command, crane travel or camera movement; display remains. Actual saved layout otherwise preserved, including Home custom position. New178 focused SDL/control/layout/hotplug checks plus55 native group checks pass; ARM64 incremental build SUCCESS2s. APK34D39C5F3AD9394CBCA2F0A03A4EF29676CEA416E4BC289FE2B04C32F5FBF6EC. Installation follows; PC/main untouched.

2026-11-18 Android Controls candidate: ordinary Pause->Controls now opens a submenu containing persistent Crane Sensitivity slider (25%-200%,100%=existing constant1.5x) and Button Layout. Layout opens prior spawn-backed drag editor; Done/Back returns to Controls and Controls Done returns to pause. Reset Layout preserves sensitivity and aligned positions/joystick defaults. Schema3 stores sensitivity atomically with seven positions, reads prior schema1/2 at100%; no curve/acceleration restored. Buttons now inactive alpha175/255, active245/255 with brighter fill/double yellow contour. Magnet uses original menu cursor0 palette artwork, Attack uses original model670/frame1 of red0x4012 marker through shared part-mesh rasterizer and actual Training1 palette; transparent coverage retained, missing presentation artwork falls back to labels. Group renamed Assign; behavior unchanged. New mobile-control-art.h allowlisted, no commercial/generated assets committed.204 focused SDL/gesture/layout/icon/persistence/hotplug checks plus55 native group checks pass; actual Controls, layout and active-state captures inspected. ARM64 incremental build SUCCESS3s. Installation identity follows; PC/main/pacing untouched.

2026-11-18 final user revision restores Attack text and removes pointer arrow from original magnet artwork with explicit per-row alpha mask; magnet body/black shading unchanged. Removed now-unused attack-art helper/policy entry. Assign label retained.204 freshly compiled focused SDL/gesture/submenu/icon/layout checks plus55 native groups pass; actual active-state image reviewed, Attack text and arrow-free magnet confirmed. Final ARM64 incremental SUCCESS2s, APK70CCFBC48EFBCB6A0D844ED2604333111E81E5B5474C7F2D6902274D7A457F97. Earlier98F474A4 installed successfully while revised artwork request arrived, not launched/accepted and superseded by this candidate. Installation result follows.

2026-11-18 user-requested Android Magnet button indicator follows actual crane magnetEnabled state, a mobile UI modernization only; no gameplay state/action change.

2026-11-18 user latest saved Android layout replaces earlier default: Multi-Click/Attack/Magnet/Assign aligned/evenly spaced, lower right joystick; Reset Layout restores it and preserves sensitivity.

2026-11-18 Android Controls reuses approved original-art pause frame, original font/main slider without icon, shared buttons with in-panel side-by-side Layout/Back; main Options restores Controls at removed Display position. Intentional mobile UI modernization; existing desktop Display untouched.

2026-11-18 resource-block magnet classification: original488E70 initializes class28 pickup byte1EA=4;488250 initializes the actual player magnet1EA from player0..3. Original477BE0 selection and48AC80 capture compare the actual current bytes, accepting matching categories or load5. Thus an unchanged category4 block is excluded by an ordinary player magnet. This is recovered constructor/default behavior, not an observed runtime comparison or a claim about every later script/category override. At that recovery checkpoint the ordinary compatibility carry route was not yet reconciled with this rule; broader crane/capture approximations above remained unfinished, not approved modernizations. Do not invent native crate capture to preserve that approximation. The native capture reader now uses the real magnet common category byte, independently of its player selection index; a controlled normal-host category probe verifies the distinction without a new user control.

2026-11-18 native resource-block ownership candidate: normal class28 input now uses the existing carrier eligibility hook with both actual current pickup category bytes. Default4 versus player0..3 is refused, and matching/load5 is not replaced by a whitelist or forced override. This is recovered source behavior becoming connected to the normal host, not a newly approved modernization. Source root/common/header/terrain/cargo/liquid ownership is implemented and normal-frame/route/intake checks pass; optimized combined validation and installation are still pending at this entry. Actual delivery identity remains in docs/PROGRESS.md. Matching-category child-bearing native capture and the other previously recorded crane boundaries remain unfinished.

2026-11-18 installed native resource-block ownership: reviewed bfd3be46/EXE1189B43A is now the normal Tanktics copy, with52 optimized suites passed and independent installed hashes verified. The recovered current-category eligibility above now governs ordinary class28 input in the installed host; no invented neutral-block magnet capture is retained for this adopted path. Main acceptance is still pending; broader crane/capture boundaries remain as recorded.

2026-11-18 Android retry YES/NO touchscreen controls and fresh-tap win/loss dismissal are input adaptations; original audio admission/retry delay and keyboard/controller paths retained. Red launcher background and full-size main Controls/black outside plus matched pause dimmer are user-requested UI modernizations. Restoring the missing original high-score baseline is packaging/asset recovery, not a gameplay modernization.

2026-11-20 user-requested radial default supersedes vertical-column default: equal .105-height Magnet/stick centers at y .71, three .065-height controls at45-degree arc intervals, smaller .075-height Home. Layout remains customizable and sensitivity preserved. Touch latency improvement is Android input adaptation: direct same-poll movement translation removes proven SDL sentinel/requeue frame without altering original simulation, sensitivity or frame pacing. No end-to-end hardware latency claim before phone test.

2026-11-20 exact user-adjusted Pause position becomes default. Tap anywhere in the original Part-o-Matic parchment maps Tab; minimap completed tap maps Backspace/ungroup. Dragging those regions never invokes the tap shortcut. User-approved reduction of touch drag onset6->4 logical pixels recognizes short swipes earlier while retaining3px tap jitter and no drag-release commands. These are Android input modernizations; PC/native simulation and stable frame pacing unchanged.

2026-11-20 user approves experimenting with latest resolved touch-controlled crane/camera/carried-stack presentation after verifying Smooth Motion off feels sooner. Other bodies retain chosen Smooth Motion; physical controller/mouse returns to original interpolation, pause resets ownership. No prediction or physics/simulation rate change. Magnet touch button now invokes original right-click action at finger-down with no release repeat; actual-state highlighting retained. These are Android input/presentation modernizations pending hardware acceptance.

2026-11-20 user refines responsive touch presentation: map/camera retains Smooth Motion; only crane/magnet/carried stack uses latest resolved positions during touch movement. No prediction or authoritative state change. This supersedes the prior latest-camera portion of the mobile trial; hardware acceptance pending.

2026-11-20 user rejects latest-resolved crane display on mobile and restores original Smooth Motion to all movement. Preserve original interpolation during subsequent core imports even if desktop core adopts the rejected mobile trial. Touch-only pinch zoom is requested: two world fingers use existing eased50–100% zoom; gameplay buttons plus a world finger do not pinch or produce release commands.

- TKT-211 (2026-11-18, user requested): show a green idle border on the training category icon after all eight lesson completion bits are set. Native hover/pressed art remains unchanged. The original game does not have this category completion marker.

- TKT-211 shade correction (2026-11-18): use the existing completed-lesson outline palette index209 (RGB96/212/0), replacing the approximate pure-green mapping.

2026-11-19 shared-raster maintenance: original cached sprite pixel arithmetic remains the736x552 default. The shared destination surface now also represents the already-approved16:9/16:10/zoom world canvas, matching the existing polygon surface adapter. Packed signed distortion offsets retain their original736-byte storage convention; both normal RGB composition and the shared indexed path reuse the existing nearest-row/X displacement decomposition, addressing that spatial offset at the actual destination pitch. This is maintenance of the accepted variable viewport, not evidence that the original game had variable-resolution rendering. Default output and packet mutations must remain byte-identical. Normal whole-object batch activation is still pending.

2026-11-20 user requests Sandbox responsive Smooth Motion split in core: preserve camera/map and free object/tank interpolation, use latest resolved crane/magnet/current held-stack poses for mouse, keyboard and controller. No prediction or simulation/input/sensitivity change. Implemented candidate pending focused checks, normal installation and user acceptance; not recovered native behavior. Android source8999491c remains independently touch-gated.

2026-11-20 mobile drag ownership safeguard (user requested): retain first world finger across later button presses/misses. Secondary world input never commands or becomes the movement owner; deliberate distance-changing pinch temporarily zooms only when active Zoom is enabled, then original drag resumes without a jump. No prediction, smoothing, sensitivity, native physics or frame pacing changes.

2026-11-20 user replaces factory side-animation concept with a green pasture and grazing sheep, explicitly rendered in-engine. Optional mobile menu backdrop reuses actual Training1 terrain/contact grass and shared original sheep grazing program0x401b/model renderer/ground shadows; ambient flock placement is authored menu presentation, not original main-menu behavior or a campaign simulation. Existing menu sizing/input and music remain unchanged; acceptance pending engine preview.

2026-11-20 pasture refinement requested: natural freely wandering/grazing flock, actual elevation and small animated pool. Ambient menu adapter uses original Training2 grass/contact/water, source SheepNavigation choices/turns and walking/looking/grazing programs with native lighting/shadows; authored flock placement and ambient motion are non-authoritative menu presentation, not an original mission or replacement gameplay sheep system.

2026-11-20 menu pasture refinement: user requests48-sheep quieter flock, original medieval flame-tank drive-through roughly once per minute and quiet grazing/engine/fire/sheep audio following Effects beneath the OST. This is an authored ambient non-lethal menu gag using recovered artwork/clocks, not campaign combat behavior. Main-menu exterior now shares the exact accepted pause contour; all interior dark/black shading remains opaque, asymmetric lighting is preserved and bilateral rail shape guides extent. Phone installation pending candidate build.

2026-11-20 refined pasture installed source654f2304/APKADBB0A2C; native integration verified, phone visual acceptance pending.

2026-11-20 user requests burning menu sheep bounce like gameplay and reports footer notch. Shared original423870 panic launch/spin arithmetic now serves native gameplay and ambient sheep; menu adapter integrates visible hops/fire following. Main-only symmetric footer contour restores16 dark pixels, accepted pause silhouette retained. Source verified, phone rebuild/install pending.

2026-11-20 footer/hop refinement installed source8d87734c/APKACF9BA47. Exact phone package identity verified and saved layout/report pairing preserved; phone asleep, human visual acceptance pending.

2026-11-20 user requests more spread/random initial pasture flock and slightly more frequent tank. Candidate48-sheep continuous random placement with65px separation, varied headings/timing, per-session seed; tank interval45–65seconds. Intentional ambient menu presentation; source validation/install pending.

2026-11-20 user adds original-art sandy shoreline, rocky raised patch, sparse trees/plants. Menu-only cached terrain reuses native original material transitions/raster fragments and source heights;8 original Training2 tree/plant sprites are placed in depth order outside tank corridor, sheep remain on grass. No campaign material/contact/RNG changes.26 actual menu checks across5 seeds plus3014 native panic checks pass; native visuals inspected, build/install next.

2026-11-20 user explicitly requires keeping the incline. Original packed heights, contact heights and slope-shape fragment choices retained. Pasture landscape installed source d2b342c3/APK0B9C9C96; exact phone identity and saved settings verified. Phone asleep; human visual acceptance pending.

2026-11-20 annotated placement request supersedes random flora arrangement:4 flowers clustered upper-left, rock surface upper-right, original tree BOTTOM RIGHT, exactly2 incidental accents, continuous sand to water. All elevation areas stay unchanged. Intentional ambient menu composition; candidate in validation.

2026-11-20 marked arrangement source verified:26 actual menu checks across5 seeds include pinned positions, red-area rock centroid and exact unchanged base-height/slope signature; native image confirms continuous sand/water edge.3014 native panic checks and accepted pause coverage retained. Rebuild/install next.

2026-11-20 final user refinement:three clustered upper-left flowers and fourth near pond; enlarge upper-right rock to marked blue area. Coordinates/material footprint are authored in native-prototype/menu-pasture-layout.txt so vegetation/rock tuning can repackage content without native edits; original elevation/camera unchanged. INSTALLED source1e4ce449/APK6F24DE7F; cached repack verified1s. Engine-rendered image verified, phone asleep so fresh phone visual acceptance pending. No PC/main promotion.
2026-11-20 user marks upper/right grass to fill with stone continuing offscreen. Ambient-only rock footprint enlarged/moved; actual native material transitions and terrain elevations preserved. Engine render verified; Android install next.
2026-11-20 user requests varying ambient medieval tank paths with occasional vertical crossings. Authored menu-only presentation; original tank art/fire/reactions reused, no campaign AI redesign.
2026-11-20 stone-edge continuation plus changing/vertical ambient routes INSTALLED source8f2a736f/APKC4C797A5;27 native menu checks plus original panic/crash fixture pass, phone package/layout/startup movie verified. Human menu route acceptance pending; no PC/main merge.
2026-11-20 user requests one original statue on ambient upper-right stone patch. Reuse native Training2 grey face sprite6, explicit stone ground placement in authored schema2; intentional menu composition, not original campaign behavior. Validation/install pending.
2026-11-20 grey statue INSTALLED at user blue-dot location, artwork center~(860,73), authored ground anchor R.90/95, schema2. Source9df2218f/APK05FF3D13 verified, native rendered visual and27 scene checks pass. Phone Dozing; bootstrap layout refresh/on-phone visual pending wake. No PC/main promotion.

2026-11-20 requested responsive Smooth Motion split installed in normal core source96c619ee/EXE697F2F30 after11exact optimized checks. All core inputs use latest resolved crane/magnet/current held-stack positions while camera/free bodies interpolate. TKT231 structured user validation pending. Existing physics, inputs, sensitivities and frame pacing unchanged; no hardware latency measurement/main/release acceptance inferred.

2026-11-20 USER REJECTED responsive Smooth Motion split after testing; explicitly requested old behavior. Restored original camera/crane/held/free interpolation in source and exact normal4ab7651e/DF89B4B3 build. Earlier responsive proposal/installation entries are historical and superseded. TKT231 validation withdrawn/deferred; do not re-enable unless user explicitly requests reconsideration.

2026-11-20 user requests original loading panel exterior trimmed over menu pasture, same presentation approach as main menu with independent rounded rail/cast-shadow contour. Interior/emblem/RGB preserved; Android only; verification/install pending.
2026-11-20 loading-panel exterior and smooth lower-right contour INSTALLED source47d3154c/APK6EE2529B; original artwork/RGB/interior/shadow retained, Android loading alpha only. Focused actual-asset and21 framing checks pass; native checker image inspected, transient phone loading acceptance pending. No PC/main change.
2026-11-21 user explicitly authorizes changing ambient pasture elevation: shallow curved left valley and another gentle rise, water/shore untouched. Supersedes prior keep-all-elevations instruction for this menu scene only. Reuse original native terrain shapes/fragments/contact arithmetic, preserve campaign/shared source heights. Validation/install pending.
2026-11-21 curved left valley + gentle right rise engine preview validated,24lowered/31raised source vertices with matching native shape/contact and protected pond/shore. User requests review before finalizing; Android build/install on hold. Phone still35a1ecd7/APK040AC2EB.
2026-11-21 user refines preview: curved channel continues offscreen above/left rather than enclosed dip; move right props to crest and separate flat areas. Revised source/native preview validated; user review before finalization remains pending. No phone build/install.
2026-11-21 user approved revised actual-engine curved channel/rise/prop preview. INSTALLED source7fa5b77d/APK7D56AB10 over latest shared-core sync, exact7private files preserved. Pond/shore protection unchanged; menu-only authored geometry, not campaign behavior. No PC/main merge or full gameplay acceptance inferred.
2026-11-21 user approves replacing touch Multi-click toggle with300ms stationary hold for original Shift-click; minimap tapHome/400ms holdBackspace; remove Multi-Click/Home buttons and align remaining Attack/Assign concentrically around Magnet. Preserve drag/pinch/physical controller and normal single-tap behavior; implementation pending.
2026-11-21 touch gestures INSTALLED source33f93ab1/APK3363C7EC over core3a264e6f/08ac605f.300ms fresh stationary Shift-click, minimap tapHome/400ms holdBackspace, removed Multi/Home UI and equal-radius Attack/Assign.403 actual SDL+55group checks PASS; TKT-242 requests phone ergonomics/normal-play check. v4 layout migration intentionally repositions only Attack/Assign, preserves other control values/saves; no PC/main merge.
2026-11-21 user requests slightly quicker touch Multi-click:250ms instead of300ms; minimap Backspace remains400ms. Verification/install pending.
2026-11-21 requested250ms Multi-click verified and packaged source1b95f252/APK6B6B3ADF; installation failed after Wi-Fi loss. User explicitly paused delivery/save for later. Last verified phone retains accepted300ms source33f93ab1/APK3363C7EC; do not resume until user requests.
2026-11-21 user approves two-finger stationary tap toggling original Attack/Ctrl and removing Attack button, queued with250ms Multi-click. No single-tap wait added; only overlapping fresh contacts form chord, motion/drag/pinch cancels. Assign swatch-hold proposal not approved; keep Assign button. Installation paused.


## Android circular Pause control (user 2026-11-21)

The user requested a small circular Pause control with a two-bar symbol, corrected from top-right to bottom-right. This is an intentional mobile presentation modernization. Preserve ordinary pause/intro behavior and other touch controls; migrate only the Pause position once, retaining later layout customizations.


## Android audio ceiling and Pause padding (user 2026-11-21)

Cap mobile playback output at half amplitude across SDL gameplay/music/menu/outcome/native-movie devices and Java movie playback, retaining full-range sliders and the original relative mix. PC audio is unchanged. Preserve Pause's right-edge distance and move it upward so bottom padding matches; migrate only Pause Y once, keeping later custom layout edits.

2026-11-21 user requests varied mobile menu sheep activities at boot. Mobile pasture now seeds grazing/turning/walking through its existing menu navigation/animation logic, preserves initial positions, and staggers actual program phases. Menu-only intentional modernization; campaign/native sheep/RNG and PC menu unchanged. Verification and delivery pending.

2026-11-21 startup activity variation installed source1cd2c5f9/APKAB433F5E. Actual menu firstdraw16visible sheep/3activities/4programs;29scenechecks pass; sevenprivatefiles/twosaves preserved, cold menu initialization verified. Mobile-only, no native campaign or PC behavior change.

## Android window ownership compatibility (2026-11-22)

Existing phone-native canvas and removed desktop Display roots remain approved mobile policy. TKT-232 platform correction makes all desktop aspect/resize fitting unavailable onAndroid, preserving supported fullscreen/style and actual phone geometry. This replaces the insufficient aspect-only guard; no game physics, settings, controls or rejected smoothing changes. It is platform compatibility for the existing modernization, not recovered1999behavior.

## Android window ownership compatibility (2026-11-22)

The existing phone-native canvas and removal of desktop Display controls remain the approved mobile presentation policy. TKT-232 exposed a platform adaptation error: Android SDL supports changing fullscreen style but has no desktop SetWindowSize hook. GameplayWindow::fit now leaves Android geometry to the platform; supported fullscreen transitions and the desktop aspect/fullscreen implementation are preserved. This is a compatibility correction to that existing mobile modernization, not recovered1999game behavior or a new gameplay rule.

### Mobile Controls sensitivity arrows (user 2026-11-22)
User requested native volume-style decrease/increase arrows beside crane sensitivity,5percent per tap, with Button Layout centered between heading and sensitivity. Intentional mobile interface modernization; no gameplay sensitivity curve/default change.

### Momentary mobile force attack (user 2026-11-22)
Replaces persistent two-finger Attack mode. Second finger on play area previews native Ctrl targeting; release both to issue one force-attack at the crane current position, then clear owned Ctrl. No separate finger-based aim point. Preserve pinch/drag/control cancellation and touch-specific training wording. PC vibration separately disabled/repair paused by explicit user instruction; phone haptics unaffected.

### Controller initial selection continuity (2026-11-22)
Shared PC correction preserves an explicit tank selection on the first controller handoff and initializes the automatic swatch once. Mobile touch gestures/palette remain unchanged. This extends existing input modernization, not original native behavior.

### TKT-262 boulder-only tank-part squash (user2026-11-22; queued)
User confirmed original squash and requested an easy cosmetic suppression only for boulder-killed tank parts; preserve debris/explosion and other squash. Approved modernization, not a native fidelity defect; queued after functional TKT-263 delivery.

### Boulder-kill tank-part squash suppression (user TKT-262,2026-11-22; implemented and optimized-tested)
User confirmed the original game also emits compressed tank-part copies when boulders destroy a tank, then requested an easy cosmetic change suppressing that squash only for boulder-killed tank parts. Preserve explosion/debris and every other original squash interaction. This is approved intentional modernization, not an original-behavior defect. At the existing native boulder/member contact boundary, retain the original compressed copy allocation, lifetime, source death flags, shared pool pressure and cleanup, but clear only its native graphic visibility bit. Ordinary tank debris, explosions and unrelated sheep/part/resource squash retain original behavior. Optimized actual normal contact/rendering/lifetime/free-slot reuse and adjacent original damage, parented/independent/black-sheep crush regressions pass. Seven private files preserved. Installed in normal PC source3d0fcb02/EXEE5603784 after private-state and rollback audit; structured TKT262 cosmetic verification is pending. Android counterpart installed as sourceef0767ba/APK345CF8BC with private-state/readback verification; User passed TKT262 at2026-11-22T22:25:40.462Z with normal-PC E5603784 response snapshot; this does not identify a running phone build or accept the entire combined branch/main.

2026-11-22 Group Selection clarification: use terrain directly beneath the crane, not the hovered-object context marker (which snaps to tanks). Box anchor and endpoint are crane-ground projections; normal mobile crane/camera drag remains active. This supersedes the earlier context-marker-point interpretation.

TKT-271 installed2026-11-23: normal PCd41f985b/E43B and Android6bc38775/621A, qualified native preview/HEALTH/armor checks and private-state audit pass; explicit user visual validation pending under271. Original resource files remain unchanged.


2026-11-23: User-approved Group Selection extension: tanks inside a live drag box preview only the existing translucent green tank material. No per-tank range/rank hover effects; final selection remains unchanged.

2026-11-23: User requests temporary mobile launch welcome on every fresh app entry (not persisted), rewritten personal greeting in existing menu frame/credits font with bottom DISMISS. Original native game has no such greeting. Hook follows opening movies and precedes main menu; skip/dismiss inputs remain isolated.

Welcome refinement2026-11-23: single centered paragraph, existing starting height, native credits font size, WELCOME in bottom ribbon, DISMISS centered between last text row and ribbon. Every fresh launch until user finalizes.

2026-11-23 supersedes every-launch welcome: persist explicit dismissal in private mobile-welcome.ini; show once per fresh app data, preserve across updates. No layout change.

2026-11-24 User-requested mobile confirmation hierarchy: action title above centered ARE YOU SURE?; LEAVE GAME, REPLACE SAVED GAME, LEAVE LEVEL. Existing fonts, buttons and confirmation actions retained; desktop unchanged.

2026-11-24 Pause presentation request: PAUSED in bottom red ribbon, remove redundant top PAUSED and resume/cancel footer instructions, including exit confirmation. Preserve submenu titles, button geometry and input actions.

2026-11-24 Pause button stack centered in usable panel interior (root y189..385; shared draw/hit geometry); page ribbon reflects NEW STUFF/DISPLAY/CONTROLS rather than PAUSED, no duplicate top title. Help/Gestures and Welcome retain requested titles. Main-options stale Modernizations label renamed New Stuff.

2026-11-24 Main-menu Controls draws native frame and control pixels directly, no inset raster enlarged back to full size. Matching native touch coordinates, 40px X/footer placement; retain pause host and Help.

2026-11-24 Consistent native Controls ribbon lettering size on mobile; main-menu New Stuff X matches previous Options position520,204 on both versions. Reserve right column from row/scroll admission so close button remains usable.

2026-11-24 When Group Selection is disabled, stationary world-area holds issue no command/additive click; only ordinary taps select/command. Enabled Group Selection long-press behavior retained.

2026-11-24 Correction supersedes blanket disabled-feature hold cancellation: long press still adds/removes friendly tanks with Group Selection OFF; only native movement/attack/collect fallback from that hold is blocked. Ordinary taps, enabled box selection and other controls retained.

2026-11-24 Remove play-area yellow long-press timer cue at user request. With Group Selection OFF, long-press selection haptic occurs only after native friendly add/remove succeeds; empty ground is silent. Preserve long press, enabled box ready/capture pulses, ordinary tap, minimap/palette feedback.

2026-11-24 User explicitly classifies category completion green outlines as a modernization. Extend existing completed-Training outline to Time Trials (all8completion bits) and each campaign era (all6sequential missions); preserve original hover/press artwork, unlock/progression and save semantics.

2026-11-24 Cosmetic cleanup of modern mobile sensitivity knob: remove leftover original interior marking using actual body-colour spans, preserve original edge/shadow and all slider behavior.

- 2026-11-24: user-requested Options presentation uses the bottom ribbon as the sole page heading, including submenu Help. Content groups recentered; close positions retained except gallery close buttons moved up18logical pixels. Existing native fonts, sizes, settings and actions retained.

- 2026-11-24 follow-up: restore Music Gallery X to its prior373px height; Animation Gallery remains355px. Mobile Help ribbon uses the same unscaled native label style as Controls; guide text unchanged.

## Desktop mouse sensitivity — 2026-11-28

User requested50percent higher default mouse sensitivity. Shared CarrierDeviceInput uses1.5 for desktop SDL mouse counts and1.0 on Android, preserving mobile's independent touch sensitivity. This is intentional modernization, with native filters/physics unchanged and no new controller setting.

- 2026-12-03: User requests maximum V/fast-flight speed +20% (20 to24 units before existing analog gain). Normal flight/sensitivity and acceleration unchanged. Shared PC/controller/mobile joystick tuning.

- 2026-12-04 / TKT-320: Intentional original Future6 mission typo repair: record19disables itself rather than unrelated bonus-trigger17. Original tankdata remains unchanged. Rank rules, rewards and socket markers remain original. User reports star-rank cannot activate rank-one plate after other bonus; no gameplay redesign.

- 2026-12-04: Built-in Future6 production modernization requested by user, explicitly no toggle. Starting-side exterior crates plus all sheep set one extra Future48flamethrower output depth. Keep original48-entry repeating order elsewhere; one replacement only, including supply preview. User confirms9starting-side crates and21sheep:306units, output153, replacing one weapon52with48.

- 2026-12-04 correction: actual exterior L-shaped wall includes12crates, not9. Twelve20-unit blocks plus21six-unit sheep=366; replace nearest reachable weapon output182(364units), keeping output183radar and remainder original.

## Thunderstorms (2026-12-08, experimental)

Optional, saved PC/Android New Stuff setting, initially off. While enabled for testing, storm conditions are always active in gameplay and live menu backdrops: cool darkened world lighting, sparse animated rain, intermittent lightning flashes and delayed authored thunder. HUD and menu artwork retain their colors. Pause/focus suspension stops storm time/audio; disabling clears queued thunder. No physics, targeting or hazard changes. Later occasional weather scheduling is requested but intentionally not part of this always-active test version. Menu thunder uses the quieter backdrop effects level.

Menu Smooth Motion follow-up: all original patrols already use position interpolation; focused native snapshots verify eligible original patrol translations across all four eras. Frontend pacing now reuses the normal60Hz presentation clock rather than adding a fixed10ms sleep after rendering. Native animation clocks and AI are unchanged.

Thunderstorm refinement (2026-12-08): lightning restores normal scene brightness instead of a white overlay. Rain is a deterministic projected-world field, carried out of frame by camera motion and scaled with zoom; streaks align with the same down/right fall velocity. No viewport reseeding or particle wrapping.

Storm atmosphere expansion (2026-12-08): Thunderstorms temporarily overrides any map sky with a dense slate-gray storm sky, even if ordinary Skyboxes are disabled, restoring the prior setting when off. Tiny terrain/water impact flecks render beneath scenery without water rings or simulation changes. Slightly denser/more opaque rain, deeper5second distant thunder and a quiet continuous4second rainfall loop follow existing storm pause/volume/off rules. Snow request canceled; no snow changes.

Storm refinement (2026-12-08): soft indexed gray cloud transitions replace contour bands; quieter/softer rainfall; cosmetic water dripping from friendly/enemy tanks. Weather enters over6seconds and leaves over8seconds with sky/lighting/audio fades and decelerating rain. Reversals preserve particle travel; pause holds the transition. Menu era changes retain weather intensity/audio. No simulation/liquid-actor changes.

Menu backdrop correction (2026-12-08): native crane/bird/magnet graphics and their generated shadows are suppressed only in the backdrop, retaining listener/simulation ownership and normal gameplay visibility. Weather refinements retain original palette/native pixel scale as explicitly requested.

Storm sequencing refinement (2026-12-08): six-second sky/terrain darkening completes before precipitation, followed by three dry seconds and a six-second rain/ambience fade-in. Ground impacts and tank drips wait with the rain; lightning waits until rain begins. Exit remains eight seconds. Sky transitions use 24 whole-sky palette color stages rather than a spatial pixel dissolve. Existing normal sky softness preview is separate and awaits approval before expansion.

Rain lighting refinement (2026-12-08): full rainfall adds a subtle neutral12/256 map attenuation beyond the dry darkening, following the rain envelope. Peak lightning still restores original brightness.

Approved cloud treatment and rain-drip cadence (2026-12-08): softer palette-blended, smoothly sampled daytime/dusk clouds match approved Clear Morning preview; night stars retained. Tank rain drips use three emitters at0.35–0.605s periods, approximately3x prior frequency, exclusively while rain is present.

Neutral storm darkening (2026-12-08): equal RGB brightness attenuation replaces colored map tint; rain-only attenuation increased18/256. Sky transition palette selection constrained to neutral/source hue family to prevent green or unrelated intermediate hues;24global stages retained.

Blue precipitation (2026-12-08): rain streaks and cosmetic surface/tank drips use blue presentation colors; overall environment darkening remains neutral.

Streaming rain runoff (2026-12-08): tank-only cosmetic blue runoff uses three stable emitters, closely spaced overlapping drops and short three-pixel streaks for consistent near-streaming water, exclusively during rain.

Contour-aware runoff (2026-12-08): presentation emitters follow native-transformed part mesh extrema, prioritizing weapon protrusions and draining covered outlets to lower support contours/outer edges. Streamed blue rain runoff remains cosmetic and rain-only.

Natural weather/runoff refinements (2026-12-08): enabling Thunderstorms triggers an immediate storm; natural gameplay eligibility40percent per level,4–10minute storms and10–30minute dry gaps. Menu forecast survives era changes; pause/focus stops time. Tank runoff has irregular burst/rest windows; moving tanks shed about25percent fewer drops while existing drops finish. Weather ambience quieter and ducks beneath normal gameplay effects, without changing native SFX gain/priority.

Moving/stationary runoff clarification (2026-12-08): moving tanks keep roughly half the stationary runoff births, producing scattered drips versus fuller stationary streams; both retain uneven pauses. Original seven-effect voice policy retained; weather streams separate and ducked under gameplay.

Rain/ambience crossfade (2026-12-08): era gameplay ambience tracks fade out with the rain envelope and restore on exit without track restart or changing saved music volume. Gameplay SFX and non-ambience menu/outcome/TimeTrial music retain their separate owners.

Rain lighting refinement(2026-12-08): darker rainy environment; native lava/fire keep their authored brightness through explicit draw-coverage masks, including ordinary foreground occlusion. Interface, dry weather and lightning-normal-brightness behavior preserved.

Weather refinement(2026-12-08): UI overlays/hover glows keep normal brightness and are not rain-tinted; sheep are normally lit across all animation frames, including model726 reused by a boss projectile. Luminous impacts and scoped Future motor/boss eye/lamp details retain brightness. Rain mix restored without SFX ducking; bird crossfade retained. Midpoint darkness, longer lightning pulses, water-blue rain/drips, more pitter-patter.

Menu backdrop variety refinement (2026-12-08): shuffle all eight existing encounter roles without immediate repeats; retain randomized safe pan/arrival routes and avoid consecutive identical same-team builds when alternatives exist. Era order and first-level weapon limits retained. Final-level rain remains on the ordinary forecast schedule; always-on request withdrawn.

Weather/menu final refinement (2026-12-08): retain all UI brightness; shade every sheep frame; preserve scoped energy bursts, Future motor lamps and full boss red panels/orange circles/white eyes; midpoint scene darkness, longer lightning, water-blue rain and denser ground patter. Remove effects-busy rain ducking and restore steady original rain gain, retaining bird/rain crossfade. Final level uses ordinary intermittent forecast. Menu encounter shuffle avoids immediate role repeats; varied builds retain pure eras/first-level weapons and established safe routes.

Rain presentation follow-up (2026-12-08): button lamp pixels retain brightness with shaded housings; native staged command cursor/range identity participates in UI protection; background-blended shadows retain underlying lava emission instead of clearing a rectangular footprint. Tank runoff varies smoothly rather than switching all outlets on/off, with moving tanks still shedding fewer drops.


Rain appearance/audio refinement (2026-12-08): rain streak opacity120/256 (previously80), deeper water-blue tint32/112/232. Rainfall audio uses continuous floating-point volume and a smoothstep envelope across the existing six-second rain arrival/departure strength; peak gain remains0.10. Forecast timing, dry darkening/hold, gameplay sound voices and UI/emissive preservation unchanged.


Rain streak styling (2026-12-08): fourteen-pixel streaks at native scale (previously nine), saturated water-blue24/120/248 at176/256 peak opacity (previously120). Follows zoom and existing world-anchored fall direction; audio ramp and forecast unchanged.


Menu scenery expansion (2026-12-08): each campaign era visit randomly chooses its first or second level. Weighted starting era and sequential era cycling retained; both variants use existing terrain-safe pans, scenery cleanup, first-level weapon limits, traffic/audio/weather, and remain isolated from actual campaign progress.


Original renderer compatibility (2026-12-08): rain normal menu/campaign/training paths now select blue and blend results exclusively from each original256-color level palette using cached byte-index lookup tables. No shader or free RGB alpha for normal rain streaks; fourteen-pixel water-blue styling retained within palette limits. Skyboxes already use prepared indexed textures/two-color ordered dithering and palette transition tables; legacy RGB display bridge now expands that same indexed sky transition instead of free RGB blending; unused RGB transition owner retired. These remain authored modernizations, not recovered original rain/sky content. Original executable EFB9650F instructions46003F/46004B/46004F/460053 confirm byte texel, destination-byte and table-result writes; rendering capability evidenced, period machine frame rate not benchmarked.


Menu odds clarification (2026-12-08): starting era25percent each, overriding50/25/15/10. On every chronological era visit choose level1or2 with equal50percent probability.


Rain impacts (2026-12-08): six pitter spots per64pixel cell versus two; exact falling-rain palette blue for the bright fleck, same-hue faded palette shade; terrain/water flecks retain native occlusion and no expanding rings.


Rain readability (2026-12-08): peak streak opacity152/256; palette-table ink darkens continuously with background brightness for snow/pale ground, while dark-ground ink stays water-blue. Authored original-palette presentation refinement; no change to terrain, UI or weather timing.


Sky/range refinement (2026-12-08): soften all normal sky backgrounds including nights/reference, retain crisp original stars. Rain uses existing night cloud field with a few original stars filtered through gaps; daytime rain uses cloudier dark-blue gaps. Dry nights retained. Weapon-range light blends darken with ground during rain by user choice; cursors/selection highlights remain protected. Rain contrast/translucency values retained.

Smart Tanks factory approach correction (2026-12-08, TKT-342): preserve original D admission for the actively attacked Part-o-Matic root in the Smart planning copy. Its physical C footprint must not exclude every short-range firing goal. Other factory obstacles, physical collision and original weapon stopping ranges remain. This corrects the optional Smart Tanks implementation; baseline AI is unchanged.

Natural storm schedule revision (2026-12-09): every enabled scene uses a10–60minute dry countdown, with no per-level eligibility roll. Storms remain4–10minutes; subsequent dry gaps also use10–60minutes. Saved enabled startup stays dry, manual off/on retains immediate staged storm and menu handoff preserves the forecast. Supersedes the earlier40percent/10–30minute schedule.

Rain presentation follow-up (2026-12-09): ground/water splashes persist .20seconds with a brighter208/256faint-blue palette shade. Storm exit fades rain first for up to6seconds while preserving darkness, then restores sky/map lighting over8seconds. New dry countdown begins after clearing; handoff retains exit phase.

Snow/rain readability (2026-12-09 follow-up): infer pre-storm surface brightness for adaptive rain ink; preserve native-palette blending. Ground/water splashes receive modest25percent relief from storm attenuation through scoped native coverage, still darken and remain occluded by foreground objects. UI/luminous material protection remains separate.

Rain impact onset (2026-12-09): delay initial ground/water pitter-patter until integrated rainfall has traversed the source viewport height. Retain per-storm arrival through menu handoff/zoom; reset on fresh rainfall after a full stop. Existing splash colors, shade relief, geometry and occlusion remain.

Mobile Smooth Motion pan cadence (TKT-344,2026-12-10): three displayed camera samples suppress native-step pulsing at60Hz; approximately one frame of display latency. Same rendered crop correction preserves crane/attached-load alignment. Manual pan only; Home/automatic flight, pause, cuts, zoom changes and disabled Smooth Motion retain existing behavior. No physical position, input, update clock or game speed changes.
