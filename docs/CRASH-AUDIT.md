# Crash-family completeness audit

Work in progress, begun2026-11-28 at the user’s direction. Monitoring is recurrence detection, not proof that every interaction was covered. Preserve individual tickets and user-only acceptance.

## First delivery candidate: complete sticky-charge component lifecycles

Baseline: normal PC1b2283ec /09C52174; Androiddc49cf35 /7395900A. Primary normal-play benchmark: Medieval6, Evil Tank sticky charges hit loose or assembled player tank parts; moving, picking up, rebuilding, damaging and destroying those parts must preserve canonical charge transforms/timers and complete cleanup. Ordinary host already owns type46, physical links, class visits, damage and retirement. Investigate missing adapters and obsolete assumptions in those shared owners; introduce no competing physics or simplified charge behavior. Deliver one coherent tested batch, rather than another single-part fix.

Inventory:81 distinct reachable factory/template component definitions:25tread variants,13motor variants,35weapon variants and8radar era/owner definitions. Census all40profiles’ factory/template banks and1786placed part records; all nonnegative placed models have a catalogue witness. Eight legacy StoneAge1 radar rows use negative model aliases; their kind/variant is covered by the resolved radar definitions. The descriptor validation ranges include unused slots; unused indices are not playable parts. Retained machine inventory: native-prototype/bin/sticky-part-catalogue-20261128.json.

Required matrix columns: loose own-UID/update/render; assembled movement/rotation/articulation; multiple charges and normal selected contact; magnet pickup/recall/release; assembly and detachment while charged; nonlethal damage/burn/status; host destruction; natural charge expiry/retirement; slot reuse and invalid-generation refusal. Report not-run or blocked cells explicitly. The exact original damage, contact and expiry rules, including the distinct host-retirement, tree-squash and attached-charge-expiry paths, remain authoritative.

No claim of exhaustive coverage has yet been made. A model census is not an interaction pass.

## Open/monitoring captured crash review

Captured current tracker snapshot is retained privately at native-prototype/bin/crash-audit-snapshot-20261128.json. These rows are a starting inventory; group by actual shared code and retained fix evidence before choosing new tests. Do not rerun every historical suite or infer fixes from matching error titles.

| Ticket | Status at snapshot | Captured issue | Review disposition |
|---|---|---|---|
| TKT-080 | monitoring | Automatic crash: Native transient constructor lost planned free heads | Pending retained-fix review |
| TKT-082 | monitoring | Automatic crash: Native transient constructor lost planned free heads | Pending retained-fix review |
| TKT-087 | monitoring | Automatic crash: Unresolved native projectile physical visit uid=33 | Pending retained-fix review |
| TKT-106 | monitoring | Automatic crash: Unresolved native projectile physical visit uid=185 stage=3 detail=contact search=coarse | Pending retained-fix review |
| TKT-108 | monitoring | Automatic crash: Invalid displacement sprite | Pending retained-fix review |
| TKT-109 | monitoring | Automatic crash: Unresolved native projectile physical visit uid=181 stage=3 detail=contact search=coarse | Pending retained-fix review |
| TKT-125 | monitoring | Automatic crash: Invalid nominal carrier shadow bounds | Pending retained-fix review |
| TKT-127 | monitoring | Automatic crash: Unresolved native projectile physical visit uid=178 stage=3 detail=contact search=coarse | Pending retained-fix review |
| TKT-128 | monitoring | Automatic crash: Unresolved native projectile physical visit uid=30 stage=3 detail=contact search=coarse  | Pending retained-fix review |
| TKT-138 | monitoring | Automatic crash: Unresolved native projectile physical visit uid=49 stage=3 detail=contact search=fine st | Pending retained-fix review |
| TKT-143 | monitoring | Automatic crash: Unresolved native projectile death uid=203 | Reviewed: current area admission and retained lifetime evidence below |
| TKT-144 | monitoring | Automatic crash: Unresolved native projectile death uid=21 | Reviewed: current area admission and retained lifetime evidence below |
| TKT-150 | monitoring | Automatic crash: Unknown ordinary independent-body free-mode owner | Pending retained-fix review |
| TKT-151 | monitoring | Automatic crash: Unresolved shared native projectile death uid=205 | Reviewed: current area admission and retained lifetime evidence below |
| TKT-153 | monitoring | Automatic crash: Unresolved native projectile physical visit uid=233 stage=3 detail=contact search=fine s | Pending retained-fix review |
| TKT-162 | monitoring | Moving crate with an attached sticky projectile returns to menu | Pending retained-fix review |
| TKT-165 | monitoring | Automatic crash: Unresolved ordinary powerup class/common visit uid=148 | Pending retained-fix review |
| TKT-181 | monitoring | Automatic crash: Original physical root lost canonical ownership group=117 body=124 | Pending retained-fix review |
| TKT-212 | monitoring | Automatic crash: Original component/tank lost admitted native response | Pending retained-fix review |
| TKT-224 | monitoring | Automatic crash: Unresolved native component actor visit uid=8 stage=class/private state=0 temporary=0 ti | Pending retained-fix review |
| TKT-225 | monitoring | Automatic crash: Native tank physical visit unavailable uid=48 | Reviewed: immediate/later-bound/target-local service evidence below |
| TKT-227 | monitoring | Automatic crash: Native tank wrapper shared common unavailable uid=20 | Pending retained-fix review |
| TKT-229 | monitoring | Automatic crash: Unresolved native independent physical visit uid=3 detail=contact sub=pair target=100 cl | Pending retained-fix review |
| TKT-232 | monitoring | Android crash: That operation is not supported | Pending retained-fix review |
| TKT-233 | monitoring | Android crash: Missing original high-score table | Pending retained-fix review |
| TKT-234 | monitoring | Android crash: Unresolved native independent physical visit uid=96 detail=contact sub=pair target=48 clas | Reviewed: immediate/later-bound/target-local service evidence below |
| TKT-235 | monitoring | Android crash: Unresolved native independent physical visit uid=11 detail=owner/history snapshot=0 flags= | Reviewed: original lower-slot fix plus charged-newborn contact below |
| TKT-236 | monitoring | Android crash: Unresolved native independent physical visit uid=11 detail=owner/history snapshot=0 flags= | Reviewed: original lower-slot fix plus charged-newborn contact below |
| TKT-237 | monitoring | Android crash: Unresolved native independent physical visit uid=37 detail=owner/history snapshot=0 flags= | Reviewed: original lower-slot fix plus charged-newborn contact below |
| TKT-238 | monitoring | Android crash: Unresolved native independent physical visit uid=76 detail=owner/history snapshot=0 flags= | Reviewed: original lower-slot fix plus charged-newborn contact below |
| TKT-240 | monitoring | Android crash: Unresolved native marked tank/component death | Pending retained-fix review |
| TKT-250 | monitoring | Automatic crash: Normal native world drawing unavailable: normal world queue pixels model=-1 | Pending retained-fix review |
| TKT-251 | monitoring | Android crash: Normal native world drawing unavailable: normal world queue pixels model=-1 | Pending retained-fix review |
| TKT-256 | monitoring | Android crash: Native tank physical visit unavailable uid=48 | Reviewed: immediate/later-bound/target-local service evidence below |
| TKT-266 | monitoring | Automatic crash: Native tank physical visit unavailable uid=129 | Pending retained-fix review |
| TKT-274 | monitoring | Android crash: Unresolved shared native projectile death uid=147 | Reviewed: current area admission and retained lifetime evidence below |
| TKT-276 | monitoring | Android crash: Android process crash (reason 3, status 0) | Reviewed: bounded editors on both installed platforms; hardware memory boundary retained |
| TKT-280 | monitoring | Android crash: Android process crash (reason 3, status 0) | Reviewed: bounded editors on both installed platforms; hardware memory boundary retained |
| TKT-282 | monitoring | Mobile Stone Age5 late-session crash | Reviewed: immediate/later-bound/target-local service evidence below |
| TKT-284 | monitoring | Android crash: Unresolved native body retirement admission | Reviewed: immediate/later-bound/target-local service evidence below |
| TKT-286 | monitoring | Android crash: Unresolved native component actor visit uid=27 stage=class tick=37506 body=7 flags=1107344 | Pending retained-fix review |
| TKT-290 | monitoring | Android crash: Normal native world drawing unavailable: normal world queue pixels model=-1 | Pending retained-fix review |
| TKT-291 | monitoring | Android crash: Unresolved native resource actor visit uid=6 detail=class mode=1024 timer=18 color=0 spati | Pending retained-fix review |
| TKT-299 | monitoring | Android crash: Unresolved shared native projectile death uid=35 | Reviewed: current area admission and retained lifetime evidence below |
| TKT-301 | monitoring | Android crash: Unresolved native component actor visit uid=42 stage=common tick=10497 body=185 flags=1107 | Pending retained-fix review |
| TKT-302 | monitoring | Android crash: Unresolved native component actor visit uid=339 stage=class/radar-pose body=124 tick=54519 | Pending retained-fix review |

## Rules for completion

For every crash family, record the demonstrated defect, installed correction, shared consumers, retained coverage, missing interaction states and their disposition. Reuse valid historical evidence; run new focused checks where code, a missing branch or new findings justify them. Fix demonstrated gaps, and preserve source-backed behavior. Unknown external/hardware conditions stay explicit; neither repeated non-reproduction nor a finite suite proves no possible future crash. Automatic crash fixes enter monitoring after verified PC/Android delivery; no routine user reproduction request. No final/main promotion is implied.

## Retained-fix evidence review: first pass

These dispositions come from current ticket histories and retained development evidence, not newly rerun checks. Current-code and matrix closure remains pending where stated.

| Family / tickets | Existing correction and retained proof | Remaining audit boundary |
|---|---|---|
| Transactional effect births080/082 | Repeated lethal flame hit/destruction/impact-puff plans corrected | Review shared staging/commit consumers and capacity/reentrant-death cases, rather than replaying just the same flame hit |
| Component/carry geometry087,127/128,153; sticky162/291/302 | Generic cached geometry accepts canonical children; real rig/carry, factory-worker and sticky crate trees have retained normal-frame evidence | Root-contact acceptance did not cover every downstream class/pose/removal callback; full81part matrix and host-family tree closure required |
| Projectile contact106/109/138 | Native type27-powerup, split29/30-magnet and factory sticky leaf readers connected with original packets/backout | Enumerate shared consumers and admitted target classes; factory child/sibling/cleanup interactions distinct from tank parts |
| Explosion recipient143/144/151/274/299 | Fields26/27, protected parts, empty class2 wrappers and crane rig/bird/magnet owners corrected in the existing force/health dispatcher | Build reachable-recipient vs supported-adapter census, with protected/dead/empty/parented states; no universal conclusion from one projectile type |
| Topology/retirement150/181/212/224/227/240/256/266/282/284 | Original detach/dissolution/overload/partial-wrapper/target-local cargo readiness retained; no new solver or blanket skipped contact | Charged partial assemblies, detach/death ordering and active cargo/UID reuse remain explicit cross-products |
| Factory births235/236/237/238; crate unload225/234 | Original sorted scan-entry/generation witness and immediate class28 release before contacts isolated against archived engines | Stress newly created/reused lower UIDs with attached descendants; do not replay unrelated ordinary cargo routes without a changed dependency |
| Drawing108/125/250/251/290 | Hidden sprite no-draw, native style5 carrier shadow and original linear framebuffer/shade-tail handling retained | Review290 full local fix record; existing wide/flash proof is historical, new geometry/packet boundaries need concrete admission evidence |
| Platform232/233 | Android unsupported resize API removed from Android path; original high-score seed restored | Shared geometry consumers and idempotent bootstrap inspected separately; fresh-device evidence remains distinct from package inspection |
| Result-name allocation276/280 | Both OS low-memory reports correlated to pre-fix developer runs; bounded UTF8-to-UTF16 conversion passes actual normal result loop and keyboard | Review every editor consumer and malformed/boundary input; one RSS sample is not a complete memory profile |
| Enemy weapon assets286 | Content census994authored/output weapons,35variants; era-only selector0x400a cache omission corrected | Asset availability was not complete sticky-target lifecycle coverage. Preserve asset proof; close interactions through303 |
| Selected common damage301 | Original cold zero-fill of component private storage restored; release/reuse/reset history preserved | Combine inspected/non-inspected, constructed/reused and parented/held body states without weakening explicit unknown/generation guards |

Harness setup findings: absent legacy Training1 factory/template banks must be skipped explicitly while its separate component assets are included in inventory. The first matrix called startup-only initializePlayableBodyProjections after live type46 births, inadvertently entering the compatibility per-image573 path rather than normal native-world rendering. An untouched fixture smoke passed; charged compatibility render failed. Corrected harness initializes projections once before births and uses the normal native destination thereafter. Those incomplete runs are not gameplay defects or passing coverage. A filter matching zero parts is now an error, not a vacuous pass.

Fresh2026-11-28 O0 loose matrix:81/81 PASS. First charged-before-pickup model0 PASS after source48ad10 admission/recursive pose fix. Full carry, era-matched assembled and charged-removal matrices in progress; remaining status/burn/liquid/inverse-pickup/reuse columns not run. Original60tick charge clock makes the earlier16tick all-gone assertion invalid; original480e00/48bc90/483670 evidence retained, eventual native cleanup now checked. Training1 separate TNPC7parts are all covered. No new installed build.

## Additional charged-target consumers identified for explicit closure

Static current-code review found leaf-only guards at receiver32/33 rotation (stepNativeReceiverRotation), class17 transmitter boundary contact, and independent0/9 drip contact. These are candidates, not confirmed defects: establish reachable original sticky attachment/query selection and normal own-class/common behavior before any source change. Do not relax a guard from text matching alone. Carrier/flying excluded physical nodes, projectile-projectile exclusions, source death timings and original raw UID semantics require separate source admission evidence. Tank-part priority remains303; no unrelated feature work substituted.

Fresh assembled authored-witness column passes79definitions. Twofactory-only parts (hover17/model425 andweapon9/model49) correctly fail test witness lookup, not game simulation; normal contact/stacking cases are now implemented and compiling. Full carry and charged-removal columns still running. Contact construction before/after charge is separate coverage from raw authored template topology.

Fresh O0 charged pickup catalogue PASS81/81, including normal rig movement/Home/release and eventual child cleanup. No platform delivery yet. Contact-built first tread/motor andfactory weapon9 pass; Future hover17 requires correct-era host to avoid an unrelated foreign-radar assembly refusal. This refusal is not a sticky defect and does not justify weakening source assembly rules.

TKT-290 retained fix review complete: actual captured quad crossed a scanline within original allocation; invented rx<=pitch per-row restriction replaced by shared allocation-end span check matching45ff98/460039. Retained optimized16587captured/flat/shaded/native-queue checks plus36403polygon and1518normal world-canvas checks; no new rerun justified by unchanged raster arithmetic. New polygon-model diagnostic is failure-only metadata. New draw geometry or packet consumers remain covered through actual sticky native render matrix rather than another blanket compositor replay.

New shared303corrections: charged pickup admission/recomposition, rotated radar detach recomposition (all8variants reproduced), and terrain/map-edge484fd0 descendant translation (actual immersion exposed stale Y). Current focused scopes/rows are retained separately; no install yet. Actual four-kind held expiry and burn/liquid smoke pass. UID-reuse/restoration adapter review now explicit. TKT-301 cold BSS knownness andTKT-290 linear polygon allocation correction have retained full proof and are unchanged; do not rerun their broad suites without a changed consumer.

Actual UID-reuse closure: model0 dies, real native tank-template root takes its slot, type46 cleanup refuses missing class2 bounds owner. Added actual class2 cached-header/radius adapter matching490be0; fresh O0 replacement+expiry+cleanup PASS. This is a reproduced fourth shared gap, not a theoretical malformed-handle mutation. Other raw-current-occupant classes and noncomponent charge targets remain separate explicit consumers to audit; source-backed inactive-animation/death timing retained.

Full current component gate results:81true native wet cases(O1),81boundary(O2),81real tank UID reuse(O2); other full loose/carry/inverse/removal rows retain their exact earlier source results. Six normal charged contact constructions pass. All specified adjacent carry/cargo/root/motor/radar gates pass on final955production. Four source-backed shared defects restored, no installed update yet. Additional noncomponent target-family consumers remain active wider audit, not silently marked complete.

## Additional retained-family review — 2026-11-28

TKT-165 (monitoring/revision3): Future6 incomplete tread16+motor21 assembly. Original powerup reads owner byte; overbroad aggregate-registration admission was corrected. Current attraction uses attachment.ownerReady() and actual tank contact pose. Historical17captured-admission checks, common17/Future6 presentation8 and normal-host coverage recorded on881f36c6. This review inspected current source and authoritative ticket history, not a new test run. Unknown-owner refusal remains intentional.

TKT-229 (monitoring/revision4): ordinary component contacting a worker sheep nested under treadmill/factory, distinct from sticky projectile contact. Original43c4b0 uses physical-root membership and shared fallback for non14/15 selected leaves. Historical40bb2e95 correction/11117checks/286frames covers genuine nested attachment, read-only preflight, unrelated-leaf rejection, pickup/drop and200following frames. Current recyclable factory dispatch retains explicit selected-leaf routing. This retained evidence does not prove all charged-descendant and typed-factory cross-products; those remain separate audit cells.

Four component sticky corrections delivered: PC0ee09b60/BA8477DF and Androidae0d51bb/C7038EDF. Platform receipts in PROGRESS. Android71private files/2saves unchanged, app left closed. Existing case outcomes remain scoped; broader target-family/lifetime closure unfinished.

## Receiver consumer closure — 2026-11-28

Natural Future3 fine search reaches31/32/33 and original497160/497ce0 admits sticky attachment. Baseline fails relative-pose admission; initial correction then reproduces missing bounds restoration at expiry. Existing canonical receiver adapters and recursive pose publication corrected together. O0 all3leaves and optimized32 pass original constructor, natural fine contact, rotation, expiry and restored header geometry.9253normal receiver pose/render/pause and304common/death pass both optimization levels. Old root-impulse unit assertion fails identically on preceding installed0ee candidate: no passing claim, no production workaround. Fixture local emitter is actual weapon identity/type46constructor, not an asserted player acquisition of enemy68. Receiver enemy/player rejection unchanged. Source evidence: native-prototype/bin/tkt303-original-receiver-sticky-evidence.json. Other target families remain unfinished.

Structure probe follow-up: use the actual coarse/fine/special sequence, rather than fine-only lookup. Class17 is reached by coarse search in Future3 (17probes), attaches, and completes ordinary steps through charge expiry. The receiver-specific initial-bounds equality assertion then fails for17; classify this as an unresolved class-specific expectation/restoration review, not proof of a gameplay defect. No production transmitter change made. This investigation is retained behind the user's immediate TKT-304 pan priority.

## Class17 sticky follow-on (2026-11-28)
Actual normal-frame childless restriction and precharged cargo descendant-composition gaps reproduced independently. Narrow correction passes genuine enemy68 free/cargo/release/terrain/map/water O0 lifecycle witnesses; final optimized/scenery/adjacent verification and delivery pending. Collected17 collision4 immunity is recovered original behavior, not a missing attachment adapter. Exact current evidence and installed identities in PROGRESS.md. Other family rows remain unfinished; this does not close broad audit.

Optimized current slice:2083 actual enemy68 cases across free, collected-immunity/release, precharged cargo pickup/movement/release, terrain/map, water and scenery; anchored17 bounds restoration and38+42 adjacent original transmitter regressions PASS. Current delivery pending; other families not closed.

Class17 source58913013 installed normal PC/B92868E1, private state preserved. Matching Androided0feae6/96E51E5B prepared and signature verified, NOT INSTALLED due automatic-review enforcement of latest installation hold. Full audit remains active. Next actual coverage lead: class34..37 rooted/free charge interactions; verify reachability/ownership before any code change.

## Resumed finale family closure — 2026-11-28

Live47-item snapshot includes the explicit TKT-303 umbrella alongside the retained46 captured/manual crashes. On current accepted-feature source, attached35/36/37 and defeated/free37 single-charge O0 cases pass. Canonical bounds restoration and descendant-preserving finale rotation/translation/contact changes are isolated; actual-emitter sibling witnesses and optimized/adjacent gates pending. No installation or all-family completion claimed. TKT305 WIP is excluded.

Optimized resumed finale candidate:7single/sibling scenarios pass993assertions; normal common78, constructor/source2787 + factory/reuse542, sticky animation11 and independent sticky-root3168 pass. Shared-transient suite retains identical baseline final shade-tail/palette failure; not a passing gate or fixed crash-family claim. Broader ticket matrix remains active.

Fresh optimized complete normal Future6 mission gate passes:5409 opening/normal frames/cargo/objectives/boss delivery/victory checks (1015ending frames) and464factory destruction/original defeat checks (112frames). No new failure in these actual normal-host routes. Ready for reviewed source checkpoint and coordinated platform preparation; installed apps still unchanged.

## Effect-pool family scoped review — 2026-11-28

TKT-080/082 retained497fd0 fix is still present for all four native flame types4/14/23/34: target packet/death executes before a fresh contact-puff plan reads the actual free heads. Scenery handler retains its distinct original puff-before-damage order. Cargo destructor-to-flight path likewise re-prepares after retirement. No stale plan is intentionally retained across those allocating callbacks. Indexed82production declaration/call occurrences privately (not82independent handlers and not proof all have been reviewed).

Fresh focused O0 scope native-shared-transient-lifecycles passes895 original allocation/preflight/exhaustion/removal/reuse/class-common assertions; captured-lethal-burn passes both actual L0 loose and L25 attached targets for timed lethal burn and repeated lethal contact. Existing deliberate unknown-provider rejection diagnostics are expected. The full historical shared-transient/graphics suite still fails a later global-shadow full-queue expectation after the corrected palette check; no global suite pass claimed, no shadow behavior changed. That renderer-test boundary remains distinct.

Next demonstrated cross-platform omission: Android bounded UTF8 name decoding/direct saved-label prefill was not ported into current PC source. Both PC Save and high-score editors retain old unbounded converted-buffer scanning. Existing Android result-loop fix/history276/280 is authoritative; backport only the shared bounded reader/prefill and relevant regression, preserving current PC menus/input. No Android code/build needed for this backport.

TKT-276/280 result-name family review: PC source lacked the Android bounded-name fix; exact three shared functions backported,78new editor/bank/input-boundary checks and full existing frontend continuity pass optimized. Source671ca206 includes these fixes, source-only GitHub backup/tag complete. Android unchanged retains its actual191-frame phone result-loop proof. PC installation pending current-session clearance. No broad platform-memory/stress guarantee from this fix.

## Area-recipient family review — 2026-11-28

Fresh current O0 native admission covers5543actual recipients/30encountered classes/36profiles with33539checks, including all24campaign levels, parented/compound starting objects, both original loaded projectile actors and all7actual class19 liquid types. Profiles28/34/37/39 explicitly lack starting-weapon witnesses. Logs retain source-ready type17/37 choice per level. Near-target original498bc0 admission preserves health/flags/RNG/clocks/all allocation owners; no production code changed. Invalid foreign type17 asset setup and Training4 missing-cold fixture attempts are excluded from pass counts and corrected by actual native dependencies, not guard relaxation.

Current nine relevant area/common/geometry/carrier functions are byte-identical to retained ce5ad71b TKT299 correction: prepare/commit area actor, whole UID/area pass, feedback/geometry/common flags, rig owner and carrier index. Preserve its38actual destructive/retirement/following-frame checks and earlier143/144field proofs as historical validation, not new runs. Remaining distinct state transitions (marked/dead/reused/newly parented recipients and birth/retirement interleaving) must be reconciled with retained topology/cargo/component evidence; initial admission does not itself close them. Class25 sticky text-only lead could not produce a natural source query hit and caused no code change.

PC bounded editors/finale installed source671ca206/C596BB3C; seven player/shortcut files and40geometry hashes independently unchanged. Android70ddfd88/BDD2073348 retains same already-fixed name functions; no duplicate package build needed for these test-only changes. Wider audit remains active.

## Factory lower-UID/newborn contact review — 2026-11-28

Corrected O0 normal SA1 recycling route passes2011assertions across748normal rendered/sidebar frames: actual output10:9/body98 born tick657 before producer UID158 scan completes, snapshot0/awaits1; natural contact selects the real output after10probes, original type46 attaches without invented history, first class/root at658 samegeneration/snapshot1, fixed-source60fuse and native cleanup complete. Uses real current weapon identity and original constructor/launch words as a contact-contract witness, not a claim SA1 offers enemy68. First underinitialized-fuse test is excluded from full-pass claim. No production correction/rebuild/installation needed for this review. Logs bin/audit-crash-20261128/factory-newborn-sticky-contact-fixed-fixture.out/.err.

Source review ties225/234 to exact unchanged unloadCargo c2f47ed2 immediate class28 retirement;256 current quicksand and ordinary tank-retirement service getters exactly retain f8c8efce late binding. Target-local sourcePlayableRetirementServices is identical to ad0dc3bc284 fix. preparePlayableTankCargoOperation differs only by added canonical sticky-child validation on class17; its genuine charged17cargo/drop coverage is retained from the installed2083case transmitter slice. Historical notes saying256unfixed are superseded by its latest own fix/user clarification; withdrawn navigation issue remains withdrawn. Source parity JSON retained in native-prototype/bin/crash-audit-cargo-removal-source-review-20261128.json. These are reviewed paths, not a claim every topology family is closed.
