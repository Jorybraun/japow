# JAPOW freeskiing rotations and grabs database

Machine-readable twin: ski-tricks-database.json (import into the game as data/tricks-db.json). Anatomy is checked against the sources listed at the bottom. Physics and scoring numbers are starting defaults for tuning, not measured values.

## Conventions

- **stance**: regular = skiing forward; switch = skiing backward.
- **landing_stance_rule**: Odd multiples of 180 (180, 540, 900, 1260) swap stance between takeoff and landing; even multiples (360, 720, 1080, 1440) keep it. landing_stance assumes a regular takeoff unless takeoff_stance is switch.
- **yaw_deg**: Total rotation about the vertical, in degrees, as in the trick name.
- **pitch_axis_deg**: Approximate forward/back tilt of the body at the apex. Positive = head toward the uphill side (backward lean on a forward takeoff); negative = head toward the downhill side (forward lean).
- **roll_axis_deg**: Approximate sideways tilt of the body at the apex, degrees.
- **inversions**: Number of distinct full inversions (feet over head).
- **spin_direction**: leftside/rightside and natural/unnatural are runtime choices, not stored per trick.
- **axis_angles_note**: Axis angles are approximate modelling values for animation and detection, based on the described lean direction; they are not measured.
- **hand_values**: same_side, cross_hand, both, lead, trailing, none (plus left/right if mirrored explicitly). Grabs are defined relative to side and can be mirrored.
- **grab_zone_note**: Japan uses under_boot_inside_edge; Screamin' Seamen uses none because it is a leg position.

## Axis families

| Family | Pitch tilt | Roll tilt | Flip direction | Fully inverted | Setup |
|---|---|---|---|---|---|
| flat_spin | 0 | 0 | none | False | Upright spin around the head-to-feet axis. Body stays vertical; only yaw changes. |
| cork | 45 | 15 | backward | False | Off-axis spin set by leaning BACKWARD at takeoff and dropping the leading shoulder, like a normal spin with the leading shoulder dropped. Gets off axis but is not fully inverted. |
| double_cork | 50 | 20 | backward | True | Two distinct off-axis inversions in one air, cork-family axis (set backward). |
| triple_cork | 50 | 20 | backward | True | Three distinct off-axis inversions in one air, cork-family axis. |
| bio | -40 | 15 | forward | False | Corked FORWARD: set leaning forward so the head points downhill. Not fully inverted; inversion usually comes only after the second spin. The forward-cork counterpart of the cork. |
| misty | -60 | 20 | forward | True | Off-axis rotation set FORWARD and fully inverted: a front flip combined with spin. Inverted from the first spin (unlike a bio). |
| rodeo | 70 | 35 | backward | True | Off-axis BACKFLIP with spin, set backwards (uphill for a regular takeoff). Fully inverted. Similar to a flatspin but more flippy. |
| flatspin | 20 | 85 | backward | False | Body goes sideways/horizontal and rotates around the hip-to-hip axis; head drops toward horizontal and the skis sweep over the top. Set by punching down-forward. Stays near horizontal rather than fully inverted like a rodeo. |
| underflip | 80 | 10 | backward | True | Backflip combined with a 180 spin (about 90 spin off the lip, a sideways/back inversion, then the remaining spin), landing switch. Skier can see forward through the first part. |

## Disputed points and notes

- Flatspin vs rodeo: sources disagree on inversion. Ski.com says the flatspin skier is completely horizontal; Newschoolers posters say a flatspin is close to a rodeo but never inverted; Cork Bible calls flatspin an off-axis backflip that is fully inverted and says rodeo is similar but more sideways. JAPOW uses: flatspin = sideways/horizontal, not fully inverted; rodeo = backward-set and fully inverted.
- Cork Bible describes rodeo as initiated by leaning to the side and not as flippy; Ski.com and Newschoolers describe rodeo as a backflip with spin thrown backwards. JAPOW uses the backward-set, inverted definition.
- Cork Bible's underflip (rotates 180 into a frontflip, landing switch, basically a backflip with a 180 spin) and Ski.com's underflip (90 spin off the lip, Lincoln loop up the hill, another 90 spin) describe the same landing-switch inverted trick.
- Blunt vs tail: some skiers separate them by crossed/uncrossed skis, others by grabbing the very end of the tail. JAPOW treats blunt as grabbing the very end of the tail.
- Single corks are normally not fully inverted; a cork that goes upside down is sometimes called a d-spin.
- Screamin' Seamen is a crossed-leg air position, not a hand grab.

## Reference photos

Real reference photos are in `references/tricks/grabs/` and `references/tricks/rotations/` (paths relative to the repo root; links below assume this file is at `docs/tricks-database.md`). Each photo was matched by the source page's caption, alt text or section heading and checked visually. `—` means no verified photo was found, so none was attached. Degree variants within a family (cork, double cork, misty, rodeo, flatspin, underflip) share one representative photo because a still cannot show the exact degree count. Sources for each photo are in `reference_image_source` in the JSON.

## Reference videos

Each grab and rotation has `reference_video_url`, `reference_video_title` and `reference_video_note` in the JSON, and a `video` column in the tables below. Every URL was checked live with YouTube oEmbed on 19 Dec 2026. Timestamps come from each video's YouTube chapters, its description grab list, or spoken mentions in its auto-captions (approximate to a few seconds); the link label shows the start time. `—` means no verified clip was found.

| id | video | title | note |
|---|---|---|---|
| safety | [0:12](https://www.youtube.com/watch?v=0pGgOg6PHYs&t=12) | How To Safety & Mute Grab On Skis | Ski Addiction | Starts at the 'Safety Grab' chapter (0:12). Trampoline demo of the same-side safety grab. |
| mute | [1:01](https://www.youtube.com/watch?v=0pGgOg6PHYs&t=61) | How To Safety & Mute Grab On Skis | Ski Addiction | Starts at the 'Mute Grab' chapter (1:01). Trampoline demo of the cross-hand mute. |
| high_mute | — | — | No verified YouTube clip found in this pass. |
| japan | [5:14](https://www.youtube.com/watch?v=wWgCIEpE0Ug&t=314) | How to Do the First 5 Grabs in Skiing | Stomp It Tutorials | Starts at the 'How to japan grab on skis' chapter (5:14) on snow. |
| tail | [6:23](https://www.youtube.com/watch?v=wWgCIEpE0Ug&t=383) | How to Do the First 5 Grabs in Skiing | Stomp It Tutorials | Starts at the 'How to tail grab on skis' chapter (6:23) on snow. |
| lead_tail | [1:23](https://www.youtube.com/watch?v=UQCnygRU01c&t=83) | Attempting Every Ski Grab in One Day | ABMskier | Starts at the 'LEAD TAIL' chapter (1:23); each grab is done in a bio 720 so leading vs trailing reads clearly. Also explained in Stomp It -VtqTcFjBfY from 8:45. |
| nose | [3:12](https://www.youtube.com/watch?v=65P4FN9pP_Q&t=192) | All SKI GRABS in 8 minutes | Peak Force. | 'Nose grab' segment starts about 3:12 per the auto-captions. Narrated explainer with examples. |
| blunt | [3:17](https://www.youtube.com/watch?v=f3xF7Msx4qw&t=197) | Advanced Ski Grabs Made Easy | Ski Addiction | Starts at the 'Tail and creative grabs' chapter (3:17); tail vs blunt (capped) shown from about 3:20, blunt demo about 3:52 (captions). |
| nose_blunt | [2:22](https://www.youtube.com/watch?v=UQCnygRU01c&t=142) | Attempting Every Ski Grab in One Day | ABMskier | Starts at the chapter labelled 'TURE NOSE' (2:22, typo for 'true nose' in ABM's grab list). |
| truck_driver | [7:30](https://www.youtube.com/watch?v=wWgCIEpE0Ug&t=450) | How to Do the First 5 Grabs in Skiing | Stomp It Tutorials | Starts at the 'How to truck driver on skis' chapter (7:30). |
| octograb | [1:30](https://www.youtube.com/watch?v=0zoWPZ3fBlM&t=90) | How To Tony & Octo Grab On Skis | Ski Addiction | Octo grab explained from about 1:30 (captions: start with a Tony, then grab the other tail). Trampoline. |
| critical | [2:40](https://www.youtube.com/watch?v=-KjVFYtCOn8&t=160) | How to do The First 10 Grabs in Skiing | John Davison | 'The sixth grab ... is going to be critical' at about 2:40 (captions); chapter 'Truck Driver and Critical' starts 1:46. |
| cuban | [0:40](https://www.youtube.com/watch?v=FwUQnOILWE4&t=40) | How To Stale, Cuban & Christ Grab On Skis | Ski Addiction | Stale into Cuban (capped stale) explained from about 0:40 (captions). |
| bow_and_arrow | [0:40](https://www.youtube.com/watch?v=FVZoGFB7aVM&t=40) | How To Truck Driver, Bow & Arrow and Seatbelt Grab On Skis | Ski Addiction | Bow and arrow broken down from a tweaked double safety from about 0:40 (captions). |
| stale | [0:24](https://www.youtube.com/watch?v=FwUQnOILWE4&t=24) | How To Stale, Cuban & Christ Grab On Skis | Ski Addiction | Stale defined and demoed from about 0:24 (captions). |
| seatbelt | [5:20](https://www.youtube.com/watch?v=UQCnygRU01c&t=320) | Attempting Every Ski Grab in One Day | ABMskier | Starts at the 'SEATBELT' chapter (5:20), done in a bio 720. |
| screamin_seamen | [video](https://www.youtube.com/watch?v=yw_Uoa4ksO8) | How To Screamin' & Grab Variations On Skis | Ski Addiction | Whole tutorial on the Screamin' Seamen crossed-ski position and its grab variations. |
| rocket_air | [0:40](https://www.youtube.com/watch?v=f3xF7Msx4qw&t=40) | Advanced Ski Grabs Made Easy | Ski Addiction | Rocket air (grabbing both tips) explained from about 0:40 (captions), after the truck driver. |
| crossed_safety | — | — | No verified YouTube clip found in this pass. |
| double_safety | [0:16](https://www.youtube.com/watch?v=FVZoGFB7aVM&t=16) | How To Truck Driver, Bow & Arrow and Seatbelt Grab On Skis | Ski Addiction | Double safety shown from about 0:16 (captions) as the warm-up before truck driver. |
| tail_to_safety | [7:55](https://www.youtube.com/watch?v=Qg3UjMkC7Yw&t=475) | How to Flair on Skis and More | Ski Tips & Calling Tricks | Stomp It Tutorials | Starts at the chapter 'How to 540 Tail grab to safety grab' (7:55): a tail grab switched to a safety in the air. |
| christ_air | [0:56](https://www.youtube.com/watch?v=FwUQnOILWE4&t=56) | How To Stale, Cuban & Christ Grab On Skis | Ski Addiction | Christ air (both tails) explained from about 0:56 (captions). |
| japical | [3:00](https://www.youtube.com/watch?v=UQCnygRU01c&t=180) | Attempting Every Ski Grab in One Day | ABMskier | Starts at the 'DOUBLE JAPAN' chapter (3:00), done in a bio 720. |
| flat_180 | [video](https://www.youtube.com/watch?v=bazzKY9QiRI) | How To 180 On Skis | Ski Addiction | Full 180 tutorial: takeoff, rotation, spotting, switch landing. |
| flat_360 | [2:56](https://www.youtube.com/watch?v=HGquG0cQA5E&t=176) | First 5 Jump Tricks to Learn on Skis | John Davison | Starts at the 'How to 360' chapter (2:56). |
| flat_540 | [5:30](https://www.youtube.com/watch?v=hQdXUw0_hkM&t=330) | How To 540 & 720 On Skis | Ski Addiction | Starts at the 'Executing 540s' chapter (5:30). |
| flat_720 | [6:21](https://www.youtube.com/watch?v=hQdXUw0_hkM&t=381) | How To 540 & 720 On Skis | Ski Addiction | Starts at the 'Executing 720s' chapter (6:21). |
| flat_900 | [4:26](https://www.youtube.com/watch?v=WJpwutIphVc&t=266) | Ski Spins Explained: 180° to 1080° | Peak Force. | Starts at the '900° — Two and a half turns' chapter (4:26); explainer with real footage and overhead animation. |
| flat_1080 | [5:25](https://www.youtube.com/watch?v=WJpwutIphVc&t=325) | Ski Spins Explained: 180° to 1080° | Peak Force. | Starts at the '1080° — Three full turns' chapter (5:25); explainer with real footage and overhead animation. |
| flat_1260 | — | — | No verified YouTube clip found in this pass. |
| flat_1440 | — | — | No verified YouTube clip found in this pass. |
| cork_540 | [video](https://www.youtube.com/watch?v=kMIQ7T-FVyM) | How to Cork 540 on Skis | Pro In-depth Trick Tip Ski Tutorial | Trifes | Full cork 540 tutorial (Cork Bible skis) from inrun through landing. |
| cork_720 | [video](https://www.youtube.com/watch?v=QlQXjr3LHtE) | How to Cork 720 on Skis | Stomp It Tutorials | Full cork 720 tutorial, trampoline progression then on-snow. |
| cork_900 | [video](https://www.youtube.com/watch?v=ux6fuODAFCc) | How to CORK 900 on skis with Jesper Tjäder | Freeride.com | Cork 900 trick tip with Jesper Tjäder. |
| cork_1080 | [video](https://www.youtube.com/watch?v=O_SCLkiNzUw) | Cork 1080 on skis | Tom Fjellstad | Short 15 s clip titled 'Cork 1080 on skis'. |
| double_cork_1080 | [video](https://www.youtube.com/watch?v=LfZNaRJG4Nk) | HOW TO ACTUALLY DOUBLE CORK 1080 on Skis | Pro In-depth Tutorial | Trifes | Full double cork 1080 tutorial: inrun, takeoff, rotation, second cork, landing. |
| double_cork_1260 | [video](https://www.youtube.com/watch?v=jf-SEZcBvkU) | How to DOUBLE CORK 1260 on skis with Oscar Wester | Freeride.com | Double cork 1260 trick tip with Oscar Wester. |
| double_cork_1440 | [video](https://www.youtube.com/watch?v=uX_uaHHTu3A) | How To Double Cork 1440 | Dub 14 Tutorial for Freeskiers (Trampoline to Snow) | Bruce Oldham | Double cork 1440 progression from trampoline to snow. |
| switch_double_cork_1080 | [video](https://www.youtube.com/watch?v=xGFwMtnm7NY) | How To Switch Double Cork 1080 on Skis | Jump Trick Tip Tutorial for Park Skiing Progression | Trifes | Switch double cork 1080 tutorial: takeoff, rotation, landing. |
| switch_double_cork_1260 | [video](https://www.youtube.com/watch?v=cMGWRNx1ZUQ) | How To Switch Double Cork 1260 | Sw Dub 12 Tutorial for Freeskiers | Bruce Oldham | Switch double cork 1260 tutorial. |
| triple_cork_1440 | [video](https://www.youtube.com/watch?v=KDgwOuzJtjo) | Bobby Brown Triple Cork 1440 Slow Motion - Red Bull Moments | Red Bull | Slow-motion triple cork 1440 by Bobby Brown. |
| triple_cork_1620 | [video](https://www.youtube.com/watch?v=vozZQ6K2ul8) | Henrik Harlaut Nose Butter Triple Cork 1620 Wins Gold Ski Big Air Winter X Games Aspen 2013 | HarlautJr | Harlaut's nose-butter triple cork 1620, X Games Aspen 2013 big air winning run. |
| bio_540 | [video](https://www.youtube.com/watch?v=UHQYfeymWl4) | How To Bio 540 On Skis | Ski Addiction | Bio 540 tutorial. |
| bio_720 | [video](https://www.youtube.com/watch?v=4_T3g1UsV3w) | How To Rodeo / Bio 720 on Skis the Easiest Way | Pro In-depth Tutorial | Trifes | Title covers rodeo/bio 720; the narration opens with 'we'll be talking about the bio 7' (captions). |
| bio_900 | [video](https://www.youtube.com/watch?v=eJWrEVtXdN4) | Bio 900 | larshainc | Short 10 s clip titled 'Bio 900'. |
| misty_540 | [video](https://www.youtube.com/watch?v=hCwIQiRjXvo) | How To Misty 540 On Skis | Ski Addiction | Misty 540 tutorial. |
| misty_720 | [video](https://www.youtube.com/watch?v=xM2-OGDnIQs) | Misty 720 ski. | sigley12 | Short 13 s clip titled 'Misty 720 ski.' |
| misty_900 | [video](https://www.youtube.com/watch?v=fBhs0A2xUE8) | How To Misty 900 On Skis | Ski Addiction | Misty 900 tutorial. |
| rodeo_540 | [10:21](https://www.youtube.com/watch?v=58QWRqlZLso&t=621) | How to Flatspin and Rodeo on Skis | Stomp It Tutorials | Starts at the 'How to rodeo 540 on ski' chapter (10:21). |
| rodeo_720 | — | — | No verified YouTube clip found in this pass. |
| rodeo_900 | — | — | No verified YouTube clip found in this pass. |
| switch_rodeo_540 | [video](https://www.youtube.com/watch?v=oKbALJh4mxI) | How To Switch Rodeo 540 On Skis | Ski Addiction | Switch rodeo 540 tutorial. |
| flatspin_360 | [video](https://www.youtube.com/watch?v=sGnRUkBalgg) | How To Flatspin 360 On Skis | Ski Addiction | Flatspin 360 tutorial. |
| flatspin_540 | [video](https://www.youtube.com/watch?v=ZjQrEsel5Rk) | HOW TO FLATSPIN 540 on Skis | Pro In-depth Tutorial | Trifes | Flatspin 540 tutorial. |
| flatspin_720 | — | — | No verified YouTube clip found in this pass. |
| underflip_540 | [3:00](https://www.youtube.com/watch?v=1EjjASbo39o&t=180) | Ski Tips & Calling Tricks | Underflips & Flairs | Stomp It Tutorials | Starts at the 'Underflip japan grab' chapter (3:00); underflip described as a side flip plus 180 (captions). |
| underflip_720 | [video](https://www.youtube.com/watch?v=ssCiP_uvxTQ) | underflip 720 | GangstaFrankyBoy | Short 16 s clip titled 'underflip 720'. |
| backflip | [video](https://www.youtube.com/watch?v=EU6JJImhm90) | How To Backflip On Skis | Ski Addiction | Backflip progression: trampoline, diving board, airbag, snow, park jump. |
| laid_out_backflip | [1:04](https://www.youtube.com/watch?v=MyjryWblezs&t=64) | How To Backflips on Skis | 5 Levels to Spice It Up | Stomp It Tutorials | Starts at the 'Laid out backflips' chapter (1:04). |
| double_backflip | [video](https://www.youtube.com/watch?v=R1mbnRncMWo) | How to DOUBLE BACKFLIP on skis with Jesper Tjäder | Freeride.com | Double backflip trick tip with Jesper Tjäder. |
| frontflip | [video](https://www.youtube.com/watch?v=1cuE1oU8Yqo) | How To Frontflip/Tamedog On Skis | Ski Addiction | Frontflip (tamedog) tutorial. |
| superman_frontflip | [video](https://www.youtube.com/watch?v=J_wo32Msnwc) | Superman frontflip ski!! | Markus Moraeus | Short 19 s clip titled 'Superman frontflip ski!!'. |
| lincoln_loop | [video](https://www.youtube.com/watch?v=hnZwt9lbvcM) | How to Do a Lincoln Loop on Skis (Right) | Full Progression | Freeski Playbook | Lincoln loop progression: trampoline, foam pit, airbag, snow. |
| shifty | [1:13](https://www.youtube.com/watch?v=-GQoLkXfG-c&t=73) | Most Important Trick / Skill in Skiing | Stomp It Tutorials | Starts at the 'How to shifty on skis' chapter (1:13). |
| spread_eagle | [1:31](https://www.youtube.com/watch?v=9D_D5h-XzxM&t=91) | OLD SCHOOL SKI TRICKS: Park Dad Vol. 1 | Descent At Best | Starts at the 'Spread Eagle' chapter (1:31). |
| daffy | [3:47](https://www.youtube.com/watch?v=9D_D5h-XzxM&t=227) | OLD SCHOOL SKI TRICKS: Park Dad Vol. 1 | Descent At Best | Starts at the 'Daffy' chapter (3:47). |
| screamin_seamen | [video](https://www.youtube.com/watch?v=yw_Uoa4ksO8) | How To Screamin' & Grab Variations On Skis | Ski Addiction | Tutorial on the Screamin' Seamen crossed-ski position. |
| hand_drag | [video](https://www.youtube.com/watch?v=It93RBp8SIQ) | How to Hand Drag on Skis | Stomp It Tutorials | Hand drag tutorial: style cartwheel, finding a roller, hand drag 360. |
| nose_butter | [video](https://www.youtube.com/watch?v=YC4_bzjIFoE) | The Ultimate Guide to Nose Butters | Ski Addiction | Nose butter guide: types, jump to nose butter, nose press. |
| tail_butter | [video](https://www.youtube.com/watch?v=vBJk0TA4roI) | How to Tail Butter on Skis for Beginners | Stomp It Tutorials | Tail butter tutorial for beginners. |

## 1. Rotations (47)

| id | name | category | yaw | pitch | roll | inv | takeoff | landing | switch takeoff | can land switch | lands switch (listed takeoff) | unnatural x | min air (s) | feature | tuck inertia | spot % | base score | photo | video |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| flat_180 | 180 | flat_spin | 180 | 0 | 0 | 0 | either | switch | True | True | True | 1.15 | 0.69 | wind_lip | 0.54 | 25  | 123 — | [video](https://www.youtube.com/watch?v=bazzKY9QiRI) |
| flat_360 | 360 | flat_spin | 360 | 0 | 0 | 0 | either | regular | True | True | False | 1.15 | 0.83 | wind_lip | 0.53 | 25  | 186 — | [2:56](https://www.youtube.com/watch?v=HGquG0cQA5E&t=176) |
| flat_540 | 540 | flat_spin | 540 | 0 | 0 | 0 | either | switch | True | True | True | 1.15 | 0.97 | wind_lip | 0.52 | 25  | 249 — | [5:30](https://www.youtube.com/watch?v=hQdXUw0_hkM&t=330) |
| flat_720 | 720 | flat_spin | 720 | 0 | 0 | 0 | either | regular | True | True | False | 1.15 | 1.11 | backcountry_booter | 0.51 | 25  | 312 — | [6:21](https://www.youtube.com/watch?v=hQdXUw0_hkM&t=381) |
| flat_900 | 900 | flat_spin | 900 | 0 | 0 | 0 | either | switch | True | True | True | 1.15 | 1.25 | backcountry_booter | 0.5 | 25  | 375 — | [4:26](https://www.youtube.com/watch?v=WJpwutIphVc&t=266) |
| flat_1080 | 1080 | flat_spin | 1080 | 0 | 0 | 0 | either | regular | True | True | False | 1.15 | 1.39 | backcountry_booter | 0.49 | 25  | 438 — | [5:25](https://www.youtube.com/watch?v=WJpwutIphVc&t=325) |
| flat_1260 | 1260 | flat_spin | 1260 | 0 | 0 | 0 | either | switch | True | True | True | 1.15 | 1.53 | cliff_drop | 0.48 | 25  | 501 — | — |
| flat_1440 | 1440 | flat_spin | 1440 | 0 | 0 | 0 | either | regular | True | True | False | 1.15 | 1.67 | cliff_drop | 0.47 | 25  | 564 — | — |
| cork_540 | Cork 540 | cork | 540 | 45 | 15 | 0 | either | switch | True | True | True | 1.15 | 1.12 | pillow | 0.5 | 25  | 312 [cork.jpg](../references/tricks/rotations/cork.jpg) | [video](https://www.youtube.com/watch?v=kMIQ7T-FVyM) |
| cork_720 | Cork 720 | cork | 720 | 45 | 15 | 0 | either | regular | True | True | False | 1.15 | 1.26 | pillow | 0.5 | 25  | 366 [cork.jpg](../references/tricks/rotations/cork.jpg) | [video](https://www.youtube.com/watch?v=QlQXjr3LHtE) |
| cork_900 | Cork 900 | cork | 900 | 45 | 15 | 0 | either | switch | True | True | True | 1.15 | 1.4 | backcountry_booter | 0.5 | 25  | 420 [cork.jpg](../references/tricks/rotations/cork.jpg) | [video](https://www.youtube.com/watch?v=ux6fuODAFCc) |
| cork_1080 | Cork 1080 | cork | 1080 | 45 | 15 | 0 | either | regular | True | True | False | 1.15 | 1.54 | backcountry_booter | 0.5 | 25  | 474 [cork.jpg](../references/tricks/rotations/cork.jpg) | [video](https://www.youtube.com/watch?v=O_SCLkiNzUw) |
| double_cork_1080 | Double Cork 1080 | double_cork | 1080 | 50 | 20 | 2 | either | regular | True | True | False | 1.15 | 2.24 | cliff_drop | 0.45 | 30  | 834 [double_cork.jpg](../references/tricks/rotations/double_cork.jpg) | [video](https://www.youtube.com/watch?v=LfZNaRJG4Nk) |
| double_cork_1260 | Double Cork 1260 | double_cork | 1260 | 50 | 20 | 2 | either | switch | True | True | True | 1.15 | 2.38 | cliff_drop | 0.45 | 30  | 888 [double_cork.jpg](../references/tricks/rotations/double_cork.jpg) | [video](https://www.youtube.com/watch?v=jf-SEZcBvkU) |
| double_cork_1440 | Double Cork 1440 | double_cork | 1440 | 50 | 20 | 2 | either | regular | True | True | False | 1.15 | 2.52 | cliff_drop | 0.45 | 30  | 942 [double_cork.jpg](../references/tricks/rotations/double_cork.jpg) | [video](https://www.youtube.com/watch?v=uX_uaHHTu3A) |
| switch_double_cork_1080 | Switch Double Cork 1080 | double_cork | 1080 | 50 | 20 | 2 | switch | switch | True | True | True | 1.15 | 2.24 | cliff_drop | 0.45 | 30  | 834 [double_cork.jpg](../references/tricks/rotations/double_cork.jpg) | [video](https://www.youtube.com/watch?v=xGFwMtnm7NY) |
| switch_double_cork_1260 | Switch Double Cork 1260 | double_cork | 1260 | 50 | 20 | 2 | switch | regular | True | True | False | 1.15 | 2.38 | cliff_drop | 0.45 | 30  | 888 [double_cork.jpg](../references/tricks/rotations/double_cork.jpg) | [video](https://www.youtube.com/watch?v=cMGWRNx1ZUQ) |
| triple_cork_1440 | Triple Cork 1440 | triple_cork | 1440 | 50 | 20 | 3 | either | regular | True | True | False | 1.15 | 2.87 | cliff_drop | 0.4 | 30  | 1122 — | [video](https://www.youtube.com/watch?v=KDgwOuzJtjo) |
| triple_cork_1620 | Triple Cork 1620 | triple_cork | 1620 | 50 | 20 | 3 | either | switch | True | True | True | 1.15 | 3.01 | cliff_drop | 0.4 | 30  | 1176 — | [video](https://www.youtube.com/watch?v=vozZQ6K2ul8) |
| bio_540 | Bio 540 | bio | 540 | -40 | 15 | 0 | either | switch | True | True | True | 1.15 | 1.12 | pillow | 0.5 | 25  | 312 — | [video](https://www.youtube.com/watch?v=UHQYfeymWl4) |
| bio_720 | Bio 720 | bio | 720 | -40 | 15 | 0 | either | regular | True | True | False | 1.15 | 1.26 | pillow | 0.5 | 25  | 366 — | [video](https://www.youtube.com/watch?v=4_T3g1UsV3w) |
| bio_900 | Bio 900 | bio | 900 | -40 | 15 | 0 | either | switch | True | True | True | 1.15 | 1.4 | backcountry_booter | 0.5 | 25  | 420 — | [video](https://www.youtube.com/watch?v=eJWrEVtXdN4) |
| misty_540 | Misty 540 | misty | 540 | -60 | 20 | 1 | either | switch | True | True | True | 1.15 | 1.47 | pillow | 0.48 | 30  | 492 [misty.jpg](../references/tricks/rotations/misty.jpg) | [video](https://www.youtube.com/watch?v=hCwIQiRjXvo) |
| misty_720 | Misty 720 | misty | 720 | -60 | 20 | 1 | either | regular | True | True | False | 1.15 | 1.61 | pillow | 0.48 | 30  | 546 [misty.jpg](../references/tricks/rotations/misty.jpg) | [video](https://www.youtube.com/watch?v=xM2-OGDnIQs) |
| misty_900 | Misty 900 | misty | 900 | -60 | 20 | 1 | either | switch | True | True | True | 1.15 | 1.75 | backcountry_booter | 0.48 | 30  | 600 [misty.jpg](../references/tricks/rotations/misty.jpg) | [video](https://www.youtube.com/watch?v=fBhs0A2xUE8) |
| rodeo_540 | Rodeo 540 | rodeo | 540 | 70 | 35 | 1 | either | switch | True | True | True | 1.15 | 1.47 | pillow | 0.48 | 30  | 492 [rodeo.jpg](../references/tricks/rotations/rodeo.jpg) | [10:21](https://www.youtube.com/watch?v=58QWRqlZLso&t=621) |
| rodeo_720 | Rodeo 720 | rodeo | 720 | 70 | 35 | 1 | either | regular | True | True | False | 1.15 | 1.61 | pillow | 0.48 | 30  | 546 [rodeo.jpg](../references/tricks/rotations/rodeo.jpg) | — |
| rodeo_900 | Rodeo 900 | rodeo | 900 | 70 | 35 | 1 | either | switch | True | True | True | 1.15 | 1.75 | backcountry_booter | 0.48 | 30  | 600 [rodeo.jpg](../references/tricks/rotations/rodeo.jpg) | — |
| switch_rodeo_540 | Switch Rodeo 540 | rodeo | 540 | 70 | 35 | 1 | switch | regular | True | True | False | 1.15 | 1.47 | pillow | 0.48 | 30  | 492 [rodeo.jpg](../references/tricks/rotations/rodeo.jpg) | [video](https://www.youtube.com/watch?v=oKbALJh4mxI) |
| flatspin_360 | Flatspin 360 | flatspin | 360 | 20 | 85 | 0 | either | regular | True | True | False | 1.15 | 0.98 | pillow | 0.6 | 25  | 258 [flatspin.jpg](../references/tricks/rotations/flatspin.jpg) | [video](https://www.youtube.com/watch?v=sGnRUkBalgg) |
| flatspin_540 | Flatspin 540 | flatspin | 540 | 20 | 85 | 0 | either | switch | True | True | True | 1.15 | 1.12 | pillow | 0.6 | 25  | 312 [flatspin.jpg](../references/tricks/rotations/flatspin.jpg) | [video](https://www.youtube.com/watch?v=ZjQrEsel5Rk) |
| flatspin_720 | Flatspin 720 | flatspin | 720 | 20 | 85 | 0 | either | regular | True | True | False | 1.15 | 1.26 | backcountry_booter | 0.6 | 25  | 366 [flatspin.jpg](../references/tricks/rotations/flatspin.jpg) | — |
| underflip_540 | Underflip 540 | underflip | 540 | 80 | 10 | 1 | either | switch | True | True | True | 1.15 | 1.47 | backcountry_booter | 0.55 | 30  | 492 [underflip.jpg](../references/tricks/rotations/underflip.jpg) | [3:00](https://www.youtube.com/watch?v=1EjjASbo39o&t=180) |
| underflip_720 | Underflip 720 | underflip | 720 | 80 | 10 | 1 | either | regular | True | True | False | 1.15 | 1.61 | backcountry_booter | 0.55 | 30  | 546 [underflip.jpg](../references/tricks/rotations/underflip.jpg) | [video](https://www.youtube.com/watch?v=ssCiP_uvxTQ) |
| backflip | Backflip | pure_flip | 0 | 90 | 0 | 1 | either | regular | True | True | False | 1.0 | 1.1 | cliff_drop | 0.5 | 30  | 300 [backflip.jpg](../references/tricks/rotations/backflip.jpg) | [video](https://www.youtube.com/watch?v=EU6JJImhm90) |
| laid_out_backflip | Laid-out Backflip | pure_flip | 0 | 90 | 0 | 1 | either | regular | True | True | False | 1.0 | 1.4 | cliff_drop | 0.85 | 30  | 420 — | [1:04](https://www.youtube.com/watch?v=MyjryWblezs&t=64) |
| double_backflip | Double Backflip | pure_flip | 0 | 90 | 0 | 2 | either | regular | True | True | False | 1.0 | 1.9 | cliff_drop | 0.4 | 30  | 650 — | [video](https://www.youtube.com/watch?v=R1mbnRncMWo) |
| frontflip | Frontflip | pure_flip | 0 | -90 | 0 | 1 | either | regular | True | True | False | 1.0 | 1.1 | cliff_drop | 0.5 | 30  | 320 [frontflip.jpg](../references/tricks/rotations/frontflip.jpg) | [video](https://www.youtube.com/watch?v=1cuE1oU8Yqo) |
| superman_frontflip | Superman Frontflip | pure_flip | 0 | -90 | 0 | 1 | either | regular | True | True | False | 1.0 | 1.5 | cliff_drop | 0.8 | 30  | 480 [superman_frontflip.jpg](../references/tricks/rotations/superman_frontflip.jpg) | [video](https://www.youtube.com/watch?v=J_wo32Msnwc) |
| lincoln_loop | Lincoln Loop | pure_flip | 0 | 0 | 90 | 1 | either | regular | True | True | False | 1.0 | 1.1 | cliff_drop | 0.55 | 30  | 340 — | [video](https://www.youtube.com/watch?v=hnZwt9lbvcM) |
| shifty | Shifty | butter_or_style | 0 | 0 | 0 | 0 | either | regular | True | True | False | 1.0 | 0.5 | roller | 1.0 | 20  | 60 [shifty.jpg](../references/tricks/rotations/shifty.jpg) | [1:13](https://www.youtube.com/watch?v=-GQoLkXfG-c&t=73) |
| spread_eagle | Spread Eagle | butter_or_style | 0 | 0 | 0 | 0 | either | regular | True | True | False | 1.0 | 0.6 | roller | 1.0 | 20  | 70 [spread_eagle.jpg](../references/tricks/rotations/spread_eagle.jpg) | [1:31](https://www.youtube.com/watch?v=9D_D5h-XzxM&t=91) |
| daffy | Daffy | butter_or_style | 0 | 0 | 0 | 0 | either | regular | True | True | False | 1.0 | 0.6 | roller | 1.0 | 20  | 70 — | [3:47](https://www.youtube.com/watch?v=9D_D5h-XzxM&t=227) |
| screamin_seamen | Screamin' Seamen | butter_or_style | 0 | 0 | 0 | 0 | either | regular | True | True | False | 1.0 | 0.8 | roller | 1.0 | 20  | 110 [screamin_seamen.jpg](../references/tricks/grabs/screamin_seamen.jpg) | [video](https://www.youtube.com/watch?v=yw_Uoa4ksO8) |
| hand_drag | Hand Drag | butter_or_style | 0 | 0 | 0 | 0 | either | regular | True | True | False | 1.0 | 0.4 | pillow | 1.0 | 20  | 50 [hand_drag.jpg](../references/tricks/rotations/hand_drag.jpg) | [video](https://www.youtube.com/watch?v=It93RBp8SIQ) |
| nose_butter | Nose Butter | butter_or_style | 0 | 0 | 0 | 0 | either | regular | True | True | False | 1.0 | 0.0 | roller | 1.0 | 0  | 40 [nose_butter.jpg](../references/tricks/rotations/nose_butter.jpg) | [video](https://www.youtube.com/watch?v=YC4_bzjIFoE) |
| tail_butter | Tail Butter | butter_or_style | 0 | 0 | 0 | 0 | either | regular | True | True | False | 1.0 | 0.0 | roller | 1.0 | 0  | 40 — | [video](https://www.youtube.com/watch?v=vBJk0TA4roI) |

### Rotation details

- **180** (flat_180): Upright spin around the head-to-feet axis. Body stays vertical; only yaw changes. Common slam: Under-rotated: lands sideways or backseat and tomahawks down the fall line. Film appeal: Half spin, lands switch. Clean style hit between pillow lines; reads well in a slow-motion follow cam.
- **360** (flat_360): Upright spin around the head-to-feet axis. Body stays vertical; only yaw changes. Common slam: Under-rotated: lands sideways or backseat and tomahawks down the fall line. Film appeal: One full spin. The bread-and-butter pow spin off a wind lip.
- **540** (flat_540): Upright spin around the head-to-feet axis. Body stays vertical; only yaw changes. Common slam: Under-rotated: lands sideways or backseat and tomahawks down the fall line. Film appeal: One and a half spins, lands switch. Switch landings look committed in deep snow.
- **720** (flat_720): Upright spin around the head-to-feet axis. Body stays vertical; only yaw changes. Common slam: Under-rotated: lands sideways or backseat and tomahawks down the fall line. Film appeal: Two full spins. Classic big-air pow shot.
- **900** (flat_900): Upright spin around the head-to-feet axis. Body stays vertical; only yaw changes. Common slam: Under-rotated: lands sideways or backseat and tomahawks down the fall line. Film appeal: Two and a half spins, lands switch.
- **1080** (flat_1080): Upright spin around the head-to-feet axis. Body stays vertical; only yaw changes. Common slam: Over-rotated nose dive, or under-rotated backseat slam with skis washing out in powder. Film appeal: Three full spins. Big rotation on a cliff or booter, strong film moment.
- **1260** (flat_1260): Upright spin around the head-to-feet axis. Body stays vertical; only yaw changes. Common slam: Over-rotated nose dive, or under-rotated backseat slam with skis washing out in powder. Film appeal: Three and a half spins, lands switch.
- **1440** (flat_1440): Upright spin around the head-to-feet axis. Body stays vertical; only yaw changes. Common slam: Over-rotated nose dive, or under-rotated backseat slam with skis washing out in powder. Film appeal: Four full spins. Contest-level rotation; rare and huge in the backcountry.
- **Cork 540** (cork_540): Off-axis spin set by leaning BACKWARD at takeoff and dropping the leading shoulder, like a normal spin with the leading shoulder dropped. Gets off axis but is not fully inverted. Common slam: Under-rotated cork lands backseat and washes out; too much inversion turns it into a d-spin and the landing gets blind. Film appeal: Laid-back corked style suits slow powder turns and pillow hits.
- **Cork 720** (cork_720): Off-axis spin set by leaning BACKWARD at takeoff and dropping the leading shoulder, like a normal spin with the leading shoulder dropped. Gets off axis but is not fully inverted. Common slam: Under-rotated cork lands backseat and washes out; too much inversion turns it into a d-spin and the landing gets blind. Film appeal: Laid-back corked style suits slow powder turns and pillow hits.
- **Cork 900** (cork_900): Off-axis spin set by leaning BACKWARD at takeoff and dropping the leading shoulder, like a normal spin with the leading shoulder dropped. Gets off axis but is not fully inverted. Common slam: Under-rotated cork lands backseat and washes out; too much inversion turns it into a d-spin and the landing gets blind. Film appeal: Laid-back corked style suits slow powder turns and pillow hits.
- **Cork 1080** (cork_1080): Off-axis spin set by leaning BACKWARD at takeoff and dropping the leading shoulder, like a normal spin with the leading shoulder dropped. Gets off axis but is not fully inverted. Common slam: Under-rotated cork lands backseat and washes out; too much inversion turns it into a d-spin and the landing gets blind. Film appeal: Laid-back corked style suits slow powder turns and pillow hits.
- **Double Cork 1080** (double_cork_1080): Two distinct off-axis inversions in one air, cork-family axis (set backward). Common slam: Loses the second inversion or over-rotates: backseat tomahawk or face-plant into powder. Film appeal: Two inversions over a big cliff or booter is a headline ski-film shot.
- **Double Cork 1260** (double_cork_1260): Two distinct off-axis inversions in one air, cork-family axis (set backward). Common slam: Loses the second inversion or over-rotates: backseat tomahawk or face-plant into powder. Film appeal: Two inversions over a big cliff or booter is a headline ski-film shot.
- **Double Cork 1440** (double_cork_1440): Two distinct off-axis inversions in one air, cork-family axis (set backward). Common slam: Loses the second inversion or over-rotates: backseat tomahawk or face-plant into powder. Film appeal: Two inversions over a big cliff or booter is a headline ski-film shot.
- **Switch Double Cork 1080** (switch_double_cork_1080): Two distinct off-axis inversions in one air, cork-family axis (set backward). Common slam: Loses the second inversion or over-rotates: backseat tomahawk or face-plant into powder. Film appeal: Two inversions over a big cliff or booter is a headline ski-film shot. Switch takeoff adds difficulty.
- **Switch Double Cork 1260** (switch_double_cork_1260): Two distinct off-axis inversions in one air, cork-family axis (set backward). Common slam: Loses the second inversion or over-rotates: backseat tomahawk or face-plant into powder. Film appeal: Two inversions over a big cliff or booter is a headline ski-film shot. Switch takeoff adds difficulty.
- **Triple Cork 1440** (triple_cork_1440): Three distinct off-axis inversions in one air, cork-family axis. Common slam: Comes out of the third inversion late: blind landing, backseat slam. Film appeal: Huge, rare rotation; a segment closer.
- **Triple Cork 1620** (triple_cork_1620): Three distinct off-axis inversions in one air, cork-family axis. Common slam: Comes out of the third inversion late: blind landing, backseat slam. Film appeal: Huge, rare rotation; a segment closer.
- **Bio 540** (bio_540): Corked FORWARD: set leaning forward so the head points downhill. Not fully inverted; inversion usually comes only after the second spin. The forward-cork counterpart of the cork. Common slam: Forward lean too deep: nose dive on landing. Film appeal: Unusual forward-corked axis; stands out because few skiers throw bios.
- **Bio 720** (bio_720): Corked FORWARD: set leaning forward so the head points downhill. Not fully inverted; inversion usually comes only after the second spin. The forward-cork counterpart of the cork. Common slam: Forward lean too deep: nose dive on landing. Film appeal: Unusual forward-corked axis; stands out because few skiers throw bios.
- **Bio 900** (bio_900): Corked FORWARD: set leaning forward so the head points downhill. Not fully inverted; inversion usually comes only after the second spin. The forward-cork counterpart of the cork. Common slam: Forward lean too deep: nose dive on landing. Film appeal: Unusual forward-corked axis; stands out because few skiers throw bios.
- **Misty 540** (misty_540): Off-axis rotation set FORWARD and fully inverted: a front flip combined with spin. Inverted from the first spin (unlike a bio). Common slam: Under-rotated misty lands on the back/shoulders; over-rotation goes over the tips. Film appeal: Forward flip with spin looks wild off pillows and cliffs.
- **Misty 720** (misty_720): Off-axis rotation set FORWARD and fully inverted: a front flip combined with spin. Inverted from the first spin (unlike a bio). Common slam: Under-rotated misty lands on the back/shoulders; over-rotation goes over the tips. Film appeal: Forward flip with spin looks wild off pillows and cliffs.
- **Misty 900** (misty_900): Off-axis rotation set FORWARD and fully inverted: a front flip combined with spin. Inverted from the first spin (unlike a bio). Common slam: Under-rotated misty lands on the back/shoulders; over-rotation goes over the tips. Film appeal: Forward flip with spin looks wild off pillows and cliffs.
- **Rodeo 540** (rodeo_540): Off-axis BACKFLIP with spin, set backwards (uphill for a regular takeoff). Fully inverted. Similar to a flatspin but more flippy. Common slam: Under-rotated rodeo lands backseat with skis uphill; over-rotation lands seated facing downhill. Film appeal: Backflip-plus-spin reads clearly on camera; Japan grab is a classic pairing.
- **Rodeo 720** (rodeo_720): Off-axis BACKFLIP with spin, set backwards (uphill for a regular takeoff). Fully inverted. Similar to a flatspin but more flippy. Common slam: Under-rotated rodeo lands backseat with skis uphill; over-rotation lands seated facing downhill. Film appeal: Backflip-plus-spin reads clearly on camera; Japan grab is a classic pairing.
- **Rodeo 900** (rodeo_900): Off-axis BACKFLIP with spin, set backwards (uphill for a regular takeoff). Fully inverted. Similar to a flatspin but more flippy. Common slam: Under-rotated rodeo lands backseat with skis uphill; over-rotation lands seated facing downhill. Film appeal: Backflip-plus-spin reads clearly on camera; Japan grab is a classic pairing.
- **Switch Rodeo 540** (switch_rodeo_540): Off-axis BACKFLIP with spin, set backwards (uphill for a regular takeoff). Fully inverted. Similar to a flatspin but more flippy. Common slam: Under-rotated rodeo lands backseat with skis uphill; over-rotation lands seated facing downhill. Film appeal: Backflip-plus-spin reads clearly on camera; Japan grab is a classic pairing. A switch rodeo is still set backwards relative to the body, so from switch it is set downhill.
- **Flatspin 360** (flatspin_360): Body goes sideways/horizontal and rotates around the hip-to-hip axis; head drops toward horizontal and the skis sweep over the top. Set by punching down-forward. Stays near horizontal rather than fully inverted like a rodeo. Common slam: Axis tips too far and becomes a rodeo, or under-rotation lands sideways. Film appeal: Horizontal body with skis sweeping overhead makes a striking silhouette against birch trees.
- **Flatspin 540** (flatspin_540): Body goes sideways/horizontal and rotates around the hip-to-hip axis; head drops toward horizontal and the skis sweep over the top. Set by punching down-forward. Stays near horizontal rather than fully inverted like a rodeo. Common slam: Axis tips too far and becomes a rodeo, or under-rotation lands sideways. Film appeal: Horizontal body with skis sweeping overhead makes a striking silhouette against birch trees.
- **Flatspin 720** (flatspin_720): Body goes sideways/horizontal and rotates around the hip-to-hip axis; head drops toward horizontal and the skis sweep over the top. Set by punching down-forward. Stays near horizontal rather than fully inverted like a rodeo. Common slam: Axis tips too far and becomes a rodeo, or under-rotation lands sideways. Film appeal: Horizontal body with skis sweeping overhead makes a striking silhouette against birch trees.
- **Underflip 540** (underflip_540): Backflip combined with a 180 spin (about 90 spin off the lip, a sideways/back inversion, then the remaining spin), landing switch. Skier can see forward through the first part. Common slam: Under-rotated: lands on the back with skis uphill. Watch head clearance off the lip. Film appeal: Old-school inverted flip that lands switch; stylish in a retro edit. Usually just called 'underflip' because it is almost always a 540.
- **Underflip 720** (underflip_720): Backflip combined with a 180 spin (about 90 spin off the lip, a sideways/back inversion, then the remaining spin), landing switch. Skier can see forward through the first part. Common slam: Under-rotated: lands on the back with skis uphill. Watch head clearance off the lip. Film appeal: Old-school inverted flip that lands switch; stylish in a retro edit.
- **Backflip** (backflip): Backward somersault directly over the head, no spin. Common slam: Under-rotated lands on the back; over-rotated lands backseat over the tails. Film appeal: Classic cliff-drop shot; backflip off a pillow is a staple of backcountry films.
- **Laid-out Backflip** (laid_out_backflip): Backflip in the layout position, body extended straight. Common slam: Slow rotation because the body stays extended; under-rotation lands flat on the back. Film appeal: Body stretched straight (layout) looks huge and floaty in slow motion.
- **Double Backflip** (double_backflip): Two backward somersaults. Common slam: Second flip not completed: lands on head/back. Film appeal: Massive cliff huck; rare in powder.
- **Frontflip** (frontflip): Forward somersault directly over the head. Common slam: Blind landing; under-rotation lands on the face/chest, over-rotation goes backseat. Film appeal: Forward rotation over a pillow or cliff.
- **Superman Frontflip** (superman_frontflip): Frontflip where the forward, arms-outstretched extension at the start is held as long as possible, then tucked to finish. Common slam: Held extension too long: flip not finished, lands face first. Film appeal: Arms stretched forward and body extended like flying, held as long as the jump allows before tucking.
- **Lincoln Loop** (lincoln_loop): Single sideways inversion with no spin: a cartwheel / barrel roll over the head. Common slam: Falls on the side if the cartwheel is incomplete. Film appeal: Sideways cartwheel silhouette, very photogenic against snow.
- **Shifty** (shifty): Air with hips and skis swivelled about 90 degrees to the side and knees bent, then returned to the start position before landing. Common slam: Low risk; landing while still shifted looks sketchy. Film appeal: Old-school style air; hips swivelled about 90 degrees with knees bent, then back.
- **Spread Eagle** (spread_eagle): Legs split apart to the sides, arms extended, upper body upright, tips and tails even. Common slam: Low risk. Film appeal: Retro freestyle look that suits the analog 8mm/16mm film style.
- **Daffy** (daffy): Scissor position: one ski forward pointing up, the other back pointing down. Common slam: Low risk; landing mid-split is awkward. Film appeal: Retro freestyle style; old-school film feel.
- **Screamin' Seamen** (screamin_seamen): Start in a daffy with legs straight, cross the legs so each ski is on the opposite side, then kick another daffy to uncross before landing. Common slam: Legs tangle when uncrossing: crash on landing. Film appeal: Playful old-school trick.
- **Hand Drag** (hand_drag): Touch the snow or a feature with the hand as a style element (e.g. hand drag 360). Common slam: Hand catches and pulls the skier off balance. Film appeal: Hand dragging through powder off a knuckle or pillow looks stylish and loose.
- **Nose Butter** (nose_butter): Ground trick: shift weight forward so the noses press down and tails lift, often used to start a spin. Can lead into a spin or drop. Common slam: Too much forward pressure: nose dives into powder. Film appeal: Pressing the tips and spinning on a roller or pillow is a signature freestyle-in-powder move.
- **Tail Butter** (tail_butter): Ground trick: shift weight back so the tails press down and tips lift, often combined with a spin (butter). Common slam: Too much back pressure: sits back and loses speed in powder. Film appeal: Tail press on a pillow looks smooth and controlled.

## 2. Grabs (23)

| id | name | hand | target ski | grab zone | reach path | ski geometry | tuck | diff | style x | verification | photo | video |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| safety | Safety | same_side | same_side | under_boot_outside_edge | outside, down beside the boot | parallel | 0.9 | 1 | 1.0 | verified | [safety.png](../references/tricks/grabs/safety.png) | [0:12](https://www.youtube.com/watch?v=0pGgOg6PHYs&t=12) |
| mute | Mute | cross_hand | opposite_side | in_front_of_binding | around the outside of the knees (not between the legs) | crossed_x | 0.85 | 2 | 1.15 | verified | [mute.jpg](../references/tricks/grabs/mute.jpg) | [1:01](https://www.youtube.com/watch?v=0pGgOg6PHYs&t=61) |
| high_mute | High Mute (Nose Mute) | cross_hand | opposite_side | in_front_of_binding | around the outside of the knees, hand slid forward toward the tip | crossed_x | 0.9 | 3 | 1.25 | verified (as 'nose mute') | — | — |
| japan | Japan (Japan Air) | cross_hand | opposite_side | under_boot_inside_edge | behind/under the same-side knee, reaching back | tweaked_lateral | 0.8 | 2 | 1.2 | verified | [japan.png](../references/tricks/grabs/japan.png) | [5:14](https://www.youtube.com/watch?v=wWgCIEpE0Ug&t=314) |
| tail | Tail | same_side | same_side | tail | behind the body to the tail | tails_pulled_high | 0.9 | 2 | 1.15 | verified | [tail.jpg](../references/tricks/grabs/tail.jpg) | [6:23](https://www.youtube.com/watch?v=wWgCIEpE0Ug&t=383) |
| lead_tail | Lead Tail (Leading Tail) | lead | same_side | tail | behind the body with the arm leading the spin | tails_pulled_high | 0.9 | 4 | 1.35 | verified | — | [1:23](https://www.youtube.com/watch?v=UQCnygRU01c&t=83) |
| nose | Nose | same_side | same_side | tip | in front, bending forward toward the tips | parallel | 1.0 | 2 | 1.1 | verified | [nose.jpg](../references/tricks/grabs/nose.jpg) | [3:12](https://www.youtube.com/watch?v=65P4FN9pP_Q&t=192) |
| blunt | Blunt (True Tail) | same_side | same_side | tail | behind the body to the very end of the tail | tails_pulled_high | 0.9 | 3 | 1.3 | verified; crossed-vs-uncrossed naming disputed | [blunt.jpg](../references/tricks/grabs/blunt.jpg) | [3:17](https://www.youtube.com/watch?v=f3xF7Msx4qw&t=197) |
| nose_blunt | Nose Blunt (True Nose) | same_side | same_side | tip | in front to the very end of the tip | parallel | 1.0 | 3 | 1.3 | partially verified (Quizlet lists 'True Nose'; 'nose blunt' naming not confirmed by a second source) | — | [2:22](https://www.youtube.com/watch?v=UQCnygRU01c&t=142) |
| truck_driver | Truck Driver | both | both | in_front_of_binding | both hands outside, in front of the toe pieces | parallel | 1.05 | 3 | 1.3 | verified | [truck_driver.jpg](../references/tricks/grabs/truck_driver.jpg) | [7:30](https://www.youtube.com/watch?v=wWgCIEpE0Ug&t=450) |
| octograb | Octograb | both | both | tip | one hand forward toward a tip, the other back toward a tail, skis crossed | crossed_x | 0.9 | 5 | 1.5 | verified as front-of-one + tail-of-other; edge details vary | [octograb.png](../references/tricks/grabs/octograb.png) | [1:30](https://www.youtube.com/watch?v=0zoWPZ3fBlM&t=90) |
| critical | Critical | cross_hand | opposite_side | inside_edge | across the body to the inside edge in front of the binding | parallel | 0.9 | 2 | 1.15 | verified | [critical.jpg](../references/tricks/grabs/critical.jpg) | [2:40](https://www.youtube.com/watch?v=-KjVFYtCOn8&t=160) |
| cuban | Cuban | cross_hand | opposite_side | tail | behind, reaching past own ski to the very end of the opposite ski's tail | parallel | 0.95 | 4 | 1.4 | verified | [cuban.jpg](../references/tricks/grabs/cuban.jpg) | [0:40](https://www.youtube.com/watch?v=FwUQnOILWE4&t=40) |
| bow_and_arrow | Bow & Arrow | both | both | in_front_of_binding | both hands outside on own skis; one leg pulled in, the other extended | tweaked_lateral | 1.0 | 5 | 1.5 | verified | [bow_and_arrow.jpg](../references/tricks/grabs/bow_and_arrow.jpg) | [0:40](https://www.youtube.com/watch?v=FVZoGFB7aVM&t=40) |
| stale | Stale (Stalefish) | cross_hand | opposite_side | tail | behind, reaching past own ski to the back of the opposite ski | parallel | 0.95 | 4 | 1.35 | verified | [stale.jpg](../references/tricks/grabs/stale.jpg) | [0:24](https://www.youtube.com/watch?v=FwUQnOILWE4&t=24) |
| seatbelt | Seatbelt | cross_hand | opposite_side | behind_binding | around and over the other leg | tweaked_lateral | 0.85 | 5 | 1.45 | verified | [seatbelt.jpg](../references/tricks/grabs/seatbelt.jpg) | [5:20](https://www.youtube.com/watch?v=UQCnygRU01c&t=320) |
| screamin_seamen | Screamin' Seamen (crossed-ski position) | none | both | none | no hand grab; legs cross | crossed_x | 1.0 | 3 | 1.2 | verified as a position, not a grab | [screamin_seamen.jpg](../references/tricks/grabs/screamin_seamen.jpg) | [video](https://www.youtube.com/watch?v=yw_Uoa4ksO8) |
| rocket_air | Rocket Air (Double Nose) | both | both | tip | both hands forward to the tips | parallel | 1.1 | 3 | 1.35 | partially verified ('double nose' verified; 'rocket air' as its name from Quizlet only) | [rocket_air.png](../references/tricks/grabs/rocket_air.png) | [0:40](https://www.youtube.com/watch?v=f3xF7Msx4qw&t=40) |
| crossed_safety | Crossed Safety (Phil grab) | same_side | same_side | under_boot_outside_edge | outside, beside the boot, with skis crossed | crossed_x | 0.85 | 2 | 1.1 | partially verified (single source) | — | — |
| double_safety | Double Safety | both | both | under_boot_outside_edge | both hands outside beside the boots | parallel | 0.75 | 2 | 1.2 | verified | [double_safety.jpg](../references/tricks/grabs/double_safety.jpg) | [0:16](https://www.youtube.com/watch?v=FVZoGFB7aVM&t=16) |
| tail_to_safety | Tail-to-Safety (combo) | both | both | tail | one hand back to the tail, the other beside the boot | parallel | 0.85 | 4 | 1.4 | composed from verified tail + safety; combo name not source-verified | — | [7:55](https://www.youtube.com/watch?v=Qg3UjMkC7Yw&t=475) |
| christ_air | Christ Air (Double Tail) | both | both | tail | both hands behind to the tails | tails_pulled_high | 1.0 | 4 | 1.45 | verified | [christ_air.jpg](../references/tricks/grabs/christ_air.jpg) | [0:56](https://www.youtube.com/watch?v=FwUQnOILWE4&t=56) |
| japical | Japical (Double Japan / Double Critical) | both | opposite_side | inside_edge | Japan hand behind, second hand across to the inside edge | tweaked_lateral | 0.8 | 4 | 1.45 | verified | [japical.png](../references/tricks/grabs/japical.png) | [3:00](https://www.youtube.com/watch?v=UQCnygRU01c&t=180) |

### Grab details

- **Safety** (safety): Same-side hand grabs the outside edge of the same ski under the boot/binding (right hand on right ski). Skis uncrossed. Silhouette: Knees tucked to chest, skis parallel and slightly on their side; compact, tidy shape. Best paired with: 180, 360, backflip, lincoln_loop. Sources: https://www.redbull.com/us-en/how-to-safety-grab-on-skis, https://www.nbcolympics.com/news/freestyle-skiing-101-glossary, https://backcountryaccess.com/en-mx/blog/p/backcountry-ski-tricks-101-stylish-freestyle-grabs, https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/
- **Mute** (mute): Opposite hand grabs the opposite ski's outside edge just in front of the binding (right hand on left ski), skis crossed, grabbing the ski on top of the cross. Silhouette: Skis crossed in an X, the grabbed ski on top pulled toward the body; the classic tweaked crossed-up look. Best paired with: cork_720, double_cork_1080, 360. Sources: https://www.redbull.com/us-en/how-to-safety-grab-on-skis, https://skiaddiction.com/blogs/training-education/how-to-safety-mute-grab, https://www.skimag.com/adventure/mute-grab/, https://www.nbcolympics.com/news/freestyle-skiing-101-glossary, https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip
- **High Mute (Nose Mute)** (high_mute): A mute where the hand slides forward toward the tip of the opposite ski (called nose mute). Silhouette: Like a mute but the hand is far up the ski toward the tip, making the cross longer and more stretched. Best paired with: cork_720, 720, double_cork_1080. Sources: https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip
- **Japan (Japan Air)** (japan): Hand reaches under the same-side thigh/behind the leg and grabs the opposite ski under the boot on the inside edge (e.g. right hand under right knee to the left ski). Silhouette: One leg often stretched forward, the other tucked behind; body curled, grab hidden behind the leg. Slows rotation, good for big airs. Best paired with: pillow drop, flatspin_540, rodeo_540, switch 1080. Sources: https://backcountryaccess.com/en-mx/blog/p/backcountry-ski-tricks-101-stylish-freestyle-grabs, https://www.nbcolympics.com/news/freestyle-skiing-101-glossary, https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip, https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/, https://stompitcamps.com/blogs/corks-and-flips/how-to-flatspin-and-rodeo-on-skis
- **Tail** (tail): Same-side hand grabs the tail of the same ski, within a few inches of the end. Crossed or uncrossed both count as a tail grab. Silhouette: Tails pulled up toward the hand behind the skier; whether the grabbed ski is over or under is personal style. Best paired with: 360, switch_540, backflip. Sources: https://www.redbull.com/us-en/how-to-safety-grab-on-skis, https://www.nbcolympics.com/news/freestyle-skiing-101-glossary, https://skiaddiction.com/blogs/training-education/how-to-stale-cuban-christ-grab, https://backcountryaccess.com/en-mx/blog/p/backcountry-ski-tricks-101-stylish-freestyle-grabs, https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip
- **Lead Tail (Leading Tail)** (lead_tail): A tail grab done with the leading hand (the arm leading the spin) instead of the usual trailing hand. Leading grabs are harder because the lead arm sets the spin and grabs. Silhouette: Tail grab done with the leading arm, which also sets the spin; cross pulled toward the spin direction. Best paired with: 720, cork_720, 1080. Sources: https://skiaddiction.com/blogs/training-education/leading-vs-trailing-grabs-in-360s, https://www.newschoolers.com/threads/grab-guide-with-pics.349988/
- **Nose** (nose): Same-side hand grabs the tip/front of the same ski, legs kept straight. Silhouette: Legs straight, skier bent forward reaching to the tips, like picking something up off the floor. Best paired with: straight air, 360, shifty. Sources: https://backcountryaccess.com/en-mx/blog/p/backcountry-ski-tricks-101-stylish-freestyle-grabs, https://www.redbull.com/us-en/how-to-safety-grab-on-skis
- **Blunt (True Tail)** (blunt): Same-side hand grabs the very end of the tail. Also called true tail or capped tail. Whether blunt must be uncrossed is disputed among skiers; here crossing does not change the name. Silhouette: Hand capped on the very end of the tail; precise and stylish. Best paired with: cork_720, 540, switch_540. Sources: https://backcountryaccess.com/en-mx/blog/p/backcountry-ski-tricks-101-stylish-freestyle-grabs, https://skiaddiction.com/blogs/training-education/how-to-stale-cuban-christ-grab, https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/, https://www.newschoolers.com/threads/grab-guide-with-pics.349988/
- **Nose Blunt (True Nose)** (nose_blunt): Same-side hand grabs the very end of the tip on the outside edge. Nose-side counterpart of the blunt. Silhouette: Hand capped on the very end of the tip, legs straight, bent forward. Best paired with: straight air, 360. Sources: https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/
- **Truck Driver** (truck_driver): Both hands grab the outside edge of their own ski in front of the toe piece, arms outstretched, legs straightened forward. Comes from the double safety. Silhouette: Both hands on own skis in front of the bindings with legs pushed forward and arms outstretched, like holding a steering wheel. Best paired with: flips, off-axis tricks, flatspin_540. Sources: https://skiaddiction.com/blogs/training-education/how-to-truck-driver-bow-arrow-and-seatbelt-grab, https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/, https://stompitcamps.com/blogs/jumping/how-to-do-the-first-5-grabs-in-skiing
- **Octograb** (octograb): Two-handed combo with skis crossed: grabs the front of one ski and the tail of the other at the same time (described as reversed tail + hook). Exact edge details vary between sources. Silhouette: Skis crossed, body twisted between a front grab and a tail grab; unusual and technical. Best paired with: cork_720, 720, rodeo_540. Sources: https://www.nbcolympics.com/news/freestyle-skiing-101-glossary, https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip, https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/, https://fr.wikipedia.org/wiki/Octograb
- **Critical** (critical): Opposite hand reaches across and grabs the inside edge of the opposite ski in front of the toe piece (right hand to inside of left ski). Silhouette: Hand across to the inside of the opposite ski; some skiers stretch the grabbed leg. Best paired with: 360, 540, cork_540. Sources: https://backcountryaccess.com/en-mx/blog/p/backcountry-ski-tricks-101-stylish-freestyle-grabs, https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip, https://www.ski.com/blog/x-games-dictionary-freeskiing-tricks-explained, https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/
- **Cuban** (cuban): A stale where the hand caps/blunts the very end of the opposite ski's tail. Usually uncrossed. Silhouette: Hand wrapped behind to the far tail, capped on its very end. Best paired with: 360, 540, cork_540. Sources: https://skiaddiction.com/blogs/training-education/how-to-stale-cuban-christ-grab, https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/
- **Bow & Arrow** (bow_and_arrow): From the truck driver/double safety: both hands on the outside of their own skis, one leg tweaked out and pulled in, the other straight. Hips open opposite the upper body. Silhouette: One leg drawn to the chest, the other straight out, like drawing a bow. Best paired with: flatspin_540, rodeo_540, straight air. Sources: https://skiaddiction.com/blogs/training-education/how-to-truck-driver-bow-arrow-and-seatbelt-grab, https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip, https://backcountryaccess.com/en-mx/blog/p/backcountry-ski-tricks-101-stylish-freestyle-grabs
- **Stale (Stalefish)** (stale): Hand reaches past its own ski and grabs the tail area of the opposite ski behind (e.g. left hand past the left ski to the back of the right ski). Easiest uncrossed. Silhouette: Legs turned sideways, hand reaching behind to the far ski's tail. Best paired with: 360, 540, cork_720. Sources: https://skiaddiction.com/blogs/training-education/how-to-stale-cuban-christ-grab, https://backcountryaccess.com/en-mx/blog/p/backcountry-ski-tricks-101-stylish-freestyle-grabs
- **Seatbelt** (seatbelt): From a leading Japan position, the opposite hand reaches around and over the other leg and grabs the inner edge just behind the boot. Silhouette: Arm wrapped over the leg like a seatbelt strap; awkward-looking but stylish. Best paired with: off-axis tricks, cork_720. Sources: https://skiaddiction.com/blogs/training-education/how-to-truck-driver-bow-arrow-and-seatbelt-grab
- **Screamin' Seamen (crossed-ski position)** (screamin_seamen): Not a hand grab: a crossed-leg air. Start in a daffy, cross the legs onto opposite sides, then daffy again to uncross before landing. Included because it was requested in the grab list. Silhouette: Legs crossed so each ski is on the opposite side. Best paired with: straight air, small pillow. Sources: https://www.ski.com/blog/x-games-dictionary-freeskiing-tricks-explained, https://www.nbcolympics.com/news/freestyle-skiing-101-glossary, https://www.newschoolers.com/threads/grab-guide-with-pics.349988/
- **Rocket Air (Double Nose)** (rocket_air): Both hands grab their own ski tips (double nose). The name 'rocket' for the double nose comes from one source only. Silhouette: Both legs straight, both hands on the tips, body stretched forward. Best paired with: straight air, switch_540, 720. Sources: https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/, https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip
- **Crossed Safety (Phil grab)** (crossed_safety): A safety grab with the skis crossed; one source calls a crossed safety a Phil grab. Silhouette: Safety hand position with the skis crossed instead of parallel. Best paired with: 360, cork_540. Sources: https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/
- **Double Safety** (double_safety): Both hands do a safety grab on their own ski. Base position for truck driver, bow & arrow and seatbelt. Silhouette: Tight ball: both hands holding own skis near the boots, knees up. Best paired with: backflip, frontflip. Sources: https://skiaddiction.com/blogs/training-education/how-to-truck-driver-bow-arrow-and-seatbelt-grab
- **Tail-to-Safety (combo)** (tail_to_safety): Double-grab combo: one hand holds a tail grab, the other a safety grab. Requested combo; no single source defines this exact pairing, so the anatomy is composed from the verified tail and safety grabs. Silhouette: Asymmetric two-handed grab: one tail, one safety. Best paired with: 360, 540. Sources: https://www.nbcolympics.com/news/freestyle-skiing-101-glossary, https://www.redbull.com/us-en/how-to-safety-grab-on-skis
- **Christ Air (Double Tail)** (christ_air): Both hands grab both tails at the same time. Silhouette: Both tails pulled up behind, back slightly arched, arms spread. Best paired with: straight air, backflip. Sources: https://skiaddiction.com/blogs/training-education/how-to-stale-cuban-christ-grab
- **Japical (Double Japan / Double Critical)** (japical): Double Japan: with the Japan grab held, the other hand grabs the inside edge of the same (grabbed) ski. Silhouette: Japan grab plus the other hand on the inside of the same ski. Best paired with: switch_720, japan-friendly spins. Sources: https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip, https://www.newschoolers.com/threads/grab-guide-with-pics.349988/

## 3. Modifiers and scoring rules

~~~json
{
  "stance_multipliers": {
    "switch_takeoff": 1.2,
    "switch_landing": 1.15,
    "switch_takeoff_and_switch_landing": 1.35,
    "unnatural_spin_direction": 1.15,
    "notes": "Switch = skiing backward. Unnatural = spinning opposite the skier's preferred direction. Judges reward variety of directions (NBC)."
  },
  "leading_grab": {
    "leading_grab_multiplier": 1.15,
    "notes": "Leading = grab with the arm leading the spin; trailing grabs keep the base name."
  },
  "tweak_and_shifty": {
    "tweak_bonus_max": 0.25,
    "shifty_bonus": 0.15,
    "notes": "Tweaking = pulling the skis/grab out to the side or behind after locking the grab; more tweak and a longer stall = more style."
  },
  "grab_hold_duration_curve": {
    "description": "Multiplier on grab style by hold time as a fraction of airtime.",
    "points": [
      {
        "hold_fraction_of_airtime": 0.0,
        "multiplier": 0.0,
        "label": "no grab"
      },
      {
        "hold_fraction_of_airtime": 0.05,
        "multiplier": 0.3,
        "label": "tap / tickled grab (momentary or under two fingers)"
      },
      {
        "hold_fraction_of_airtime": 0.2,
        "multiplier": 0.8,
        "label": "short grab"
      },
      {
        "hold_fraction_of_airtime": 0.4,
        "multiplier": 1.0,
        "label": "solid grab"
      },
      {
        "hold_fraction_of_airtime": 0.6,
        "multiplier": 1.15,
        "label": "bone-out hold"
      },
      {
        "hold_fraction_of_airtime": 0.8,
        "multiplier": 1.1,
        "label": "held too long: late release risks a sketchy landing"
      }
    ],
    "late_release_penalty": 0.85,
    "notes": "A proper grab has at least two fingers wrapped around the ski (Red Bull, Ski Addiction)."
  },
  "stomp_quality_tiers": [
    {
      "id": "bolts",
      "label": "Bolts",
      "multiplier": 1.3,
      "description": "Landed perfectly aligned with the fall line, balanced, rode away with speed and a powder rooster tail."
    },
    {
      "id": "clean",
      "label": "Clean",
      "multiplier": 1.0,
      "description": "Landed in control with a small correction."
    },
    {
      "id": "sketchy_backseat",
      "label": "Sketchy / backseat",
      "multiplier": 0.6,
      "description": "Landed leaning back or slightly off axis, wobbled but rode away."
    },
    {
      "id": "hand_drag_recovery",
      "label": "Hand drag recovery",
      "multiplier": 0.5,
      "description": "Touched a hand down to save it and recovered."
    },
    {
      "id": "tomahawk",
      "label": "Tomahawk",
      "multiplier": 0.0,
      "description": "Crash with end-over-end tumbling; no trick score."
    }
  ],
  "rotation_accuracy": {
    "perfect_within_deg": 20,
    "sketchy_within_deg": 45,
    "slam_beyond_deg": 60,
    "notes": "Difference between achieved and target yaw at touchdown."
  },
  "anti_spam_decay": {
    "description": "Repeating the same rotation or grab in a segment earns less each time, to stop farming one easy trick (anti-degenerate-play rule).",
    "repeat_decay_per_repeat": 0.7,
    "min_multiplier": 0.2,
    "reset": "Decay for a trick recovers by one step each time a different rotation or grab is landed in between.",
    "variety_bonus_per_unique_rotation": 0.05,
    "variety_bonus_per_unique_grab": 0.05,
    "variety_bonus_cap": 0.5,
    "same_feature_repeat_decay": 0.85
  },
  "score_formula": "segment_trick_score = base_style_score * grab_style_multiplier * hold_curve * tweak_bonus_factor * stance_multipliers * unnatural * stomp_multiplier * anti_spam_multiplier",
  "tuning_note": "Physics/scoring numbers are JAPOW starting defaults for the F5 debug menu, not measured values."
}
~~~

## Stylish Backcountry & Deep Powder Reference Clips

Style, powder and jump references for JAPOW's feel and look. All checked live with YouTube oEmbed on 19 Dec 2026.

| clip | channel | why it's a reference |
|---|---|---|
| [SAMMY CARLSON \|\| KAMASE](https://www.youtube.com/watch?v=hjaqXq4txBE) | Sammy Carlson | Sammy Carlson linking pillow zones and knife-edge spines in Japan, BC and Alaska; good reference for pillow-to-pillow flow and controlled landings. |
| [Japan's Deepest Powder: Skiing Through Endless Storms](https://www.youtube.com/watch?v=8bV9xAp-V-4) | Teton Gravity Research | Maggie Voisin, Teal Harle and Nick McNutt skiing Japan on the deepest storm days of the season; reference for bottomless blower snow and face shots. |
| [LO & BEHOLD \| Henrik Harlaut](https://www.youtube.com/watch?v=Hn21UDVOk3E) | Monster Energy | Harlaut's self-produced group project; reference for loose, butter-heavy, slow-spin style over technical perfection. |
| [Candide Thovex - A bit of skiing](https://www.youtube.com/watch?v=75uL12ZJTxc) | Candide Thovex | Candide's home-run laps filmed by Aziz Benkrich; reference for playful, effortless line choice and fluid speed through terrain. |
| [Keep Your Tips Up \| Sean Pettit Full Backcountry Part](https://www.youtube.com/watch?v=WDRGBpLrzEA) | Red Bull | Sean Pettit's 2016 backcountry part built on big lines; reference for committing to big natural features and stomping large airs. |
| [Tanner Hall - Exclusive Poor Boyz Productions Edit (2009)](https://www.youtube.com/watch?v=rHf2hfGXSIw) | Poor Boyz Productions | Tanner Hall filmed by Poor Boyz on the RED camera at Snow Park NZ; reference for the classic PBP freeski-film look and big, stylish airs. |
| [THIS IS HOME - A Film By The Faction Collective - Full Movie](https://www.youtube.com/watch?v=E3zFEhrcAvU) | The Faction Collective | Faction Collective crew skiing their home mountains across Europe and the US; reference for big-mountain freeride lines and ski-film camera work. |
| [Eye Trip (2010) - Full Ski Movie](https://www.youtube.com/watch?v=yClSokmYYgk) | Level 1 | Level 1's 2010 film with Tom Wallisch, Phil Casabon, Henrik Harlaut and others; reference for creative freestyle in natural terrain. |

## Sources

- corkbible: https://www.digezz.ch/projekte/cork-bible/dictionary.html
- skicom: https://www.ski.com/blog/x-games-dictionary-freeskiing-tricks-explained
- nbc: https://www.nbcolympics.com/news/freestyle-skiing-101-glossary
- ns_axis: https://www.newschoolers.com/forum/thread/816599/What-s-a-backward-frontflip-ish-off-axis-rotation
- ns_grabs: https://www.newschoolers.com/threads/grab-guide-with-pics.349988/
- redbull_safety: https://www.redbull.com/us-en/how-to-safety-grab-on-skis
- skiadd_td: https://skiaddiction.com/blogs/training-education/how-to-truck-driver-bow-arrow-and-seatbelt-grab
- skiadd_stale: https://skiaddiction.com/blogs/training-education/how-to-stale-cuban-christ-grab
- skiadd_lead: https://skiaddiction.com/blogs/training-education/leading-vs-trailing-grabs-in-360s
- skiadd_mute: https://skiaddiction.com/blogs/training-education/how-to-safety-mute-grab
- friflyt: https://www.friflyt.no/twintip/her-er-grabbene-du-maa-kunne-paa-twintip
- bca: https://backcountryaccess.com/en-mx/blog/p/backcountry-ski-tricks-101-stylish-freestyle-grabs
- quizlet: https://quizlet.com/ca/301145118/freestyle-ski-grabs-and-tricks-flash-cards/
- stompit_flat: https://stompitcamps.com/blogs/corks-and-flips/how-to-flatspin-and-rodeo-on-skis
- stompit_grabs: https://stompitcamps.com/blogs/jumping/how-to-do-the-first-5-grabs-in-skiing
- skiforum_underflip: https://www.skiforum.it/tricks/underflip/
- lincoln: https://rachel.worldpossible.org/mods/en-wikihow-static_2016/content/pages/do-a-lincoln-loop-on-skis.html
- superman: https://pushdalimit.com/tutorial/how-to-superman-frontflip-on-skis/
- skimag_cork: https://www.skimag.com/uncategorized/how-to-corkscrew-720/
- skimag_mute: https://www.skimag.com/adventure/mute-grab/
- octo_fr: https://fr.wikipedia.org/wiki/Octograb
- misty_wiki: https://en.wikipedia.org/wiki/Misty_flip
