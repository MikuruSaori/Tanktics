# Intentional modernizations

Keep recovered original behavior separate from requested changes and temporary approximations. The user will identify which category they intend for future requests; record that explicitly instead of silently treating a change as original behavior.

| Change | Classification | Status |
|---|---|---|
| Enter skips the current Training dialogue/camera sequence to the next playable control handoff | **Modernization, explicitly requested by the user** | Implemented on feature/training-dialogue-skip; manual acceptance pending |
| Music/FX knob dragging remains active when the pointer leaves the knob's vertical hitbox; ends on release, focus loss or screen change | **Modernization, explicitly confirmed by the user** | Accepted in v0.1.1; retained in v0.2.0 |

The slider change retains recovered value formulas, endpoint clamps, artwork and arrow/track behavior. Original held-input evidence did not establish independent knob capture; the extended drag tolerance is intentional.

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

Training presentation follow-up: original 3D command cursor meshes, click palette sequence and selected-radar sprite replace temporary green/yellow inspection overlays. Original font3 is recovered; centering the complete message is user-requested viewer placement, not established original layout. Requiring the plate center beneath a complete grounded tank's tracks is also a user-requested inspection boundary adjustment: original Training condition2 queries coarse spatial buckets. The interpolated top-entry assembly fix corrects a reproduced miss in our discrete contact solver without enlarging hitboxes; the original full half-step solver remains unported. No new modernization classification is assumed. See TRAINING-PRESENTATION.md.

Training text/sidebar follow-up supersedes centered text: the user corrected placement to the top and described gradual reveal with sound. Further recovery resolves original panel-mode text rectangle as x170,y10 to630,250 (the prior conditional170 interpretation as Y was incorrect). Original font7 cursor, two-character reveal, four-entry history and typing samples/policy are reconstructed. A49ms display clock, separate typing RNG, partial history wrapping and static-only sidebar remain explicit adapter limits, not newly approved modernizations. The sidebar restores source artwork; live minimap, health and Partomatic logic remain pending. See TRAINING-PRESENTATION.md and GAMEPLAY-SIDEBAR.md.

Enter-to-playable-scene (2026-10-16): Enter/keypad Enter silently advances the existing Training scheduler with ordinary skip input while control is disabled, then stops when control returns. Real tank/terrain/button observations remain unchanged; gameplay objectives are never synthesized. At an already playable point Enter dismisses the current text without additional fast-forward script ticks. Key repeats are ignored, and a bounded incomplete cutscene cannot force control on. This is explicitly modern behavior, separate from the recovered per-message Space signal. Displaying only the current instruction follows the user's correction of the accumulating-text preview; it is not separately classified as a modernization.
