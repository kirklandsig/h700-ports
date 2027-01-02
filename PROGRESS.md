# Progress

Dated updates on the work in progress, newest first. Handheld figures are from one RG CubeXX.
The CPU targets 1.5 GHz and can slow down under sustained load. We label PC measurements and fixed tests.
The [games table](README.md#games) lists releases and playable development builds.

## 2027-01-01

### Does Rogue Leader run at 30 fps in every mission now, also over Endor?

Yes. [Version v0.2.0](rogueleader/) holds 30 fps or more in all 16 missions on the RG CubeXX, at the console's full resolution, and 60 where the handheld keeps that up. Endor itself ran at 60 fps nearly all the time. [The table](rogueleader/#how-fast-is-it) has every mission.

The test builds described below reached 25 to 29 fps in that battle at 416×312. What changed since:

- **The picture goes from the game straight to the Mali.** A thread reads the console's drawing commands, another makes the driver's calls. That renderer started from Producdevity's [Starlet](https://github.com/Producdevity/starlet) and stands in for Aurora and Dawn.
- **Small draws are put together.** A large battle has thousands of draws of a few triangles. A thread of its own moves, lights and clips them on the processor, four vertices at a time, and the driver gets them in a few large groups.
- **The driver's thread never waits for the screen.** Another thread shows the finished pictures.
- **The sound chip's work has a thread of its own** and does not look ahead, so no result is ever waited for or thrown away.
- **The download holds nothing of the game.** The first start translates and compiles the game's program on the handheld, from the player's own disc image. Code that the game loads from the disc while it runs is part of that; it used to be interpreted.
- **The pace is even:** 60 pictures a second where that holds, 30 where it does not, and nothing in between.

One bug took until the last evening: the game froze about once in an hour of flight. The console's game fetches parts of its memory only when it touches them. When that happened in the middle of a drawing command, the command was damaged and the graphics side lost its place. The fetch leaves the command alone now, and a command that cannot be read costs one picture at most.

### Does Halo 2 hold 30 fps now?

In its campaign, yes. [Version v1.0.0](https://github.com/kirklandsig/halo-2-anbernic-h700/releases) is the first complete download, for Knulli and for PortMaster. [Its measurements](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md) tell how it got there.

## 2026-12-28

### How does Halo 2 run after the Delta Halo hairpin?

[Delta Halo on the original RG CubeXX](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md#can-halo-2-hold-30-fps-in-the-first-delta-halo-battle) averaged **30.64 fps in busy views of the ruins entrance** in A1527. With 160 or more draws, 61 of 174 frames missed the deadline. The slowest 60 consecutive frames facing the entrance averaged **29.18 fps**, even away from screen captures. Take the sharp left at the top of the climb and walk straight until you can see the entrance and balcony. These results cover the fight after the climb.

[The Metropolis tank fight](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md#does-loading-the-combat-shader-early-keep-halo-2-at-30-fps) averaged **31.00 fps while moving** in the A1658 profiling run. In the hardest 60 firing frames away from screen captures, 58 missed the deadline. The game thread alone used more than 33.33 ms on 47.

### Can the CubeXX hold 30 fps under fire on the Metropolis bridge?

[Halo 2 in the tank fight](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md#does-reusing-more-materials-keep-halo-2-at-30-fps-in-metropolis) averaged **30.39 fps** in A1342. The slowest 60 consecutive firing frames averaged **24.32 fps**, with 58 of those frames over 33.33 ms. These private tests used the original CubeXX with stereo audio. The installed builds are unchanged.

The second material lookup succeeded 4.8% of the time. At similar positions with the same draw counts, mean frame times differed by about 0.05 ms. We kept the existing player build.

### What changed in the Metropolis tank fight on the CubeXX?

[Halo 2 on the bridge](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md#does-refreshing-the-index-buffer-prevent-stalls-in-the-metropolis-tank-fight) averaged **31.92 and 29.75 fps** on two approaches in A1336. The slowest 60 consecutive firing frames averaged **27.44 and 25.66 fps**. The second approach missed 97 deadlines in a row. These were private runs with stereo audio. The installed build is unchanged.

Replacing the index buffer periodically eliminated a repeating series of page faults in one instrumented run. The CubeXX reported 84.41 MiB more available memory at 360 seconds in that comparison and 89.70 MiB more in a second comparison without the timing probes. These are whole-system readings. The longest moving frame in A1336 still took 152.07 ms. At matched positions and draw counts, the share of late frames rose from 25.1% to 30.1%.

### Where do the Halo 2 boarding and landing tests drop below 30 fps?

The [Cairo Station boarding test](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md#how-does-halo-2-perform-at-the-cairo-station-boarding-door-with-hostile-targets) averaged **29.75 fps** in A1351. The slowest five seconds averaged **23.95 fps** and 95 consecutive frames missed the 30 fps deadline. The controller aimed at enemies in all 232 firing samples. These measurements use a private test build.

[Delta Halo at the first battle](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md#can-halo-2-hold-30-fps-in-the-first-delta-halo-battle) averaged **35.83 fps** across four fights in A1329. With the camera facing the ruins entrance, the game averaged **34.30 fps** with 97 of 441 frames over 33.33 ms. The route climbs from the landing, turns sharply left and continues straight into the courtyard. The 56 frames with at least 160 draw calls in that view averaged 28.40 fps. These were private device tests.

### What slows down Rogue Leader after the first Endor fleet battle?

**R956 averaged 26.19 fps in the first fight and 22.84 fps later in the flight.** All 89 later fleet frames missed the 33.33 ms deadline. This build measured where the game thread spent its time. Sampling adds work, so we use this flight to locate delays and test changes with sampling off.

#### Can sharing draw data or combining collision math speed up Endor?

R1002 let the graphics thread use an existing copy of a draw when the data could no longer change. Its last report counted 655,360 references with 2,304 completed checks, all matching. R1004 tested a separate change. It combined the distance and intersection calculations during collision checks while preserving the order of hits and interrupts. All four runs used the same flight detector and replay.

| Original RG CubeXX | Opening fleet | Late in opening | All fleet | Late in fleet | Slowest 60 fleet frames | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R992 | 27.02 fps | 177 of 220 | 27.02 fps | 177 of 220 | 25.77 fps | 0 / 0 |
| R996 Same program | 27.24 fps | 175 of 221 | 27.15 fps | 185 of 231 | 26.35 fps | 0 / 0 |
| R1002 Shared draws | 26.82 fps | 191 of 220 | 26.87 fps | 199 of 230 | 25.99 fps | 0 / 0 |
| R1004 Combined collision math | 26.89 fps | 179 of 223 | 26.85 fps | 187 of 233 | 25.46 fps | 0 / 0 |

Both experiments stayed close to the two earlier runs. R1002 spent 3.82 ms per frame waiting on the graphics command queue in the opening fight, up from 2.34 and 2.57 ms. R1004 used the combined code for 13.49 million of 14.56 million checks by its last report. Its main thread used 30.82 ms per opening frame, within the 30.72 to 31.09 ms range of the earlier runs.

We also compared the opening by draw count. Across 34 shared groups of ten draws, weighted by the smallest count in each group (91 frames), the four frame times averaged 36.67, 37.12, 36.91 and 37.26 ms in table order. The 30 fps budget is 33.33 ms. We kept both experiments out of the installed build.

#### How fast is the Endor fleet battle on RG CubeXX?

**R1026 averaged 27.02 fps across two stretches of fleet combat.** The full flight averaged 35.13 fps, with no audio gaps or dropped blocks reported. During fleet combat the longest run of frames meeting the 30 fps deadline was just three. These are private test results. The installed build is unchanged.

| RG CubeXX test | Flight fps | Fleet fps | Fleet frames late | Fleet 99th percentile | Longest fleet frame | Most late in a row | Slowest 60 fleet frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1024 Graphics timing enabled | 33.62 | 26.95 | 188 of 226 | 55.00 ms | 66.34 ms | 92 | 26.08 fps |
| R1026 Grouped vertex indices | 35.13 | 27.02 | 267 of 320 | 60.53 ms | 70.03 ms | 37 | 26.22 fps |

R1026 read groups of three indices together when they referred to one vertex array. All 10,367 sampled results matched the original calculation. The opening fleet encounter took 37.11 ms per frame. Two runs of the earlier code took 37.02 and 36.71 ms per frame. Different amounts of later combat make the full flight averages harder to compare.

R1024 recorded graphics calls taking at least 2.5 ms. Its fleet sample covered the opening encounter only. In 176 of 226 fleet frames we saw a slow texture upload during graphics submission. Those calls added up to 800.88 ms, or **3.54 ms per fleet frame**. Other work can overlap these calls, so eliminating them would not necessarily save that much frame time.

The three longest pauses came outside the fleet fight and lasted 166 to 211 ms. We saw a program load report on each of those frames and two audio gaps across the flight. None of the 45 timed graphics functions ran for 2.5 ms or longer during those three submissions. We still need to isolate the work done around each program load.

#### Where does Rogue Leader lose time in the Endor fleet fight?

**Does reusing a graphics pipeline in the same frame help?** R1330 reused 610,251 of 983,040 pipeline references. All 4,423 comparisons with the previous path agreed. The opening encounter averaged 27.56 fps across 221 fleet frames. The shorter second encounter averaged 28.16 fps across 54 frames. R1328 had 170 frames in that second encounter, so the two flights give it very different weights.

Matching the opening fight in groups of 50 draws within 15-frame sections gave a common weight of 160 frames. Mean frame times were 35.62 ms in R1264, 36.27 ms in R1328 and 36.17 ms in R1330. This left the opening encounter above the 33.33 ms budget in all three builds. The normal player remains R854.

**Does the CPU bottleneck change during Endor?** In R1328 the game thread averaged 29.47 ms per fleet frame in the opening encounter and 34.50 ms in the second. The graphics submission call used 22.27 ms and 27.04 ms of CPU time respectively. These threads overlap. The game thread alone exceeded 33.33 ms on 3 of 222 opening fleet frames and 123 of 170 later fleet frames. In the slowest 30 consecutive fleet frames of the second encounter, every frame ran late and the average fell to 24.14 fps.

| R1328 fleet encounter | Fleet frames | Mean fps | Above 33.33 ms | Longest late run | Slowest 30 consecutive frames |
| --- | ---: | ---: | ---: | ---: | ---: |
| Opening | 222 | 27.57 | 187 | 96 | 24.54 fps |
| Second | 170 | 25.23 | 168 | 89 | 24.14 fps |

**How much of the four-core CPU did Endor use?** During one two-second stretch of the second fight, R1328 used about 3.38 cores. The render worker used 97% of a core, the game thread 87%, the graphics command reader 82% and the GX worker 41%. The 47 fleet intervals inside that sample averaged 25.41 fps. Thread times came from the game process at two-second intervals, aligned to the frame log. They exclude work in other processes.

R1328 checked the first two triangles of a strip together. All 3,872 comparisons with the original code agreed. In the opening fight, matching groups of 50 draws within 15-frame sections across R1264, R1326 and R1328 gave a common weight of 156 frames. Mean frame time went from 35.40 ms in R1264 to 36.22 ms in R1328. The share over budget rose from 68.2% to 81.9%. We kept the installed build. The ten audio drops occurred in reports that straddled changes of control.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1330 Reuse graphics pipelines within a frame | 34.27 fps | 27.67 fps | 207 of 275 | 55.34 ms | 57.66 ms | 57 | 0 / 0 | 9 / 1 |
| R1328 Check the first two triangles together | 35.19 fps | 26.50 fps | 355 of 392 | 53.35 ms | 67.80 ms | 96 | 0 / 0 | 8 / 10 |

**Does loading the three position coordinates together help?** In R1326 we changed how the CPU reads positions during vertex processing. In the opening fleet fight, matching 50-draw groups within 15-frame sections gave a common weight of 147 frames across R1264, R1324 and R1326. Mean frame time went from 35.61 ms in R1264 to 35.50 ms in R1326. Using 100-draw groups across the opening gave a weight of 191 and a change from 35.55 to 36.08 ms. The change showed no consistent gain. R1326 included 227 later fleet frames, compared with 29 in R1264. That difference affects the overall averages.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1326 Load three position coordinates together | 34.71 fps | 26.53 fps | 395 of 452 | 56.10 ms | 65.37 ms | 62 | 0 / 0 | 11 / 0 |

**Did reusing shader descriptions help the fleet fight?** In R1324 the renderer reused 711,981 of 1,048,576 descriptions through its last complete count. All 3,434 checks against a fresh calculation agreed. The game still looked up the pipeline, bound textures and updated the data sent to shaders.

The fleet fight averaged 27.67 fps. In the opening, 162 of 222 frames ran late and the slowest consecutive 30 averaged 24.74 fps. Matching by draw count and flight progress gave a common weight of 156 opening frames. R1264 took 35.73 ms per frame and R1324 took 35.69 ms, too close to tell if reusing descriptions helped. The longest frame across the whole flight took 86.82 ms with 7,228 draws, below the 8,000-draw threshold for the fleet sample.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1324 Reuse exact shader descriptions across primitive types | 33.91 fps | 27.67 fps | 187 of 252 | 54.68 ms | 57.77 ms | 86 | 0 / 0 | 13 / 0 |

**Can the graphics worker take larger batches when busy?** R1320 set the next batch to 24 draws if the previous one was still in the queue, or four when the queue had cleared. It averaged 23.27 draws per batch over the first 1,638,400 batches. The fleet sample included 220 frames in the opening and 574 later in the flight, so the overall fleet average is sensitive to which part of the mission the fighter reached.

R1322 combined that rule with a check for a waiting worker. Over 1,507,328 batches it avoided 95.79% of the calls to wake the worker. In the opening fight, R1320 averaged 28.05 fps with 149 of 220 frames late. R1322 averaged 28.10 fps with 159 of 219 late.

Matching the same part of the opening by draw count and progress gave a common weight of 140 frames. R1264 averaged 35.17 ms. R1294 with fewer wakeups took 35.18 ms, R1320 with variable batch sizes took 34.99 ms and R1322 with both changes took 35.75 ms. Combining them gave no improvement. All four used the same starting shader and pipeline caches.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1320 Adjust batch size to queue depth | 33.74 fps | 26.70 fps | 675 of 794 | 52.07 ms | 67.45 ms | 132 | 0 / 0 | 11 / 2 |
| R1322 Limit wakeups with variable batches | 34.84 fps | 27.53 fps | 237 of 297 | 52.88 ms | 65.68 ms | 41 | 0 / 0 | 11 / 0 |

**Does less clipping math help the fleet battle?** In R1316 the renderer could test one boundary once the previous vertices in a strip had ruled out all the others. Its last full report counted 10,485,760 groups with a single remaining boundary. We checked 2,816 against the full calculation. R1318 separately extended the R1312 method to more types of geometry. It found 736,445 additional groups completely outside the view and restarted the full calculation for 49,987 crossings.

Both runs used the same 416 by 312 resolution and starting caches. Matching the opening fight by draw count and progress gave 151 frames of common weight for the first comparison. R1312 averaged 35.02 ms and R1316 took 36.03 ms. In the second comparison, at a common weight of 141, R1312 averaged 34.72 ms and R1318 took 35.74 ms. Neither change improved the opening. All of R1318's fleet frames were in that opening. R1316 also recorded 17 later in the flight.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1316 Check the remaining edge of a triangle strip | 34.95 fps | 27.94 fps | 174 of 238 | 52.03 ms | 64.12 ms | 51 | 0 / 0 | 12 / 0 |
| R1318 Delay division on more types of geometry | 34.93 fps | 27.80 fps | 165 of 221 | 52.68 ms | 71.08 ms | 21 | 0 / 0 | 17 / 0 |

**Does delaying perspective division make the Endor fleet fight faster?** R1312 checked whether the vertices of a strip were all beyond the same edge of the view. We delayed the division and winding calculation until a strip crossed that edge. In the last complete report 7,926,066 strips with 105,885,388 vertices stayed outside. The renderer went back through the full calculation on 134,862 crossings and checked another 7,996 strips that stayed outside.

We repeated the same program and starting caches in R1314. Matching the opening fight across both flights and R1264 by draw count and progress gave 41 groups with a common weight of 166 frames. R1264 averaged 35.38 ms per frame, R1312 took 34.81 ms and the repeat took 36.07 ms. Waiting on the graphics command queue took 2.21, 1.88 and 2.60 ms respectively. The gain in the first flight did not repeat. In the next fight, 86 of 102 fleet frames ran late in R1312 and 58 of 59 ran late in R1314.

**How busy are the cores?** During one 2.05-second sample in R1314, the game used the equivalent of 3.34 cores. The renderer used 91% of one core, the graphics command processor 88%, the game thread 83% and the graphics bridge 43%. The driver and other threads used the rest. We matched 55 complete fleet frames to the sample. They averaged 28.99 fps, with 36 late.

All 69 sound reports entirely under player control across both flights were clear. Reports crossing a change in control recorded 21 gaps and 15 drops in total. Other reports had two gaps and one drop.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1312 Delay perspective division for strips outside the view | 32.90 fps | 27.75 fps | 244 of 331 | 56.25 ms | 73.13 ms | 37 | 0 / 0 | 13 / 8 |
| R1314 Repeat R1312 with the same program and caches | 34.41 fps | 27.24 fps | 223 of 284 | 53.69 ms | 63.92 ms | 53 | 0 / 0 | 10 / 8 |

**Can the renderer skip work on entire groups outside the camera view?** R1310 checked whether all the vertices of an indexed strip fit inside a box beyond the same edge of the view. Through the last complete report, 625,507 strips with 5,619,216 vertices passed that test. Strips that crossed the box went back through the usual checks. The picture stayed at 416 x 312.

We matched the opening fleet fight across R1264, R1302 and R1310 by draw count and position in the fight. At a common weight of 115 frames per flight, R1264 took 35.18 ms per frame, R1302 took 35.82 ms and R1310 took 35.33 ms. The late shares were 66.9%, 68.6% and 68.0%. Only three of the R1310 fleet frames came from later fights, too few for a comparison there.

All 34 sound reports entirely under player control were clear. Reports spanning a change in control recorded eight gaps and six drops. Other reports recorded three gaps and one drop.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1310 Reject strips beyond the same edge of the view | 32.50 fps | 27.64 fps | 170 of 225 | 56.97 ms | 75.23 ms | 37 | 0 / 0 | 11 / 7 |

**How much does resolution affect the Endor fleet?** In R1308 we kept the R1264 executable and switched the internal image from 416 x 312 to 320 x 240. Across three encounters the fleet averaged 28.19 fps. The opening averaged 28.73 fps, followed by 26.73 and 24.63 fps in the smaller samples of 46 and 11 frames. One opening frame took 86.00 ms. The 36 uninterrupted audio reports during control were clear. Reports spanning a change of control recorded eight gaps.

Grouping the opening frames by hundreds of draws gave a common weight of 188. The two runs at 416 x 312 took 35.36 and 36.00 ms per frame. The smaller image took 34.56 ms. In later encounters the advantage disappeared. Matching later frames with at least 6,000 draws gave a common weight of 229 for R1302 and R1308. Those times were 33.93 and 35.71 ms respectively. We kept 416 x 312 for regular play.

**Does removing a little more detail help at Endor?** We raised the cutoff from 8 to 11 pixels only for indexed triangle strips with a fixed matrix, more than four vertices and facing checks enabled. The change excluded orthographic draws, full-screen passes and quads. At the last sample, 73,861 of 106,496 checks qualified. Of the full sample, 3,042 additional groups would be omitted, or 2.86%.

Only the first encounter in R1306 reached 8,000 draws per frame. Its 219 fleet frames averaged 27.83 fps. Matching the opening by hundreds of draws gave a common weight of 189. R1264 took 35.39 ms per frame, R1302 took 36.01 and R1306 took 35.71. The additional cut showed no clear benefit.

The slowest frame under control took 112.21 ms outside the fleet sample. All 35 audio reports during uninterrupted control were clear. Reports spanning a transition recorded ten gaps and two drops. Two more gaps occurred outside player control.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1306 Raise the cutoff for small indexed strips | 34.52 fps | 27.83 fps | 176 of 219 | 49.95 ms | 55.54 ms | 39 | 0 / 0 | 12 / 2 |
| R1308 Run R1264 at 320 x 240 | 34.57 fps | 28.19 fps | 184 of 277 | 50.81 ms | 86.00 ms | 26 | 0 / 0 | 8 / 0 |

**Can the renderer wait to check which way triangles face?** R1304 delayed the check while a strip of triangles fit below the existing detail threshold. If the strip grew larger and still needed the check, the renderer started over. Of the first 23,592,960 strips, 33.01% avoided the check and 11.53% needed that second walk.

The opening fleet fight averaged 27.79 fps. The second fell to 25.59 fps, with 105 of 108 frames late. The third averaged 26.16 fps across just 20 fleet frames. In the opening, grouping frames by hundreds of draws gave a common weight of 189. R1264 took 35.41 ms per frame, R1302 took 36.02 ms and R1304 took 35.88 ms. The change did not beat R1264.

Audio reports during uninterrupted player control showed no gaps or drops. All reports together recorded 11 gaps and eight drops. All eight drops were in a report spanning a transition.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1304 Delay triangle facing checks until a strip exceeds the detail threshold | 34.98 fps | 26.99 fps | 301 of 353 | 50.11 ms | 54.37 ms | 33 | 0 / 0 | 11 / 8 |

**Did grouping adjacent packets fix the queue stall?** R1302 let the graphics worker read neighboring packets together. It still stopped at every completion callback. In the first 65,536 groups it joined 201,288 adjacent packets into longer reads. In the opening fight the wait for the graphics queue fell from 6.82 ms in R1300 to 3.86 ms in R1302. R1264 took 2.15 ms.

We matched the opening by draw count across all three builds, giving a common weight of 183 frames. R1264, R1300 and R1302 averaged 35.42, 38.03 and 36.06 ms per frame. Matching both draw count and progress through the fight left 77 frames of common weight and gave 35.21, 37.03 and 35.82 ms. Grouping recovered much of the lost time. R1264 remains the faster control for the next test.

The three encounters in R1302 averaged 27.71, 28.03 and 26.73 fps. The longest stretch of late frames lasted 2.51 seconds. All 38 audio reports under uninterrupted player control were clean. Twelve gaps and five drops were in reports spanning a control change, with one other gap outside player control.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1302 Read adjacent graphics packets together | 34.64 fps | 27.45 fps | 367 of 458 | 51.45 ms | 65.82 ms | 68 | 0 / 0 | 13 / 5 |

**Does copying less help in the Endor fleet?** R1298 reused the projection and vertex layout across 17,830,474 consecutive draws with the same setup. R1300 tested a separate idea. It read the final packet in a batch directly from an immutable copy of the draw list. That avoided copying 1,580,003,995 of 2,196,676,152 bytes into the graphics queue through the last complete report.

The queue took longer to drain. Matching the opening fight by draw count gave a common weight of 194 frames. R1264, R1298 and R1300 averaged 35.66, 35.88 and 38.23 ms per frame. Time waiting on the graphics queue rose from 2.16 ms in R1264 to 6.86 ms in R1300, while the wait for the bridge fell from 3.40 to 1.37 ms. Matching draw count and progress through the fight gave 35.54, 35.85 and 37.85 ms per frame.

In R1300 the first fight averaged 26.17 fps and the next averaged 25.03 fps. The longest stretch of late frames lasted 3.84 seconds. All 35 sound reports under uninterrupted player control were clean. Eight gaps and three drops occurred in reports that crossed a control change. One other gap occurred outside player control. Neither test changed the installed game.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1298 Reuse projection across equivalent draws | 32.26 fps | 26.74 fps | 339 of 404 | 50.65 ms | 73.44 ms | 49 | 0 / 0 | 13 / 6 |
| R1300 Read the last packet directly | 33.13 fps | 25.87 fps | 288 of 304 | 55.05 ms | 73.01 ms | 99 | 0 / 0 | 9 / 3 |

**Did fewer wakeups speed up Endor?** R1294 skipped 4,496,473 of 4,587,520 calls to wake the graphics worker. Across opening frames matched by draw count with a common weight of 203, the average wait for the graphics bridge fell from 3.28 ms in R1264 to 1.54 ms. The wait for the command queue rose from 2.14 to 3.13 ms. Total frame time held near 35.5 ms. The slowest stretch of 60 consecutive fleet frames averaged 27.27 fps.

**Can we mix the next block of sound early?** In R1296 the audio worker prepared the combined result of every voice in a block. We checked the full list of voices, parameters and sample bytes before using the result. At the last counter update, 18,027 of 60,862 attempts matched. The game checked 267 against the usual mixer and used 17,760. The slowest 60 fleet frames averaged 25.14 fps, with 55 late.

Across those same opening frames, R1264, R1294 and R1296 averaged 35.52, 35.55 and 35.76 ms. Matching by both draw count and position in the fight gave 35.39, 35.40 and 35.79 ms. Neither change fixed the missed deadlines. R1296 also recorded a 91.29 ms frame at 6,119 draws, below the 8,000 draw cutoff for the fleet results. All sound gaps in both flights came in reports spanning a change of control.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1294 Wake the graphics worker when waiting | 32.91 fps | 26.83 fps | 286 of 335 | 47.13 ms | 66.67 ms | 54 | 0 / 0 | 11 / 0 |
| R1296 Check a full mix before using it | 34.49 fps | 27.27 fps | 371 of 459 | 52.39 ms | 69.04 ms | 62 | 0 / 0 | 10 / 0 |

**How long can the mixer work before playback?** R1290 compared 640 bytes of stereo output with the buffer handed to playback. All 2,399 sampled transfers during player control matched the mixer output with two newer command lists already processed. In the fleet fight the shortest gap from mix completion to playback was 6.16 ms and the median was 14.49 ms. The game may use other mixer outputs much earlier. We kept audio synchronous.

**How much can we prepare in advance?** R1292 followed the order of commands and compared input parameters against the previous mixer writeback. In the fleet fight 77 of 119 samples had unchanged voice parameters and no additional updates. In the later battle with at least 6,000 draws, that fell to 129 of 319. The sequence of operations stayed the same, but none of the 2,407 sampled command lists under player control was byte-identical to the immediately preceding one. With a gap of 12 lists, 2,204 matched. Any reuse will need checks of the current parameters, commands and source samples.

R1290 had no second fleet encounter with at least 8,000 draws. In R1292 the opening fleet fight averaged 27.67 fps and the second averaged 25.93 fps. These were different instrumented flights. We got clean audio reports throughout uninterrupted player control on both flights. Both flights recorded 12 gaps in windows crossing a change of control.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1290 Check arrival of stereo samples | 34.72 fps | 28.16 fps | 163 of 223 | 47.18 ms | 65.85 ms | 70 | 0 / 0 | 12 / 0 |
| R1292 Compare the next audio command list | 34.18 fps | 27.29 fps | 213 of 278 | 51.73 ms | 62.36 ms | 43 | 0 / 0 | 12 / 0 |

**Did the stereo worker help on a repeat flight?** R1286 ran the same code as R1282. The opening fleet fight averaged 27.78 fps with 168 of 220 frames late. The next fight averaged 25.45 fps with 81 of 83 late. In a final short stretch all 12 frames ran late. All 35 audio reports within uninterrupted control were clean.

Matching the opening fight by 100 draws across R1264, R1268, R1282 and R1286 gave a common weight of 182 frames per flight. R1264 took 35.42 ms per frame, R1282 took 35.57 ms and R1286 took 35.91 ms. The repeat gives us no reason to switch builds.

**Could audio mixing finish while the game moves on?** R1288 tracked which memory pages the game used after the mixer returned. Reverb touched a page shared with sample buffers in all 1,334 sampled intervals under player control. In the fleet fight the median delay was just 0.14 ms. The game can touch a different part of the same page, so this tells us when a page-wide wait would begin, without proving when the actual samples are needed. Tracking added substantial cost. We excluded that flight from speed comparisons.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1286 Repeat the stereo voice worker | 34.99 fps | 27.00 fps | 261 of 315 | 54.09 ms | 66.90 ms | 52 | 0 / 0 | 12 / 9 |

**Can the audio worker help Rogue Leader hold 30 fps?** In R1282 the stereo worker prepared the data that the mixer writes back to each voice. The game accepted 930,999 results after comparing the inputs and checked another 9,346 against the normal path. Across the opening fight it averaged 28.17 fps. The next fleet fight averaged 25.91 fps over 43 frames, with 42 late.

R1284 tested a separate change to process consecutive reverb samples together. The last complete report covered 30,442,530 samples and 6,521 interruptions. The opening fight averaged 27.81 fps, with 174 of 225 frames late. The next fight averaged 25.12 fps, with 89 of 90 late.

To compare R1284 against R1264 we grouped opening frames by 100 draws across four flights, including R1250 and R1268. At a common weight of 188 frames, R1264 took 35.49 ms per frame and R1284 took 35.98 ms. Grouping by 50 draws and 15 frames of flight reduced the weight to 93 and both took 35.40 ms. We found no reliable speedup. Both audio tests had clean reports during uninterrupted player control. Every reported audio gap or drop came from a window that crossed a change in control.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1282 Prepare voice parameters on the stereo worker | 33.64 fps | 27.78 fps | 195 of 266 | 54.34 ms | 76.40 ms | 49 | 0 / 0 | 13 / 3 |
| R1284 Process reverb samples in contiguous groups | 33.62 fps | 26.98 fps | 263 of 315 | 56.53 ms | 63.80 ms | 61 | 0 / 0 | 10 / 0 |

**Did fetching graphics data earlier help Endor?** R1280 randomly enabled memory hints while the game waited for the graphics worker. Hints used the previous frame's copy ranges. The game still copied current data after the worker finished. We excluded 15 frames where hints crossed a reporting boundary. None were fleet frames.

In 225 opening fleet frames, 108 had hints enabled. Matching by draw count and bytes copied gave 91 frames of common weight per group. The copy averaged 0.88 ms without hints and 0.85 ms with them. Frame time went from 36.25 to 35.86 ms, but the share of late frames went from 72.4% to 74.6%. Across separate runs matched by draw count, R1264, R1268 and R1280 took 35.51, 35.68 and 35.94 ms. The hints did not consistently improve pacing.

The opening fight averaged **27.77 fps**. The slowest continuous 30 frames averaged **25.08 fps**. All 36 audio reports entirely under player control were clear. We recorded nine gaps and ten drops in reports that crossed a control boundary and one gap and ten drops outside controlled play.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1280 Fetch recent graphics data during the wait | 34.87 fps | 27.73 fps | 170 of 231 | 54.87 ms | 58.20 ms | 34 | 0 / 0 | 10 / 20 |

**Could the sound worker finish a mix later?** R1278 watched for reads or writes to the output buffers between the end of a mix and the start of the next one. In 1,331 sampled intervals during controlled play, including 100 in fleet combat, we observed no early access. This covers the instrumented game functions and mapped memory. Hardware and other code can still use those buffers. The test kept audio delivery in its original order.

**Did checking groups of draws speed up Endor?** R1276 checked whether a whole group of prepared draws could use the current vertex arrays. If the bounds did not fit, the game checked the draws individually. The group check covered 12,719,881 draws, about 80% of the draws on this path. All 12,944 comparisons with individual checks agreed.

The opening fight averaged **27.68 fps**, with 169 of 223 frames late. Matching the opening by draw count gave 187 frames of common weight. R1264 and its repeat R1268 took 35.34 and 35.51 ms per frame. R1276 took 35.96 ms. The wait for the graphics worker fell to 1.76 ms, but the wait for the graphics queue rose to 3.20 ms. Matching more closely by both draw count and frame number gave the same conclusion.

Only three later fleet frames qualified. The full flight averaged 34.23 fps, but the slowest continuous 30 frames in the opening fight averaged **24.47 fps**. All ten audio gaps came in reports that crossed the boundary of player control.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1276 Check vertex ranges by draw group | 34.23 fps | 27.61 fps | 172 of 226 | 55.22 ms | 66.50 ms | 35 | 0 / 0 | 10 / 0 |

**Could the game start the entire audio callback early?** In R1274 we tracked memory writes between callbacks and compared them with the inputs read by the next callback. All 1,230 sampled pairs during controlled play used at least one changed byte outside the stack, including all 91 pairs in frames with at least 8,000 draws. Starting from the previous callback's state would have supplied stale inputs every time.

We saw no overlap for new inputs first read by the reverb or mixer stages. The trace covers selected guest code and mapped memory. It cannot rule out dependencies on earlier stages, hardware or other code. It also adds substantial overhead, so we excluded R1274 from the speed comparison.

**Can the audio worker combine more sounds?** R1272 combined up to 16 predicted voices. The game used a larger sum only when removing the extra voices would take fewer buffers than the old mix. Across 64,512 reported lists the game thread combined 247,827 buffers for accepted predictions, down from the 454,220 that groups of four would have required for those same predictions. All 324 checks of the larger sums matched.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1272 Combine up to 16 predicted voices | 34.26 fps | 27.98 fps | 155 of 221 | 56.15 ms | 69.33 ms | 21 | 0 / 0 | 12 / 4 |

Reducing that buffer count by 45% gave no clear speedup. All 221 fleet frames in R1272 were from the opening. The slowest 60 consecutive fleet frames averaged **27.12 fps** with 38 late. Matching the opening by 100 draws across four flights gave a common weight of 200 frames. Frame time averaged 36.93 ms in R1250, 35.55 in R1264, 35.70 in R1268 and 35.73 in R1272. With narrower groups of 50 draws and 15 frames, the common weight fell to 99 and R1264 and R1272 averaged 35.60 and 35.65 ms respectively.

The worker completed all 23,164 texture copies. All 506 cached graphics programs stayed unchanged. The audio reports entirely within controlled flight recorded no gaps or drops.

**Does the opening speed hold up in later fleet combat?** R1268 recorded 222 opening fleet frames and 167 later ones. The opening averaged **28.05 fps** with 161 frames late. Later combat averaged **25.60 fps** with 160 late. The slowest 60 consecutive fleet frames averaged **25.32 fps**, with 59 late.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1268 Combine studio output updates | 35.77 fps | 26.94 fps | 321 of 389 | 53.74 ms | 63.57 ms | 45 | 0 / 0 | 11 / 0 |

We grouped the opening by 100 draws across six runs. At a common weight of 181 frames per run, frame times averaged 36.96 ms in R1250, 35.95 in R1260, 36.22 in R1262, 35.53 in R1264, 36.22 in R1266 and 35.72 in R1268. The change in R1268 never reached its first report at 8,192 uses, so we cannot establish how often it ran. All 22,294 queued texture copies completed. The game used the same 506 graphics programs.

**Can the game run the entire audio callback early?** In R1270 we sampled 2,064 pairs of consecutive callbacks. We kept the 1,190 pairs that fit within a single frame of controlled flight. In every pair the game wrote at least one byte outside the stack region that the next callback read before overwriting it. The values could have stayed identical. A worker would still need to validate those inputs before using an early result.

We found no such overlap in the tracked reverb or mixer inputs, including in the 57 samples from the opening fleet fight and 116 later samples with at least 6,000 draws. Some reads, including those through other memory access functions and the separate audio memory, were outside the trace. This makes those two stages worth investigating. It does not prove they can safely run independently.

The instrumentation itself slowed the game. The 221 fleet frames in R1270 all came from the opening and averaged 23.23 fps. We excluded this diagnostic from the speed comparison. There were no audio gaps or drops in 36 reports entirely within controlled play. The installed build is unchanged.

**What improved in the opening Endor battle?** R1264 combines the two changes from R1260 and R1262. The worker completed all 23,477 queued texture copies. The renderer avoided 90.16% of the candidate depth updates because the next command replaced the value before anything used it.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1264 Combine texture transfers and depth updates | 34.07 fps | 28.15 fps | 182 of 251 | 56.56 ms | 66.89 ms | 24 | 0 / 0 | 7 / 11 |
| R1266 Measure time in the game's audio callback | 33.67 fps | 27.39 fps | 176 of 224 | 54.34 ms | 64.22 ms | 38 | 0 / 0 | 7 / 5 |

In R1264 the opening fight averaged **28.10 fps** across 222 frames. For a fairer comparison we grouped frames from four opening fights by draw count in bands of 100, weighting each group by the smallest number of frames available in that group. Across the equivalent of 195 frames per run, R1250 took 36.97 ms, R1260 took 36.01 ms, R1262 took 36.30 ms and R1264 took **35.58 ms**. The late share fell from 82.1% in R1250 to 73.1% in R1264. Restricting the comparison to bands of 50 draws and 15 frames gave a similar result, 36.98 ms versus 35.48 ms, across a common weight of 105 frames.

Only 29 of R1264's fleet frames and six of R1266's were from later fights. We need more of those to judge whether the gain lasts. The slowest 60 continuous fleet frames averaged **27.23 fps** in R1264 and **26.64 fps** in R1266. Neither reached a steady 30.

The extra timing checks in R1266 have their own cost. In its opening fight, the audio callback used **5.98 ms of game thread time** per frame. Among 443 later frames with at least 6,000 draws, it used **8.98 ms** per frame. These later frames use a lower draw threshold than the fleet table. Both builds kept the same 506 graphics programs and had no audio gaps or drops in reports entirely inside controlled flight.

**Does moving texture copies to the graphics worker help in Endor?** In R1260 the graphics worker processed all 22,943 texture transfers that the game queued for it, in order. The game kept control of all display copies and waited for drawing to finish at the same points as before.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1260 Move eligible texture copies to the graphics worker | 34.35 fps | 26.84 fps | 311 of 368 | 53.28 ms | 66.19 ms | 75 | 0 / 0 | 10 / 11 |
| R1262 Skip depth references replaced before use | 33.73 fps | 27.56 fps | 170 of 224 | 55.83 ms | 64.24 ms | 68 | 0 / 0 | 9 / 3 |

In the opening fight, R1260 averaged **27.71 fps** over 223 frames. We matched R1250 and R1260 by draw count in groups of 100, with a common weight of 197 frames. The average graphics worker wait fell from 3.53 to 2.49 ms. Frame time fell from 36.98 to 36.00 ms and the share of late frames from 82.1% to 75.9%.

Later fights averaged **25.60 fps**. The game thread alone took 33.75 ms per frame, already over budget. Only 31 later frames matched the reference by draw count. Those took 37.75 ms in R1250 and 38.62 ms in R1260. We need more evidence before drawing a conclusion about later fights.

**Does avoiding redundant depth calculations help?** R1262 tested a separate change. When the next complete draw in the command buffer would replace the depth reference before anything could use it, we skipped that reference and checked that the next draw arrived as expected. Of 26,214,400 candidates through the last report, 23,524,051 qualified. At the report boundary we had checked 23,524,050 replacements, with the last one due on the following command.

In the opening encounter, 193 matched frames per run took 36.95 ms on average in R1250 and 36.27 ms in R1262. Time waiting for the graphics command queue fell from 3.26 to 2.20 ms. All 224 fleet frames in R1262 came from the opening fight. This flight tells us little about later battles. The installed build is unchanged.

**Where does the game wait in Endor?** In R1256 the opening fleet encounter ran at **26.94 fps**. Across 227 frames, the game spent 1.85 ms per frame waiting for drawing to finish and another 1.93 ms waiting at texture copies. The graphics worker used 2.65 ms of CPU time during those waits.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1256 Time the graphics worker during each wait | 34.83 fps | 26.90 fps | 200 of 239 | 59.12 ms | 60.54 ms | 77 | 0 / 0 | 12 / 0 |
| R1258 Prepare graphics data during the first wait | 33.70 fps | 26.40 fps | 338 of 390 | 54.95 ms | 70.20 ms | 45 | 0 / 0 | 9 / 1 |

R1258 used that first wait to copy memory ranges the previous frame needed. The game compared every byte before it reused a copy. All **175,113** ranges eligible for reuse matched. In the opening fight this covered 250 of 343 KiB per frame on average.

The extra work did not save frame time. We matched the opening against R1250 by draw count in groups of 100. At a common weight of 202 frames, the reference took 36.93 ms and R1258 took 37.01 ms. The later fights had 43 matching frames and took 36.70 and 38.66 ms respectively. R1258 averaged **25.71 fps** over all 167 later fleet frames, with 159 late. The installed build is unchanged.

**Is Rogue Leader getting closer to a steady 30 fps?** R1254 averaged 27.32 fps in the opening fleet encounter and 25.67 fps across the next 56 fleet frames. Its longest run of on-time fleet frames was seven. All three flights used the same saved graphics programs. No new shader programs compiled during controlled flight.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1250 Reference | 33.39 fps | 25.59 fps | 702 of 755 | 53.79 ms | 74.50 ms | 173 | 0 / 0 | 11 / 9 |
| R1252 Check a shorter geometry calculation | 32.69 fps | 26.73 fps | 226 of 267 | 54.93 ms | 68.84 ms | 21 | 0 / 0 | 10 / 2 |
| R1254 Reuse the stack address for nearby reads and writes | 33.64 fps | 26.97 fps | 225 of 276 | 58.85 ms | 59.96 ms | 60 | 0 / 0 | 14 / 10 |

R1250 spent 536 fleet frames in later fights. The shorter later encounters in R1252 and R1254 make the overall combat averages hard to compare. We matched the opening by draw count in groups of 100. Against R1250, R1252 took 36.96 versus 36.99 ms at a common weight of 189 frames. R1254 took **36.52 versus 36.98 ms** at a weight of 198 frames.

For R1254, the game thread used 29.55 ms in that opening comparison, almost identical to the reference at 29.54 ms. The wait for the graphics queue fell from 3.28 to 2.79 ms. Later battles gave just 18 matched frames, with R1254 taking 38.52 ms against 37.20 ms in R1250. These results do not establish a repeatable speedup. The installed build is unchanged.

**Did preloading more shaders prevent the hitch?** R1250 started with 867 graphics pipelines and 506 saved shader programs, including the one compiled during the 697 ms frame in R1246. The driver compiled no new programs. The longest frame during controlled flight took 76.77 ms. This route did not repeat the exact encounter that stalled in R1246, so we still need a repeat there.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1248 Check screen bounds for more indexed shapes | 34.00 fps | 26.92 fps | 252 of 301 | 51.52 ms | 69.61 ms | 50 | 0 / 0 | 13 / 3 |
| R1250 Start R1216 with the larger graphics cache | 33.39 fps | 25.59 fps | 702 of 755 | 53.79 ms | 74.50 ms | 173 | 0 / 0 | 11 / 9 |

The mix of fights explains much of the difference. The opening fight averaged 27.32 fps in R1248 and 27.11 fps in R1250. R1250 then spent 495 fleet frames in a later encounter at **24.91 fps**. The game thread alone used 37.06 ms per frame there. Of those 495 frames, 484 missed the 33.33 ms deadline.

Matching by draw count in hundreds, R1216 and R1250 took 36.86 and 37.01 ms in the opening fight at a common weight of 196 frames. Later they took 39.17 and 39.00 ms at a weight of 126 frames. Both builds ran the same executable. The larger cache did little for sustained combat speed. The installed build is unchanged.

**What caused the near-freeze during flight?** In R1246, one frame during controlled flight took **697 ms**. Graphics submission occupied 648 ms of that interval. The graphics driver reported one program compilation taking 528 ms in the same submission. The cache gained one new program and retained all 505 previous entries. The frame contained 3,712 draws, below the 8,000-draw fleet threshold. One audio gap appeared in the same five-second report.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1244 Cache groups of up to 48 draws | 34.85 fps | 26.71 fps | 241 of 277 | 60.45 ms | 64.88 ms | 73 | 0 / 0 | 9 / 3 |
| R1246 Check whether a whole triangle strip is off screen | 34.57 fps | 26.38 fps | 291 of 338 | 49.93 ms | 72.59 ms | 70 | 1 / 0 | 12 / 7 |

R1244 reused 409,578 lists longer than 16 draws. R1246 rejected 486,402 strips by checking all their vertices against a shared boundary. Neither change improved the opening fight in comparisons matched by draw count in hundreds. R1244 took 36.92 ms against 36.87 ms in R1216 at a common weight of 194 frames. R1246 took 36.92 ms against 36.86 ms at a weight of 192.

The second fight lasted 54 fleet frames in R1244 and 116 in R1246. Of those, 54 and 114 ran late. The installed build is unchanged.

**Why did the longer Endor flight slow down?** R1242 recorded 814 fleet frames. The first 224 averaged 27.01 fps. The last encounter lasted 534 frames and averaged 25.50 fps, with 504 late. The game thread alone averaged 35.30 ms in that fight. One frame took 197.07 ms, including a 38.70 ms wait for the command queue.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1240 Share commands close to the reader | 33.42 fps | 26.87 fps | 238 of 279 | 57.65 ms | 72.53 ms | 59 | 0 / 0 | 12 / 9 |
| R1242 Combine adjacent reads and prefetch | 33.49 fps | 25.97 fps | 735 of 814 | 53.20 ms | 197.07 ms | 98 | 0 / 0 | 11 / 0 |

R1240 had only 58 fleet frames after the opening. To compare similar loads, we grouped the opening by draw count in hundreds. R1240 took 37.16 ms against 36.84 ms in R1216 at a common weight of 194 frames. R1242 took 37.07 ms against 36.85 ms at a weight of 190. In later combat, the R1242 result changed from a 0.29 ms gain to a 0.07 ms loss when we widened the draw groups. The installed build is unchanged.

**Did avoiding two gigabytes of copies help the fleet fight?** R1236 let the graphics thread read 2,289,018 groups of draw commands directly. Through the last full report it avoided 2,097,531,702 bytes of copying. All 10,981 comparisons passed. During the opening fight, the time recorded in the command queue rose from 3.23 to 5.12 ms in frames matched by draw count. The opening took longer overall.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1236 Read unchanged draw commands directly | 34.06 fps | 26.78 fps | 237 of 267 | 60.43 ms | 68.20 ms | 42 | 0 / 0 | 8 / 8 |
| R1238 Check matrix addresses before a draw | 33.21 fps | 26.39 fps | 307 of 361 | 58.54 ms | 74.58 ms | 62 | 0 / 0 | 9 / 14 |

R1238 averaged 27.20 fps over the first 224 fleet frames. In the next encounter 119 of 124 frames ran late. In a third encounter all 13 ran late. The shorter R1236 sample had just 46 frames after the opening.

We grouped draw counts in hundreds and matched each trial separately. In the opening, R1236 took 37.36 ms against 36.85 ms in R1216 at a common weight of 196 frames. R1238 took 36.70 ms against 36.86 ms at a weight of 185. The later fights had too few matches against R1216 to draw a conclusion. The public build is unchanged.

**Does a 35 fps flight mean smooth combat?** R1234 reached 35.20 fps across 7,258 controlled flight frames. In the Endor fleet, the longest stretch on time was five frames. The opening averaged 27.27 fps across 224 frames. The next 97 averaged 26.16 fps, with 91 over the 33.33 ms budget.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1230 Combine memory and mixer changes | 33.06 fps | 26.54 fps | 249 of 293 | 61.62 ms | 61.82 ms | 59 | 0 / 0 | 10 / 1 |
| R1232 Share checks within draw groups | 33.46 fps | 27.00 fps | 218 of 265 | 57.66 ms | 62.93 ms | 34 | 0 / 0 | 9 / 4 |
| R1234 Inline three math calls before drawing | 35.20 fps | 26.93 fps | 265 of 321 | 56.07 ms | 67.41 ms | 59 | 0 / 0 | 10 / 0 |

We matched frames by draw count in groups of 100. In the opening, mean frame time fell from 36.89 ms in R1216 to 36.63 ms in R1234 across a matched weight of 195 frames. Later, R1216 had only four matches. Using R1206 as the older comparison gave 53 matches at 39.58 ms versus 38.00 ms in R1234. The smaller sample and differences in enemy activity make a repeat run important.

The installed build is unchanged.

**What changed later in the Endor fight?** R1226 let the graphics worker report completed commands in groups and read ahead inside each published batch. The opening slowed slightly. Later in the fight the game thread used 1.93 ms less CPU time per frame, and frame time fell 0.84 ms. The later fight still averaged 26.76 fps across 651 frames, with 591 over budget.

Each comparison groups frames by draw count in steps of 100. Times are means in milliseconds per frame.

| Encounter | Matched frame weight | R1216 game CPU | R1226 game CPU | R1216 frame | R1226 frame |
| --- | ---: | ---: | ---: | ---: | ---: |
| Opening | 187 | 29.36 | 29.78 | 36.88 | 37.15 |
| Later | 139 | 35.76 | 33.83 | 38.68 | 37.83 |

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1226 Group graphics completions and read ahead | 33.32 fps | 26.80 fps | 780 of 875 | 51.35 ms | 67.67 ms | 91 | 0 / 0 | 11 / 6 |
| R1228 Sample graphics commands, diagnostic | 33.63 fps | 26.52 fps | 342 of 388 | 57.59 ms | 66.94 ms | 65 | 0 / 0 | 7 / 0 |

R1228 recorded timings for every fleet frame, including 84 frames with gaps in the function samples. It failed our coverage check for a full profile. The first graphics wait averaged 2.24 ms across 224 opening frames and 1.98 ms across 164 later frames. The worker used 1.56 and 1.49 ms of CPU time respectively during those waits. Even eliminating that first wait would leave both fights above 33.33 ms per frame.

The slowest 60 consecutive fleet frames in R1228 averaged 25.66 fps, with 59 late frames. The installed build is unchanged.

**Is the opening battle getting faster?** In the same opening fight, R1224 used 1.69 ms less game-thread CPU time per frame than R992. Waiting for the graphics worker and command queue cost 1.43 ms more. The time between frames fell just 0.29 ms, leaving a 3.46 ms gap to the 30 fps budget.

We grouped the opening frames by draw count in steps of 100, with a common weight of 197 frames per run. The two waits are added together. Times are means in milliseconds per frame.

| Build | Game thread CPU | Graphics waits | Frame time | Late frames |
| --- | ---: | ---: | ---: | ---: |
| R992 | 31.09 | 5.54 | 37.08 | 80.6% |
| R1216 | 29.36 | 7.61 | 36.88 | 79.6% |
| R1224 | 29.40 | 6.96 | 36.79 | 79.1% |

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1218 Track writes during graphics waits, diagnostic | 28.42 fps | 21.40 fps | 276 of 277 | 74.44 ms | 81.19 ms | 212 | 0 / 0 | 10 / 1 |
| R1220 Preserve registers during memory reads | 33.39 fps | 26.47 fps | 257 of 302 | 59.17 ms | 63.80 ms | 32 | 0 / 0 | 10 / 0 |
| R1222 Share memory checks across related fields | 33.77 fps | 26.49 fps | 288 of 317 | 53.31 ms | 65.88 ms | 97 | 0 / 0 | 9 / 0 |
| R1224 Combine checks for up to two base addresses in frequently used functions | 34.47 fps | 27.24 fps | 182 of 231 | 56.73 ms | 70.53 ms | 36 | 0 / 0 | 8 / 6 |

In R1224, 220 of 231 fleet frames came from the opening encounter. The later fight contributed only 11 frames, too few to judge a change there. The slowest 60 consecutive fleet frames averaged 26.31 fps and 46 missed budget. All recorded audio gaps and drops in this run occurred in reports that crossed a control change.

R1218 recorded which memory pages changed during graphics waits. That extra work slowed the game, so we excluded it from the opening comparison. The installed build is unchanged.

**How much time did the new code layout save?** In the opening battle, grouping frequently connected functions cut mean frame time from 37.09 to 36.79 ms against R1206. The comparison used 180 matched frames grouped by draw count. The share of late frames fell from 82.5% to 79.3%. The 30 fps budget is 33.33 ms.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1214 Let the graphics worker share the main CPU core | 31.79 fps | 25.93 fps | 290 of 337 | 53.72 ms | 63.06 ms | 45 | 0 / 0 | 8 / 0 |
| R1216 Place frequently connected functions closer together | 34.45 fps | 26.55 fps | 324 of 371 | 56.62 ms | 59.62 ms | 94 | 0 / 0 | 12 / 1 |

R1216 averaged 27.11 fps in the opening fight and 25.76 fps in the later fight. Of the 149 later frames, 147 ran late. The game thread alone exceeded budget on 130. The slowest 60 fleet frames averaged 24.63 fps and all ran late.

Only four later frames matched R1206 by draw count, too few to judge the layout change there. An older build, R1184, had 80 matches with R1216. Mean time in that comparison fell from 40.28 to 37.80 ms across several changes. Both new runs used private builds. The installed build is unchanged.

**Does the higher flight average hold up in the fleet fight?** R1212 averaged 34.35 fps during player control and 27.01 fps once the fleet filled the view. Its slowest 60 fleet frames averaged 25.89 fps. This build changed audio processing. The same replay recorded no audio gaps or drops in 37 reports entirely under player control. The reports spanning transitions contained all 8 gaps and 20 drops.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1210 Track memory reads across graphics waits (diagnostic) | 33.21 fps | 25.93 fps | 558 of 611 | 59.30 ms | 80.37 ms | 71 | 0 / 0 | 9 / 6 |
| R1212 Group voice updates and process reverb in batches | 34.35 fps | 27.01 fps | 246 of 292 | 60.24 ms | 62.93 ms | 31 | 0 / 0 | 8 / 20 |

The opening fight averaged 26.96 fps in R1212, close to 26.90 fps in R1206. Matching opening frames in groups of 100 draws gave 37.24 ms versus 37.10 ms per frame. A smaller match of 30 later frames favored R1212, 36.32 ms versus 39.15 ms. The opening still needs work, and later flights vary in length. Both tests are private. The installed build is unchanged.

**Does preparing four audio voices together help Endor?** R1204 tested that change alone. R1206 combined it with the R1200 change to function tracing. The opening fleet encounter averaged 27.04 fps in R1204 and 26.90 fps in R1206. Later fleet samples averaged 24.82 fps across 110 frames and 25.09 fps across 70 frames respectively. The length and mix of encounters matter when comparing full flights.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1202 Trace memory use around audio work (diagnostic) | 27.85 fps | 21.73 fps | 277 of 277 | 62.47 ms | 72.65 ms | 219 | 0 / 0 | 9 / 1 |
| R1204 Prepare groups of four voices | 32.52 fps | 26.26 fps | 296 of 331 | 53.15 ms | 61.31 ms | 81 | 0 / 0 | 9 / 1 |
| R1206 Prepare groups of voices and omit optional tracing | 32.60 fps | 26.44 fps | 250 of 290 | 61.34 ms | 63.35 ms | 32 | 0 / 0 | 11 / 0 |

Grouping opening frames by 100 draws gave a common weight of 184 frames across the comparison. The game thread used 30.78 ms per frame in R1184 and 29.63 ms in R1206. Combined waits for graphics and the command queue grew from 5.96 to 7.51 ms. Total frame time rose from 36.70 to 37.10 ms. R1206 passed 706 checks on grouped audio work. Its player-controlled audio reports recorded zero gaps or drops. Eleven gaps appeared elsewhere, including nine in reports spanning control changes.

The R1202 diagnostic traced 585 audio jobs, including 23 in the fleet. The tracked accesses showed no conflicts in that sample. Other paths remain unverified, so this test kept the original order of audio work.

**How much does a faster game thread help in Endor?** R1200 removed optional function entry tracing from 29 modules in a private test. In comparable portions of later battles, the game thread used 35.63 ms in R1184 and 32.34 ms in R1200. Frame time went from 39.97 to 37.92 ms. Waiting on the graphics worker and the command queue took 4.97 ms combined in R1200. This comparison matches the battle segment and groups of 100 draws, with a common weight of 90 frames.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1196 Check array bounds for groups of draws | 32.57 fps | 26.29 fps | 797 of 856 | 54.38 ms | 70.60 ms | 176 | 0 / 0 | 9 / 0 |
| R1198 Send graphics commands in groups | 35.21 fps | 26.83 fps | 185 of 221 | 55.10 ms | 66.24 ms | 23 | 0 / 0 | 11 / 0 |
| R1200 Omit optional function entry tracing | 33.09 fps | 26.02 fps | 343 of 385 | 59.45 ms | 75.01 ms | 87 | 0 / 0 | 13 / 8 |

The three opening battles averaged 26.96, 26.83 and 27.08 fps respectively. Only the opening qualified in R1198. R1196 averaged 26.05 fps in its 631 later fleet frames, with 611 late. R1200 averaged 24.67 fps over 161 later frames, with 156 late.

**Short battles can fall outside the 60-frame measurement.** R1200's slowest continuous 60 fleet frames averaged 26.11 fps. A separate engagement lasted only 53 qualifying frames and averaged 21.74 fps. All 53 missed the deadline, and the slowest 30 averaged 21.23 fps. The game thread used 40.31 ms per frame in that engagement. These results do not establish a sustained 30 fps.

**What happened when we reduced the size of the ARM code?** In the opening Endor battle, R1184 averaged 27.11 fps. R1190 addressed shared data directly and averaged 26.86 fps. R1192 replaced repeated sequences of instructions with calls to shared routines. That reduced the size of the compiled code in 29 modules by another 8%, but the opening battle fell to 25.91 fps. R1194 grouped frequently executed code together, averaging 27.07 fps in that same opening battle.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1190 Direct access to shared data | 33.94 fps | 26.61 fps | 301 of 338 | 54.43 ms | 64.00 ms | 39 | 1 / 0 | 9 / 1 |
| R1192 Share repeated instruction sequences | 32.82 fps | 25.91 fps | 195 of 218 | 54.40 ms | 70.73 ms | 23 | 0 / 0 | 11 / 0 |
| R1194 Group frequently executed instructions | 33.50 fps | 26.43 fps | 648 of 727 | 55.79 ms | 108.36 ms | 86 | 0 / 0 | 11 / 5 |

Only the first battle qualified in R1192. R1194 had 505 qualifying frames in later battles, with 463 late. Its slowest 60 consecutive fleet frames averaged 22.22 fps, all late. During the 108.36 ms frame, the game thread recorded 75.7 ms waiting for the graphics worker.

Matching later battles by segment and groups of 100 draws gave a common weight of 39 frames per run. R1184, R1190 and R1194 used 35.528, 33.637 and 32.772 ms of game-thread CPU time per frame. The corresponding frame times were 39.705, 37.694 and 38.920 ms. The small overlap and different amounts of later combat limit what these tests show about code placement. The public build is unchanged.

**How much does preparing audio ahead of time help Rogue Leader on the RG CubeXX?** R1184 reused decoded audio when the volume or routing changed. It averaged 33.96 fps in controlled flight and 26.29 fps in the Endor fleet fight. Its slowest 60 consecutive fleet frames averaged 24.84 fps and all 60 were late. The installed build is unchanged.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1182 Repeat R1178 with 505 graphics programs preloaded | 33.64 fps | 26.77 fps | 210 of 243 | 58.47 ms | 62.88 ms | 50 | 0 / 0 | 8 / 0 |
| R1184 Reuse decoded audio across volume changes | 33.96 fps | 26.29 fps | 308 of 350 | 53.28 ms | 64.70 ms | 80 | 0 / 0 | 7 / 17 |

Through the last report, R1184 reused decoded samples for 101,172 additional voices. All 2,436 spot checks matched. The opening fleet fight averaged 27.11 fps. In the later fight, all 125 frames ran late and the game thread used more than 33.33 ms of CPU time in 116 of them. The graphics submission thread stayed within budget on all 125. The two runs cover different amounts of later combat, so the fleet averages alone cannot show whether the audio change helped.

**Rogue Leader still falls below 30 fps in the Endor fleet fight on RG CubeXX.** R1182 averaged 33.64 fps across controlled flight and 26.77 fps in the fleet fight. Its slowest 60 consecutive fleet frames averaged 25.96 fps, with 59 late. The installed build is unchanged.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1176 Check audio data at callback return | 33.64 fps | 26.99 fps | 605 of 700 | 52.84 ms | 66.37 ms | 94 | 0 / 0 | 10 / 0 |
| R1178 Combine parallel audio preparation, draw batches and preloading | 32.80 fps | 26.60 fps | 234 of 276 | 60.39 ms | 67.00 ms | 78 | 1 / 0 | 11 / 2 |
| R1180 Preload one more program and trace submissions | 32.47 fps | 26.45 fps | 220 of 252 | 63.97 ms | 73.91 ms | 63 | 0 / 0 | 9 / 0 |
| R1182 Repeat R1178 with 505 graphics programs preloaded | 33.64 fps | 26.77 fps | 210 of 243 | 58.47 ms | 62.88 ms | 50 | 0 / 0 | 8 / 0 |

**How much audio work could overlap?** R1176 checked the memory touched by the audio processor in 2,424 sampled callbacks, 179 of them in fleet combat. None of the sampled data had changed at callback return. An average of 0.47 ms of work remained in each sampled fleet callback after mixing. These checks cannot rule out earlier reads or changes between the two observations.

**Where did the long pause come from?** R1178 grouped 16,539,601 draws into 2,986,610 writes and used 956,760 prepared voices through the last complete reports. In the opening fight, grouping by draw counts gave 172 frames of common weight per run. R1172 took 36.88 ms per frame and R1178 took 37.31 ms. R1178 spent about 0.49 ms less on game CPU time and waited about 1.39 ms longer for the graphics worker.

Outside the fleet fight, one R1178 frame took 662.87 ms. Graphics submission used 562.31 ms of CPU time. A new graphics program compiled during that submission. Its reported compile time of 187.9 ms covers only part of the stall. The resulting cache matched two earlier recordings and contained all 504 starting programs plus one more.

R1180 loaded all 505 programs at startup and traced graphics submissions. No new pipeline or shader creation calls appeared in flight. The 860 pipeline entries and 1,407 Dawn entries stayed unchanged. Two frames under player control still exceeded 80 ms, both outside fleet contact. The longest took 181.07 ms. The builds and routes differ, so this comparison cannot tell us how much time preloading alone saved.

**Did preloading help on the same executable?** R1182 repeated R1178 with the extra program. The driver reported 636 loads, zero compilations and zero omitted draws. The cache stayed byte for byte identical. The longest frame under player control took 68.10 ms, down from 662.87 ms. A submission outside player control still took 306 ms. One repeat cannot establish that the longer pause is gone.

In the opening fight, matching 100-draw ranges across six runs gave 190 frames of common weight per run. The same executable averaged 37.30 ms per frame with 504 programs and 37.34 ms with 505. This change did little for sustained combat speed.

**The RG CubeXX still falls below 30 fps in the Endor fleet fight.** R1172 averaged 33.42 fps across controlled flight and 26.64 fps during fleet contact. The slowest 60 consecutive fleet frames averaged 26.29 fps, with 50 late. The installed build is unchanged.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1170 Reuse draw lengths and vertex index limits | 33.02 fps | 26.56 fps | 268 of 310 | 54.03 ms | 63.29 ms | 58 | 1 / 0 | 10 / 0 |
| R1172 Submit groups of draws at the original handoff points | 33.42 fps | 26.64 fps | 228 of 273 | 55.64 ms | 61.60 ms | 69 | 0 / 0 | 12 / 12 |
| R1174 Trace audio processor memory accesses | 27.43 fps | 21.97 fps | 277 of 279 | 64.28 ms | 73.55 ms | 178 | 0 / 0 | 6 / 0 |

**Did batching draws save enough time?** R1170 reused 18,069,275 draw preparations through the last complete report. R1172 also combined 16,621,366 draws into 3,007,743 writes. The renderer still received the same commands in order. A separate test compared the command bytes, array updates and handoff points across 1,095,624 draws on a PC and under ARM emulation.

We compared the opening fleet encounter in 13 shared groups of 100 draws, weighted by the smallest sample in each group. The common weight was 181 frames per flight. The wait for the graphics worker fell from 3.15 ms in R992 to 2.56 ms in R1172. The wait for the next graphics queue rose from 2.40 to 3.39 ms. Frame times averaged 36.86 ms in R1170 and 36.79 ms in R1172. Both fell within the range of the two control runs, 36.74 to 37.03 ms.

The last R1172 fleet encounter lasted only 29 qualifying frames. Every one missed the deadline and they averaged 23.24 fps. That short stretch cannot appear by itself in a 60-frame comparison. All 35 audio reports fully under player control showed zero gaps and drops. The 12 drops came from a report crossing a change of control.

**Could part of the audio work run in parallel?** R1174 added expensive checks to 29 modules. We followed only the data touched by the audio processor during 590 sampled callbacks, including 23 in fleet combat. The checks found no conflicting accesses to those addresses through the start of the next callback. They cover a limited set of paths and cannot establish that a timing change would be safe. The trace ran with the usual audio timing. Its slowest 60 fleet frames averaged 21.11 fps and all ran late.

**Can Rogue Leader sustain 30 fps in the Endor fleet fight?** The latest speed trial, R1166, averaged 26.69 fps in the fleet. Its slowest 60 consecutive fleet frames averaged 25.75 fps, with 58 late. The installed builds are unchanged.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1166 Prepare independent voices in parallel within a single audio list | 32.59 fps | 26.69 fps | 284 of 318 | 53.62 ms | 65.08 ms | 43 | 2 / 0 | 15 / 6 |
| R1168 Trace memory access after audio callbacks with additional overhead | 28.93 fps | 22.17 fps | 311 of 314 | 57.94 ms | 81.60 ms | 152 | 0 / 0 | 8 / 6 |

**Where did the saved CPU time go?** In R1166 the helper prepared 494,162 usable voice results out of 1,321,529 calls through the last full report. All 3,971 checks matched. There were two audio gaps across 36 reports entirely under player control. Of the five frames under player control that took over 80 ms, all were outside the fleet sample. The longest lasted 193.67 ms and included 139.01 ms of CPU time submitting graphics.

We matched the opening fights in bands of 100 draws, with a common weight of 182 frames per run. Compared with R992, the game thread used 29.89 ms of CPU time per frame instead of 31.04 ms. Its wait for the graphics worker rose from 3.12 to 5.45 ms. The resulting 37.00 ms per frame was between the two earlier runs at 37.05 and 36.65 ms. That leaves the gain in game-thread time without a clear improvement on screen.

**Could the entire audio callback run in parallel with the game?** R1168 tracked memory through 29 translated modules. All 605 sampled callbacks, including 26 in fleet combat, shared data with the game code that immediately followed. In the fleet sample, even after setting aside nearby stack space and low memory, the first conflict arrived within 16 tracked accesses every time. We kept the original execution order. This trace adds enough overhead to rule out using its frame rate for speed comparisons.

**Can Rogue Leader hold 30 fps in the Endor fleet fight?** R1164 averaged 33.35 fps across the flight and 26.70 fps in the fleet fight. The slowest 60 consecutive fleet frames averaged 25.96 fps. The installed build is unchanged.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1160 Trace audio buffer access through memory aliases | 27.47 fps | 21.98 fps | 248 of 251 | 67.09 ms | 71.85 ms | 183 | 1 / 0 | 10 / 4 |
| R1162 Preload 860 graphics pipelines from three CubeXX flights | 33.95 fps | 27.00 fps | 235 of 283 | 55.37 ms | 62.91 ms | 44 | 0 / 0 | 10 / 0 |
| R1164 Combine parallel voice preparation, array checks and streaming writes | 33.35 fps | 26.70 fps | 190 of 228 | 55.76 ms | 64.74 ms | 51 | 4 / 0 | 14 / 0 |

**Can the game use the audio mixer's buffers during a callback?** R1160 followed memory references through the game's address translations and checked the underlying bytes. All 3,746 sampled callbacks had one mix list each. Of those, 130 were between consecutive fleet frames. Across 29 translated modules the trace found no reads of mixer outputs, writes to those outputs or changes to the mixer's inputs after the mix in the same callback.

That leaves other modules, native code and device side effects to consider. The mixer still ran synchronously. R1160 counted 206 device I/O references separately. The trace added substantial CPU overhead and recorded one audio gap in the 36 reports entirely within player control.

**Did the larger graphics cache help in combat?** R1162 used the same executable and 504 programs as R1126. The cache held seven more graphics pipelines and 15 more shader entries. The CubeXX built all 860 pipelines before play in 4.9 seconds. Its opening fleet segment averaged 27.06 fps over 220 frames. Another 63 frames later in the fight averaged 26.81 fps. The slowest 60 consecutive fleet frames averaged 26.12 fps.

Grouping the opening by draw count in bands of 100 gave a common sample weight of 189 frames across four trials. R1162 took 36.90 ms per frame, R1126 took 37.11 ms and the two earlier runs with the same executable took 36.99 and 36.65 ms. The difference is within that earlier spread. All ten audio gaps occurred in reports that crossed a change in player control. All 31 reports entirely within player control were clear.

**What happened when we combined the changes?** In R1164 the helper prepared 936,298 usable voice results out of 1,238,734 calls. The game checked 5,698 of those results. The graphics code reused array offsets 31,722,939 times, checked bounds for 9,656,449 draws in one step and verified 1,278 streaming writes without a mismatch. These totals cover the run through each last complete report.

The opening accounted for 219 of the 228 fleet frames. The other nine all missed the deadline. At the same draw count distribution across five openings, with a common weight of 174 frames per run, R1164 took 37.2 ms per frame. Two runs with the earlier executable took 36.94 and 36.70 ms. The combined test also had four audio gaps in 38 reports entirely under player control.

**How bad were the longest pauses?** Nine frames under player control took more than 80 ms in R1164. All were below the 8,000-draw cutoff for the fleet table. The longest took 206.70 ms, including a graphics submission with 149.96 ms of CPU time. R1162's longest controlled frame took 68.47 ms. The flights followed different paths and used different graphics caches, so these numbers alone do not identify the cause.

**Can Rogue Leader hold 30 fps in the Endor fleet fight?** R1158 averaged 32.77 fps across the flight and 26.17 fps in the fleet fight. The slowest 60 consecutive fleet frames averaged 25.63 fps. The installed build is unchanged.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1154 Trace shader requests and graphics submissions | 31.60 fps | 26.14 fps | 342 of 381 | 58.29 ms | 73.63 ms | 70 | 0 / 0 | 11 / 14 |
| R1156 Trace audio memory use with added CPU overhead | 26.88 fps | 22.62 fps | 224 of 227 | 62.74 ms | 72.68 ms | 177 | 0 / 0 | 9 / 0 |
| R1158 Preload 853 pipelines with the R1154 trace | 32.77 fps | 26.17 fps | 279 of 306 | 56.80 ms | 65.56 ms | 75 | 0 / 0 | 18 / 13 |

**Why does Endor sometimes pause?** R1154 recorded 1,688 shader and pipeline requests. Five shader variants first appeared after the level began. Each took over 30 ms to create. Four submissions after level entry exceeded 80 ms of CPU time. The longest took 241.68 ms. Three had matching stack traces, with 78 of 94, 74 of 93 and 146 of 174 samples in the shader translator. The call stacks show the graphics queue translating shaders when it processed earlier requests. All four fell outside the recorded player control intervals. The fourth has no matching stack trace.

Of 6,347 controlled frames, 6,307 matched a submission trace. No translation appeared in the 83,613 samples from those submissions. All 158 frames of the two later fleet encounters missed the 33.33 ms target. The slowest 60 fleet frames averaged 24.90 fps. Shader translation explains some pauses but cannot explain the sustained slowdown in these two encounters.

**Can audio mixing run on another core?** R1156 traced 3,861 audio callbacks in 29 translated modules. No tracked game access after mixing conflicted with the mixer's buffer accesses in the same callback. But 3,131,752 references could not be mapped, so it is too early to move the work. The extra tracing slowed the test itself. Only three of the 227 fleet frames came after the opening encounter.

**Does a larger cache help?** R1158 ran the same executable with 853 pipelines loaded in 5.1 seconds, up from 804 in 4.8 seconds. The preload included four of R1154's five expensive new shaders. Two different shaders appeared during the flight, costing 40.45 and 28.72 ms to create. Shader translation accounted for 89 of 101 and 67 of 160 samples in the two following slow submissions. A third slow submission showed no shader translation in 67 samples. All three occurred outside the measured control intervals.

During player control, 6,476 of 6,515 frames matched a submission trace. None of the 81,162 samples in those submissions showed shader translation. Matching 192 opening fleet frames per run by draw count gave 37.07 ms per frame for R1154 and 37.40 ms for R1158. The larger cache did not improve combat pacing in this comparison. Across 36 audio reports entirely inside player control there were no gaps or drops. The other 15 reports recorded 18 gaps and 13 drops.

**Can Rogue Leader hold 30 fps in the Endor fleet fight?** The R1150 and R1152 diagnostic runs averaged 26.32 and 25.82 fps in combat. Their slowest 60 consecutive fleet frames averaged 25.81 and 25.61 fps. Both caught separate graphics stalls outside the fleet fight. The installed build is unchanged.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1150 Sample graphics submissions | 33.37 fps | 26.32 fps | 293 of 335 | 54.00 ms | 66.61 ms | 34 | 0 / 0 | 10 / 0 |
| R1152 Time all five audio passes | 33.26 fps | 25.82 fps | 398 of 431 | 55.35 ms | 64.38 ms | 83 | 2 / 1 | 10 / 1 |

**How do I read the audio columns?** We rechecked the original logs for 38 tests from R1062 through R1152. The first count covers five-second reports spent entirely under player control. The second covers every Endor report, including transitions and time without control. Older tables showed only the first count. In R1150, all ten gaps appeared in reports that crossed a change in control. The reports cannot locate a gap more precisely within those five seconds.

In R1150 a 190.79 ms frame spent 137.10 ms of CPU time submitting graphics work. Of 100 samples during the submission, 72 landed in Tint, the shader translator. The OpenGL log showed 599 programs loaded and none newly compiled. No other matched submission showed a sample in Tint across 80,598 samples. We matched one submission to 6,753 of 6,784 controlled frames.

R1152 measured five passes in the audio callback. The callback took 5.90 ms of game-thread time per frame in the opening and 9.05 ms in the final fleet encounter. Mixing rose from 1.72 to 3.16 ms. In one of the repeated routines, the first pass rose from 0.57 to 1.29 ms. The two reports with gaps during uninterrupted control also contained graphics stalls of 185.30 and 175.94 ms. We still need to isolate the cause of the gaps.

**Why does Rogue Leader slow down during the Endor fleet fight?** In the R1148 timing run, the game thread used 31.98 ms per frame in the opening and 36.43 ms in the later fight. Sound callbacks accounted for 3.93 ms of that 4.45 ms increase. The game thread alone ran over budget on 74 of 78 later frames.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1146 Combine four audio filter outputs after checking coefficient range | 34.48 fps | 26.38 fps | 302 of 344 | 60.35 ms | 169.31 ms | 51 | 0 / 0 | 12 / 0 |
| R1148 Measure game and sound CPU work | 33.18 fps | 26.29 fps | 256 of 298 | 57.07 ms | 69.75 ms | 43 | 0 / 0 | 10 / 14 |

R1146 combined four filter results for 4,908,180 calls through the last complete report. All 3,199 live comparisons agreed with the original filter. The slowest 60 consecutive fleet frames averaged 24.49 fps. There was also a separate graphics stall. The thread submitting graphics work used 123.05 ms of CPU time during the longest frame. The 36 complete reports under player control recorded no gaps or drops. Reports spanning control changes recorded 12 gaps.

R1148 measured all 298 fleet frames at the original sound settings. Each sound callback took about 0.79 ms of CPU time in the opening and 1.24 ms later on. Total callback time grew from 5.92 to 9.85 ms per frame, while other game-thread work changed from 26.06 to 26.58 ms. These measurements include profiling overhead. Both tests ran from temporary storage on the RG CubeXX. The installed player build is unchanged.

**How smooth is the Endor fleet fight on the RG CubeXX?** R1142 and R1144 both averaged over 33 fps across the full flight. During fleet combat the slowest 60 consecutive frames averaged **25.69 and 25.23 fps** respectively. In R1144, one stretch of 67 late frames lasted 2.66 seconds.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1142 Check index bounds together | 34.86 fps | 26.58 fps | 245 of 286 | 57.04 ms | 69.18 ms | 55 | 0 / 0 | 14 / 15 |
| R1144 Send active draws directly to the worker draw routine | 33.49 fps | 26.47 fps | 269 of 304 | 58.25 ms | 61.08 ms | 67 | 0 / 0 | 12 / 0 |

R1142 used a single bounds check for 8,385,379 of 32,505,856 draws through its last complete report. All 33,775 spot checks agreed with the separate array checks. R1144 sent 35,782,486 draw commands through a shorter path on the renderer thread. Both tests kept the normal rendering order.

Matching the opening fight by draw count gave 150 frames per run. The same reference program took 36.92 and 36.25 ms per frame in two runs. R1142 took 36.73 ms and R1144 took 36.83 ms. Later in combat the game thread alone averaged 35.41 ms in R1142 and 34.94 ms in R1144. The player build stays unchanged.

**Does reusing vertex settings keep the Endor fleet battle at 30 fps?** No. R1138 skipped 776,004 repeated writes to vertex formats and array strides during 320 fleet frames. R1140 tried a different change. It kept the offsets of vertex attributes until a register or buffer change made them invalid. Through its last complete report it reused 30,109,316 of 31,719,424 layouts across the run. All 118,634 spot checks matched the original calculation.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1138 Skip repeated vertex settings | 34.70 fps | 26.87 fps | 272 of 320 | 56.02 ms | 61.54 ms | 55 | 0 / 0 | 9 / 5 |
| R1140 Reuse vertex attribute offsets | 34.25 fps | 26.73 fps | 218 of 253 | 56.42 ms | 64.70 ms | 38 | 0 / 0 | 14 / 2 |

We matched 134 opening combat frames per run in groups of 25 draws. The two runs of the reference program took 37.18 and 36.15 ms per frame. R1138 took 36.30 ms and R1140 took 36.53 ms, both within that spread. The later encounter contributed 99 frames in R1138 and only 33 in R1140. All 33 in R1140 were late.

Outside the fleet sample, one frame in R1138 took 178.53 ms and one in R1140 took 202.30 ms. Graphics submission used 135.09 and 142.66 ms of CPU time on those frames. The second coincided with a graphics program report that recorded zero compilations. We have yet to isolate the cause. Neither test changes the installed build.

**Can two audio stages run at the same time in the Endor battle?** We measured how much time that could save on the game thread. In the later fight in R1134, mixing used 3.31 ms per frame and the next stage used 1.32 ms. Even if the two stages could overlap perfectly with zero overhead, the game thread alone would still exceed 33.33 ms on 81 of 89 frames. It exceeded that budget on 88 of those frames with the existing code.

There is more room in the opening fight. The same calculation there brings the count from 51 to 15 of 221 frames. That's a lower bound on the frames that would still take too long on the CPU. It excludes waits for graphics and other threads. We measured 183 late frames on delivery in that opening sample.

We kept the existing audio order. In R1132 we traced the mixer's input and output buffers and subsequent direct memory accesses in 29 modules. We found no conflicts in 165 callbacks during fleet combat. The trace misses indirect accesses elsewhere. In R1134, every one of the 1,638 opening callbacks reached an interrupt check with a signal active as the mixer returned. Reordering those calls could change game behavior. We exclude both heavily instrumented runs from performance comparisons.

**Does preloading more graphics work help the Endor fight?** R1126 ran the same executable as R992 with 853 graphics pipelines prepared before flight. It used the same 504 graphics programs as R1120. The opening fight still averaged 26.93 fps. All 47 sampled frames in the later fight were late.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1126 Expand the graphics pipeline cache before flight | 32.91 fps | 26.82 fps | 232 of 266 | 54.89 ms | 59.03 ms | 48 | 0 / 0 | 9 / 0 |

Matching the opening by draw count gave 141 frames per run. Frame time averaged 37.20 ms in R1126, 36.63 ms in R1120 and 37.09 and 36.43 ms in the two controls. The slowest 60 consecutive fleet frames in R1126 averaged 25.92 fps, with 59 late. We saw no clear gain from the extra preload.

R1128 sampled audio callbacks to check whether sound processing could start earlier. In all 87 fleet samples with complete coverage of the tracked memory accesses, a value used to select the next output buffer had changed since the previous callback ended. R1130 traced the writer to a counter that cycles through four buffers. A separate timing value also changed in all 59 fully tracked fleet samples. The second stage showed no changes in the direct reads we checked across the same 59 samples. We still need to check whether it depends on work done earlier in the same callback. Both traces add enough overhead to distort frame times, so we exclude them from the performance table.

**Does faster data conversion help in the Endor battle?** R1122 changed how the CPU reads groups of game values. R1124 tried a separate change to how it loads and stores double precision values on the stack. Both flights preloaded the same 504 graphics programs as R1120.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1122 Convert groups of values with vector instructions | 33.62 fps | 26.39 fps | 413 of 471 | 57.06 ms | 69.65 ms | 66 | 0 / 0 | 8 / 0 |
| R1124 Convert double precision values in floating point registers | 33.92 fps | 26.12 fps | 339 of 389 | 53.81 ms | 56.01 ms | 86 | 0 / 0 | 18 / 0 |

Matching the opening fight by draw count gave 135 frames per run. R1122 and R1124 both took 37.02 ms per frame, compared with 36.60 ms for R1120 and 37.13 and 36.47 ms for the two controls. Neither change showed a clear benefit.

The slowest 60 consecutive fleet frames averaged 24.58 fps in R1122 and 24.67 fps in R1124. Every frame in both stretches missed the deadline. In the later fight in R1124, the game thread alone took over 33.33 ms on 144 of 168 frames. The longest run of late frames lasted 3.47 seconds.

Outside the fleet sample, R1122 had a 160.43 ms frame. A graphics report nearby showed 601 programs loaded and none compiled. R1124 peaked at 84.98 ms for the full flight. The cause of the longer stall remains open.

**Does a faster search for the largest vertex index help the fleet fight?** R1118 scanned packed groups of vertex indices. The last report covered 571.6 million of 805.9 million indices with the new code. All 15,090 spot checks agreed. Matching opening frames by draw count gave 146 frames per run. R1118 took 37.17 ms per frame, compared with 37.07 and 36.38 ms for the controls.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1118 Scan packed vertex indices | 32.78 fps | 26.26 fps | 293 of 333 | 54.72 ms | 66.63 ms | 48 | 0 / 0 | 15 / 2 |
| R1120 Preload eight more graphics programs | 33.96 fps | 26.92 fps | 191 of 227 | 56.22 ms | 64.42 ms | 71 | 0 / 0 | 11 / 0 |

R1118 averaged 25.96 fps in its slowest 60 consecutive fleet frames. In the last encounter, all 43 fleet frames were late. The game thread alone exceeded the 33.33 ms budget on 28 of them.

**Did the larger graphics cache prevent a hitch?** A 208.97 ms frame outside the fleet sample in R1118 coincided with a report of one graphics program compilation. R1120 kept the R992 executable and preloaded eight more programs found in previous flights. The last report showed 605 loaded, none compiled and no draws omitted. The longest frame in the flight took 65.22 ms. One flight cannot establish whether the cache prevented the earlier hitch.

The opening fight in R1120 averaged 26.99 fps. Matching 147 frames per run by draw count gave 36.64 ms per frame against 37.17 and 36.49 ms for the controls. Only five frames qualified in the next fight, so the two overall fleet averages cover different amounts of combat.

**Does reusing vector calculations help on Endor?** R1114 reused about 12.8 million lengths and 11.8 million scale factors through the last report. All 25,012 spot checks passed. On 139 opening frames per run matched by draw count, R1114 took 37.34 ms per frame. R1112 took 36.84 ms and the two controls took 37.23 and 36.41 ms. The new calculation did not improve pacing.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1114 Reuse vector lengths and scale factors | 33.71 fps | 25.86 fps | 306 of 342 | 52.98 ms | 64.11 ms | 89 | 0 / 0 | 13 / 18 |

The opening fleet fight averaged 26.80 fps over 218 frames. In the next encounter, all 122 fleet frames missed 30 fps. The game thread alone exceeded the 33.33 ms budget on 119 of them. Two frames outside the fleet sample exceeded 100 ms, with the longer one taking 175.59 ms.

**What ran on the graphics worker while the game waited?** R1116 profiled the opening encounter. It averaged 26.69 fps, with 192 of 225 frames late. The flight did not reach another qualifying fleet encounter. The timing figures include all 225 frames. For the CPU breakdown we used the 216 with complete samples.

At the first draw completion the game waited 2.49 ms per frame. The worker spent 1.65 ms of that on the CPU. Most samples there were in graphics command processing. Total waits for the worker averaged 4.81 ms per frame, including that first wait. Optimizing the first wait alone would still leave the average frame above 33.33 ms if all other costs stayed the same.

**How did the opening fleet fight compare across the latest tests?** R1112 shared address checks for repeated reads and writes to the same object. On 140 opening frames matched by draw count, frame time averaged 36.93 ms. The two control runs took 37.15 and 36.36 ms. Moving independent instructions closer to memory loads in R1110 gave 37.13 ms. Neither change beat both controls.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1112 Share address checks across object fields | 34.08 fps | 26.83 fps | 244 of 281 | 53.73 ms | 55.81 ms | 44 | 0 / 0 | 11 / 0 |

R1112 averaged 27.00 fps on 221 opening fleet frames and 26.22 fps on 60 later fleet frames. In the later encounter, 59 of 60 missed the 33.33 ms deadline. The game thread alone exceeded that budget on 36 of them. The slowest 60 consecutive fleet frames across the flight averaged 26.19 fps, with 45 late. The full flight had no frame over 100 ms.

**Did moving audio work to another core improve Endor?** R1104 skipped work for unused surround channels. R1106 also prepared voices on a second core, checking the inputs before using each result. On 129 comparable frames from the opening fleet fight, the game thread took 31.04 ms in R992 and 30.00 ms in R1106. Average frame time barely changed, from 37.09 ms to 37.00 ms. R1106 recorded no audio gaps in complete reports under player control. Only the opening fight qualified for its fleet score.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1104 Skip unused surround work in stereo | 33.90 fps | 26.94 fps | 194 of 228 | 58.97 ms | 64.24 ms | 49 | 3 / 0 | 13 / 5 |
| R1106 Prepare stereo voices on a second core | 33.55 fps | 26.68 fps | 185 of 223 | 58.37 ms | 60.13 ms | 51 | 0 / 0 | 10 / 4 |
| R1108 Shorten 787 byte swaps | 32.87 fps | 26.03 fps | 323 of 359 | 61.91 ms | 65.80 ms | 118 | 0 / 0 | 11 / 0 |
| R1110 Schedule independent work after 3,698 loads | 33.56 fps | 26.71 fps | 217 of 246 | 61.28 ms | 66.18 ms | 49 | 1 / 0 | 9 / 7 |

R1104 had just nine qualifying frames after the opening fleet fight. An isolated 1.57-second pause occurred elsewhere in that flight during graphics submission. Its cause is still unknown. In R1108 the opening fight averaged 26.83 fps. The later fight averaged 24.81 fps and missed 135 of 136 deadlines. The game thread alone exceeded 33.33 ms on 125 of those frames.

R1110 gave the CPU independent work while waiting for data. R1108 and R1110 both averaged 26.83 fps in the opening fight. Just 25 frames from the later fight qualified in R1110 and all were late. The higher combined fleet average in R1110 therefore gives little evidence of a speedup. Two other frames during the full flight took 220.74 and 157.04 ms.

**Did reusing collision calculations help?** R1100 reused 13,006,234 of 23,527,424 length calculations in the last cumulative report. All 13,213 spot checks matched. R1102 asked the CPU to fetch data earlier as the game followed collision and object links. Both tests averaged just over 26 fps in the fleet battle and each recorded two audio gaps in complete reports under player control.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1100 Reuse identical length calculations | 34.09 fps | 26.31 fps | 349 of 391 | 53.97 ms | 64.22 ms | 74 | 2 / 0 | 13 / 14 |
| R1102 Fetch collision and object data earlier | 32.93 fps | 26.32 fps | 325 of 367 | 51.21 ms | 60.26 ms | 43 | 2 / 0 | 16 / 0 |

The opening fleet battle averaged 27.01 fps in R1100 and 27.18 fps in R1102. Later battles varied in length. In R1102 the game thread alone exceeded 33.33 ms on 123 of 147 later fleet frames. The last two fights contributed only 29 and 17 qualifying frames, respectively. All 46 ran late. Those short stretches would be easy to overlook when checking only consecutive groups of 60.

**Why test later encounters as well as the opening fleet?** In R1094, the game thread needed over 33.33 ms of CPU time in 260 of 412 complete samples from later encounters with at least 6,000 draws. These samples include less crowded frames than the 8,000-draw threshold used in the table. Thirteen incomplete sets of CPU samples were left out of that analysis. All frame times still count. Audio processing and collision checks both took longer in the later fights.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1094 Sample CPU use through the later fights | 32.60 fps | 26.34 fps | 208 of 244 | 57.93 ms | 64.98 ms | 38 | 0 / 0 | 11 / 5 |
| R1096 Reorder audio prediction arithmetic | 34.36 fps | 26.70 fps | 310 of 360 | 56.49 ms | 66.62 ms | 53 | 0 / 0 | 12 / 1 |
| R1098 Share memory checks across fields in each sound | 34.69 fps | 26.69 fps | 201 of 241 | 61.19 ms | 67.14 ms | 51 | 0 / 0 | 9 / 1 |

R1096 changed the order of the arithmetic used to predict audio samples. All 3,263 spot checks agreed with the original decoder. In the opening battle, the game thread alone exceeded the frame budget on 20 of 221 fleet frames. In the next two battles, it exceeded the budget on 85 of 123 and 14 of 16. The longest run of late frames lasted 2.03 seconds.

**Did sharing address checks make Endor faster?** R1098 averaged 26.74 fps in the opening battle and 26.18 fps over just 19 qualifying frames later on. The opening battle in R1096 averaged 27.01 fps. Both flights had clean audio logs, but neither change produced a clear improvement in fleet frame times.

**Which part of the Endor fight costs the most?** R1090 used a recording of 97 consecutive fleet frames from R1088 to guide the compiler's choices in the graphics code. The opening fight averaged 27.20 fps across 220 frames. The next 45 qualifying frames averaged 26.02 fps. In the third encounter, 179 of 184 frames were late and the average fell to 24.91 fps. The game thread alone needed more than 33.33 ms on 183 of those 184 frames. The slowest continuous 60 took 2.54 seconds, or 23.64 fps.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1090 Compile the graphics code using the fleet recording | 33.84 fps | 26.10 fps | 404 of 449 | 57.68 ms | 75.44 ms | 60 | 0 / 0 | 14 / 9 |
| R1092 Combine that recording with early actor data fetches | 33.00 fps | 27.09 fps | 258 of 304 | 61.47 ms | 69.42 ms | 52 | 0 / 0 | 12 / 0 |

**Did the combined changes help the opening fight?** R1092 averaged 27.14 fps in that encounter, with 183 of 222 frames late. The game thread used 30.84 ms of CPU time per frame and spent another 4.27 ms on average waiting on the graphics queue. Both later encounters contributed only 41 qualifying frames each. They averaged 27.47 and 26.43 fps. With fewer frames from the toughest part of the flight, the higher fleet average alone does not establish an improvement. In the slowest continuous 60 frames, 59 were late. Neither run logged a gap or drop in complete reports under player control.

**Can fewer texture uploads keep the Endor fleet fight at 30 fps?** R1084 checked whether rows left untouched by shorter updates could stay on the GPU. Across 17,664 updates this saved 379 rows and still sent 1,144,101. The opening encounter averaged 26.96 fps. Every one of the 59 measured frames in the next encounter was late.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1084 Reuse unchanged texture rows after shorter updates | 32.30 fps | 26.70 fps | 241 of 278 | 56.24 ms | 66.65 ms | 72 | 0 / 0 | 9 / 0 |
| R1086 Fetch actor data after object lookup | 34.26 fps | 27.27 fps | 183 of 226 | 58.05 ms | 59.34 ms | 74 | 1 / 0 | 16 / 0 |

**Did fetching actor data earlier help?** R1086 averaged 27.28 fps in the opening fight, with 182 of 225 frames late. The longest stretch of late frames lasted 2.79 seconds. Only one frame in the later fight met the fleet threshold, so this run tells us little about the later encounter. The one gap in complete reports under player control occurred during a five-second interval averaging 4,190 draws per frame, well below the fleet threshold of 8,000. The complete reports under player control recorded no drops.

**Does compiling the collision routines together help?** R1080 let the compiler optimize across three modules while using both training runs. In the opening fight, 189 of 222 frames missed the deadline. The game thread used more than 33.33 ms of CPU time on 22 of those 222 frames. Only 11 frames of the next fight qualified for measurement, and all 11 went over budget on the game thread alone.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1080 Compile three collision modules together | 32.78 fps | 27.00 fps | 200 of 233 | 53.84 ms | 58.79 ms | 75 | 0 / 0 | 13 / 1 |
| R1082 Use ThinLTO across 17 game modules | 33.53 fps | 26.91 fps | 177 of 222 | 58.27 ms | 61.56 ms | 45 | 0 / 0 | 14 / 0 |

**How did the two builds compare in the same encounter?** Each recording captured 222 frames of the opening fight. R1080 averaged **27.11 fps** and R1082 averaged **26.91 fps**. R1082 used ThinLTO so the compiler could optimize across 17 game modules. Game CPU time averaged 30.88 ms and 30.92 ms per frame respectively. Both builds missed the display deadline much more often than they ran out of CPU time on the game thread.

The slowest 60 consecutive fleet frames averaged 26.17 fps in R1080 with all 60 late. In R1082 they averaged 25.89 fps with 50 late. No later encounter met the fleet criteria in R1082. Both recordings passed the audio checks. The installed build is unchanged.

**Does another geometry buffer help in the Endor fleet fight?** R1074 rotated through three sets of geometry buffers. The opening fight ran at 26.71 fps. In the next fight, the game took more than 33.33 ms of CPU time on 106 of 121 frames. Only one of those 121 frames reached the display on time.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1074 Three sets of geometry buffers | 33.94 fps | 26.35 fps | 303 of 342 | 57.43 ms | 59.23 ms | 92 | 0 / 0 | 12 / 6 |
| R1076 Check audio data in memory order, one function lost training | 33.59 fps | 26.08 fps | 665 of 722 | 51.91 ms | 68.28 ms | 119 | 0 / 0 | 9 / 10 |
| R1078 Check audio data in memory order, training retained | 33.58 fps | 26.83 fps | 224 of 265 | 54.01 ms | 61.44 ms | 87 | 0 / 0 | 10 / 11 |

**How much time does reverb take?** R1076 checked the exponent bits of the audio samples before swapping their byte order. One function lost its compiler training. A group of 512 reverb calls took 26.66 ms of CPU time on average, compared with 23.31 ms in R992. We counted 32 groups in R1076 and 10 in R992, using the scene on screen when each group ended. These times cover many frames.

R1078 kept the training and averaged 23.26 ms across 11 groups, close to the original cost. The slowest 60 consecutive fleet frames averaged **25.88 fps**. All 60 missed the deadline. The recording contains 44 frames of later combat, compared with 502 in R1076. In the opening fight, with 220 or 221 frames in each recording, R1076 averaged 26.98 fps and R1078 averaged 26.78 fps. The shorter recording of later combat makes the full fleet averages difficult to compare. The installed build is unchanged.

**Did fetching game data earlier help?** R1068 lost compiler training for the 84 changed functions, so it could not isolate the effect of the memory hints. R1070 kept the training for all 29 modules. Its opening encounter ran at 26.93 fps, then all 81 frames in the next encounter missed the deadline. That second encounter averaged 25.28 fps. Neither build passed the audio check.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1068 Memory hints, training changed | 33.85 fps | 26.20 fps | 301 of 338 | 56.21 ms | 59.37 ms | 63 | 2 / 0 | 14 / 0 |
| R1070 Memory hints, training retained | 32.80 fps | 26.51 fps | 297 of 336 | 56.41 ms | 63.97 ms | 75 | 1 / 0 | 12 / 0 |
| R1072 Skip unchanged texture rows | 34.40 fps | 26.96 fps | 205 of 249 | 62.17 ms | 63.84 ms | 35 | 0 / 0 | 12 / 0 |

**Can Rogue Leader send less geometry data to the GPU?** R1072 compared every byte before leaving an unchanged run of rows in place. It split 2,040 of the first 18,176 upload requests into two smaller writes, saving 78,902 rows (308 MiB). That includes menus and quieter scenes. The opening fleet encounter ran at 27.03 fps and the second at 26.42 fps. The slowest 60 consecutive fleet frames averaged 26.22 fps, with 50 over budget. This flight had only 29 frames of later fleet combat, so the small improvement in the overall average is inconclusive. The installed build is unchanged.

#### Earlier Endor measurements

The opening fleet fight stayed near 27 fps in both tests. In R1066 the next two encounters averaged **25.64 and 25.75 fps**. Of the 65 frames across those encounters, 59 exceeded the 33.33 ms budget on game CPU time alone. The opening fight had 37 such frames out of 222.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Gaps / drops under control | Gaps / drops in all level reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1062 Change CPU instruction scheduling | 33.85 fps | 26.93 fps | 185 of 233 | 57.15 ms | 60.62 ms | 38 | 0 / 0 | 8 / 9 |
| R1066 Move four guest registers together | 34.16 fps | 26.75 fps | 245 of 287 | 59.55 ms | 64.07 ms | 32 | 0 / 0 | 9 / 0 |

R1062 used a different compiler schedule in 29 modules while retaining the Cortex-A53 instruction set. R1066 grouped consecutive stack transfers, keeping one module unchanged when its training profile no longer matched. Each of the four host and emulated ARM test configurations passed 118,784 transfer cases. Neither change sustained 30 fps. The recordings contain different amounts of later combat, so a small difference in the overall fleet average is inconclusive.

In a separate timing run, R1060, the game thread exceeded 33.33 ms of CPU time in 542 of 580 later fleet frames. During drawing, its average wait for a CPU core was just 0.37 ms per frame. The device kept its usual CPU settings.

#### How did changes to audio processing affect Endor?

**The bottleneck changes during the fight.** In R1058, the first 221 fleet frames averaged 26.97 fps. Of those, 189 missed 33.33 ms, and 29 exceeded that budget on the game thread’s CPU time alone. In the next fleet encounter, 90 of 97 frames were late and 79 exceeded the budget on game CPU alone.

| RG CubeXX test | Full flight | Fleet | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1056 Convert audio buffer byte order with NEON | 34.81 fps | 26.73 fps | 277 of 325 | 54.42 ms | 63.25 ms | 59 | 2 / 0 |
| R1058 Inline selected calls in the audio handler | 34.27 fps | 26.65 fps | 279 of 318 | 58.93 ms | 67.37 ms | 56 | 0 / 0 |

The R1056 implementation matched the original on 8,000 reads and 8,000 writes under ARM emulation. R1058 kept interrupt handling synchronous. The compiler discarded some profile counts after the code changed. Neither trial sustained 30 fps in the fleet battle. Both used the usual controls and audio settings. The installed build is unchanged.

#### How much of the Endor frame does audio use?

On the RG CubeXX, the main sound callback used **5.68 ms of game-thread CPU time per frame** in the opening fleet fight. This includes the mix, reverb and other work inside the callback. The game still ran every callback in sequence.

| Test | Flight fps | Fleet fps | Late fleet frames | Fleet 99th percentile | Longest fleet frame | Longest late run | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1048 Higher compiler optimization on 15 modules | 33.51 | 26.72 | 231 of 277 | 55.32 ms | 60.91 ms | 51 | 0 / 0 |
| R1050 Time the callback and the gap after it | 32.54 | 26.25 | 265 of 299 | 61.54 ms | 64.79 ms | 65 | 1 / 0 |
| R1052 Trace later function calls | 33.05 | 26.73 | 194 of 230 | 55.77 ms | 63.32 ms | 24 | 3 / 0 |

R1048 used the higher compiler setting only on modules that still matched the recorded profile. The later encounter averaged 24.98 fps. The game thread alone took longer than 33.33 ms on 55 of 56 frames.

R1050 recorded 65,344 complete callbacks across the flight. The first 221 fleet frames contained 1,642 calls. We compared each call's CPU time with the game work that followed it, stopping at the next callback or the end of the frame. The smaller of the two durations added up to **at most 5.32 ms per frame** that could run in parallel, assuming zero overhead and independent data.

R1052 traced 64,480 callbacks. Waiting at the first interrupt mask outside the sound handler would leave only 0.035 ms per opening fleet frame because that mask occurs while returning from the interrupt. Using the next call in the monitored code as a stopping point gave 3.87 ms. Some calls in the range copy or transform matrices. The next trace, R1054, found a shared read and a conflicting write in all 4,192 samples, including the 165 samples bracketed by fleet frames. The scheduler read the same location a median of 11 recorded memory operations after the callback returned. The median for a separate write conflict was three operations. Running the whole handler asynchronously would require protecting this shared state. These estimates describe opportunities for parallel execution. We have yet to demonstrate a frame-time saving.

The two timing builds add overhead, and eight functions in R1052 lost their compiler profiles after instrumentation. Fleet encounters varied in length. The installed build is unchanged.

#### How long do Endor frame drops last?

The last fight in R1044 included **57 late frames in a row over 2.44 seconds**. It averaged 23.32 fps. A 60-frame measurement misses a run this short. The figures below count consecutive frames over 33.33 ms and stop at any break in fleet contact.

| RG CubeXX test | Flight fps | Fleet fps | Fleet frames late | 99th percentile | Longest frame | Longest late run | Slowest 30 consecutive fleet frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1044 Load 851 pipelines | 32.82 | 25.75 | 374 of 412 | 55.21 ms | 178.22 ms | 57 in 2.44 s | 22.92 fps |
| R1046 Group reverb buffer checks | 33.38 | 26.63 | 307 of 351 | 52.14 ms | 55.91 ms | 55 in 2.11 s | 24.74 fps |

R1044 ran the same program as R1038, adding one pipeline and three Dawn records. Frame 6,129 took 178.22 ms, including 122.93 ms of graphics submission CPU time. The log showed no nearby program load. The last encounter also had 97 late frames out of 100, even though its longest frame took only 51.08 ms.

R1046 tested a different idea with the original 804 pipelines. It checked how far six reverb buffers could run before wrapping, while allowing an interrupt after every sample. On the PC and emulated Cortex-A53, each test matched the original across 711,331 samples and 158 interrupt positions. On the handheld, batches of 512 reverb calls ending during fleet contact averaged 25.62 ms of CPU time, versus 23.31 and 22.98 ms in R992 and R996. We kept the previous algorithm. Neither flight reported an audio gap or drop. The player release is unchanged.

#### Can the CubeXX hold 30 fps when Endor fills with ships?

**The fleet fight still falls below 30 fps.** R1038 averaged 34.25 fps across the flight and 26.97 fps in fleet combat. It loaded 850 graphics pipelines before flight. The opening fight took 37.01 ms per frame, compared with 37.02 and 36.71 ms on two runs of the same program with 804 pipelines.

| RG CubeXX test | Flight fps | Fleet fps | Fleet frames late | Fleet 99th percentile | Longest fleet frame | Most late in a row | Slowest 60 fleet frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1036 Process four audio filter outputs together | 34.25 | 26.60 | 261 of 313 | 55.53 ms | 70.00 ms | 45 | 24.80 fps |
| R1038 Expand the graphics cache | 34.25 | 26.97 | 209 of 253 | 52.56 ms | 59.57 ms | 25 | 25.96 fps |
| R1040 Record game thread calls | 33.20 | 26.47 | 213 of 238 | 55.98 ms | 67.84 ms | 52 | 25.78 fps |
| R1042 Reuse unchanged collision directions | 33.83 | 26.17 | 403 of 446 | 56.06 ms | 63.01 ms | 57 | 25.45 fps |

R1040 was a diagnostic run. Six of 952 sampling windows were incomplete. We kept all 238 timed fleet frames and excluded the six affected frames from the breakdown of CPU work. After accounting for interrupts separately, traversal of the collision tree and the calls it made took an estimated 2.88 ms per frame in the opening fight and 5.85 ms later. The later sample had only 16 complete frames, compared with 216 in the opening.

R1042 reused the length and direction of a segment when the inputs matched within a single group of collision tests. It reused 5,495,025 results through the last count, and all 5,494 spot checks agreed. In its last heavy fight, the game thread alone took over 33.33 ms on 114 of 129 frames. The full flight logged one audio gap and no dropped audio. The other three logged neither. Combat length varies, so the fleet averages alone cannot establish a speedup. These are development results. The installed build is unchanged.

#### Does preparing 848 graphics pipelines keep Endor at 30 fps?

**R1034 averaged 26.74 fps in fleet combat.** The opening fight took 36.87 ms per frame. Two flights with the same executable and the original 804 pipelines took 37.02 and 36.71 ms. All three missed the 33.33 ms budget.

| RG CubeXX test | Flight fps | Fleet fps | Fleet frames late | Fleet 99th percentile | Longest fleet frame | Most late in a row | Slowest 60 fleet frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1030 Graphics timing enabled | 33.23 | 26.15 | 369 of 420 | 54.27 ms | 234.31 ms | 47 | 23.63 fps |
| R1032 Mapped texture uploads | 32.82 | 25.18 | 529 of 582 | 63.05 ms | 81.11 ms | 175 | 22.41 fps |
| R1034 Expanded graphics cache | 32.72 | 26.74 | 193 of 238 | 60.51 ms | 172.79 ms | 34 | 26.27 fps |

R1034 started with 44 additional pipeline records and 42 additional Dawn cache entries from earlier CubeXX runs. The game executable and 496 preloaded graphics programs stayed the same. The longest frame took 172.79 ms, including 129.70 ms of CPU time submitting graphics work. A program load report coincided with that frame. The flight added two more pipeline records and three Dawn entries. We cannot attribute the pause to a particular entry.

The opening encounter accounts for 222 of the 238 fleet frames in R1034. R1032 spent much longer in later combat. Its opening took 38.36 ms per frame, so the mapped uploads did not help there either. R1030 recorded one audio gap. R1032 and R1034 recorded none. All three finished without a dropped audio block. These are private measurements on the original RG CubeXX. The installed build is unchanged.

#### Do more cached pipelines prevent pauses at Endor?

**R1018 still paused three times during controlled flight.** The ten additional pipelines brought the startup total to 814. We kept the R992 game executable and all 804 earlier entries. All three pauses came outside the fleet sample, at 4,029 to 4,468 draws. They lasted 172 to 183 ms. The graphics submission thread used 122 to 123 ms of CPU time in each. The audio log recorded two gaps in one five-second window and zero dropped blocks. These numbers do not identify the cause of the pauses.

| RG CubeXX test | Flight fps | Fleet fps | Fleet frames late | Fleet 99th percentile | Longest fleet frame | Most late in a row | Slowest 60 fleet frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R1016 Smaller command loop | 33.80 | 26.25 | 285 of 326 | 59.09 ms | 68.13 ms | 64 | 25.28 fps |
| R1018 Ten extra pipelines | 33.51 | 26.51 | 426 of 495 | 53.46 ms | 66.45 ms | 75 | 24.49 fps |

The opening fleet fight is the closest comparison. It took 37.46 ms per frame in R1016 and 36.82 ms in R1018. The same executable as R1018 with the earlier cache took 37.02 and 36.71 ms in R992 and R996. We measured different amounts of later combat on each flight. In the final R1018 fleet segment, the game thread alone exceeded 33.33 ms on 212 of 240 frames. The installed build stays unchanged.

#### Does caching vertex array limits speed up Endor?

**R1010 still missed the 30 fps deadline on 289 of 348 fleet frames.** The original RG CubeXX averaged 33.54 fps over 6,877 controlled flight frames and 26.75 fps in the fleet fight. The slowest 60 consecutive fleet frames averaged 25.18 fps, with 59 late. The longest streak was 46 late frames. The 99th percentile was 56.32 ms and the longest frame took 63.53 ms. Audio had no gaps or dropped blocks.

| R1010 fleet segment | Frames | Average fps | Late frames |
| --- | ---: | ---: | ---: |
| Opening | 221 | 26.98 | 176 |
| Later in the flight | 127 | 26.36 | 113 |

The renderer reused the array bounds for immutable draw commands when the vertex layout matched. The last report counted 15,352,340 hits in 19,267,584 lookups. All 121,972 sampled checks agreed. The opening still took 37.07 ms per frame, compared with 37.02 and 36.71 ms for R992 and R996. Those runs reached only zero and ten later fleet frames, respectively, so the opening gives the closest comparison. We saw no speedup and left the installed build unchanged.

#### How consistent is the opening Endor fleet fight?

**The original RG CubeXX averaged about 27 fps both times.** We ran the same Rogue Leader program and replay twice with stereo sound. The full flight includes calmer sections. We count fleet frames from controlled flight with at least 8,000 draws.

| Run | Full flight | Opening fleet | Late in opening | All fleet frames | Late in fleet | Slowest 60 fleet frames | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R992 | 34.65 fps | 27.02 fps | 177 of 220 | 27.02 fps | 177 of 220 | 25.77 fps | 0 / 0 |
| R996 repeat | 35.04 fps | 27.24 fps | 175 of 221 | 27.15 fps | 185 of 231 | 26.35 fps | 0 / 0 |

R996 included ten more qualifying frames in a later engagement. All ten ran late. The longest streaks over the deadline were 32 frames in R992 and 62 in R996. During the first 160 fleet frames, texture copies averaged 350 KiB and 0.951 ms per frame in R992 and 346 KiB and 0.956 ms in R996. The repeated flight confirms similar copy costs. The 30 fps target remains open in both runs.

#### Why does Rogue Leader sometimes copy three times as much texture data?

A single frame during loading could look like live flight. That started texture tracking before the game had finished writing its data. The renderer then had to keep copying pages it could otherwise have reused throughout the battle.

On the original Anbernic RG CubeXX, we checked 28 private Endor flights. For each flight we averaged the amount copied and the time it took over the first 160 fleet frames with at least 8,000 draws, excluding loading. The table gives the median of those averages.

| Start of texture tracking | Flights | Copied per frame | Copy time per frame |
| --- | ---: | ---: | ---: |
| During loading | 13 | 1,038 KiB | 2.00 ms |
| During flight | 15 | 354 KiB | 0.92 ms |
| R992 after two consecutive flight frames | 1 | 350 KiB | 0.95 ms |

R992 ignored one isolated frame during loading. The renderer kept checking for writes and reused only pages that stayed unchanged. Copying returned to the normal range. **Fleet combat still fell below 30 fps.** The controls already had normal copy times, and the new build performed about the same in that fight.

| Private build | Full flight fps | Opening fleet fps | Late in the opening fight | Longest fleet frame | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: |
| R932 | 34.21 | 27.17 | 177 of 223 | 80.79 ms | 0 / 0 |
| R934 repeat | 33.94 | 27.08 | 179 of 221 | 66.83 ms | 0 / 0 |
| R992 | 34.65 | 27.02 | 177 of 220 | 57.51 ms | 0 / 0 |

In R992, 32 fleet frames in a row missed the deadline. The slowest 60 consecutive fleet frames averaged 25.77 fps. The longest frame anywhere in the flight was 190.99 ms. Only the opening engagement met the fleet test criteria in this run.

R988 tested prefetching object data and reached another engagement. It averaged 26.60 fps in the opening fight and 24.17 fps over 98 later frames. It also started tracking textures early. That complicates any comparison of the prefetch change. The public build is unchanged.

#### Why did we exclude Rogue Leader R982 from the Endor results?

R982 was designed to reuse the ranges of vertices needed by each draw. It had to match the original calculation on the first 1,024 hits before it could skip any work. The CubeXX flight ended before it reached that threshold. Every request took the original path, so that run cannot tell us whether reuse would help.

#### Did reducing graphics copies help in the Endor fleet battle?

R978 let the graphics worker read complete draw commands directly where their inputs stayed fixed. The opening battle averaged **26.56 fps** with 197 of 223 frames late. The controls averaged 27.17 and 27.08 fps. Later encounters averaged 25.38 fps across 60 frames and 23.95 fps across 41 frames. The slowest consecutive 60 frames across all encounters averaged 25.12 fps.

The game still had to preserve the memory behind those commands. In the opening encounter R978 copied 1,023 KiB per frame for that purpose, compared with about 344 KiB on both controls. The different volume complicates comparisons. All 2,560 completed command checks matched through the last report. No audio gaps or dropped blocks were reported.

**Could the graphics worker help with the remaining copy?** In R980 the worker took roughly half of the snapshot bytes. Both threads finished before the game resumed. At first contact the snapshot took 2.08 ms for 1,023 KiB per frame. That fight averaged 26.36 fps, with 192 of 222 frames late. The longer later battle averaged 25.27 fps across 366 frames. A separate encounter supplied just one qualifying interval. The slowest continuous 60 frames averaged 22.53 fps, with 59 late. No audio gaps or dropped blocks were reported. Both experiments remain outside the player builds.

#### Did a separate audio thread help the fleet battle?

**No.** The first fleet encounter ran at **26.06 fps** with the audio helper, below **27.17** and **27.08 fps** on the two control runs. R974 moved 1,405,633 of 4,570,644 groups of volume adjustments to another core through the last report. A separate ARM test compared 13,296 voices across 2,048 command lists. The audio output and game memory matched the original mixer byte for byte. On the handheld, the slowest 60 frames still averaged **24.34 fps**, with 55 late. The game thread used 32.38 ms of CPU time per frame in that stretch and spent another 6.68 ms waiting for the graphics worker.

R972 let the graphics queue collect up to 32 draws when the previous batch was still outstanding. The first fleet encounter ran at **26.46 fps**. The two later groups ran at 25.46 and 23.70 fps. The amount of later combat varies across runs, so the opening encounter gives a more consistent comparison.

**Did a faster memory copy help?** R976 used streaming stores when copying graphics data for the next frame. Its **27.10 fps** in the opening battle fell between the two control runs. All three copied about 344 KiB per fleet frame. The copy took 0.89 ms in R976, compared with 0.88 and 0.96 ms in the controls. All 1,278 sampled comparisons through the last report matched. Only the opening battle had enough draws to qualify in any of those three runs. None of these changes are in the installed build.

#### Did moving the Endor graphics worker to another core help?

**The opening fight still averaged about 26.5 fps.** R970 swapped the graphics worker and the command queue worker within the game. The main and rendering threads stayed in place. The 224 fleet frames in the opening encounter averaged 26.51 fps, with 198 late. R966 averaged 26.89 fps over 220 such frames. Only ten frames met the fleet threshold in the later encounter on R970, so that encounter is too short for a comparison.

The opening fight spent 3.63 ms per frame waiting for the graphics worker, up from 3.37 ms in R966. In the slowest 60 consecutive frames, R970 averaged 25.60 fps. The game thread used 31.30 ms of CPU time and waited 4.75 ms for the graphics worker per frame. We checked all 12,711 worker timing records. The experiment leaves system settings alone.

R968 changed how the mixer applies volume to each audio channel. The ARM checks matched the earlier mixer for all 65,536 gain settings at 16 sample values, 3.2 million changing samples and 2,048 complete lists of sound commands. The first fight averaged 27.04 fps and the next averaged 25.79. In the slowest 60 frames the game thread used 29.98 ms of CPU time per frame and waited 5.93 ms for the graphics worker. Of those 60 frames, 45 missed the deadline.

Neither change is in the installed build.

#### Does CPU scheduling explain the Endor stalls?

**It contributes, but it cannot explain the whole slowdown.** R966 measured the time the graphics worker spent ready to run while the game waited for it. All 12,431 wait samples across 2,909 qualifying frames had valid readings. The flight averaged 34.08 fps. During fleet combat, 288 of 337 frames missed the 30 fps deadline.

In 85 fleet frames the worker spent over 1 ms off CPU during the waits. All 85 also showed more than 1 ms of scheduling delay. Linux can account for time spent waiting before the probe started. In 21 frames the measured scheduling delay exceeded the worker's off-CPU time by over 1 ms. Treat the overlap as evidence of contention. Subtracting those counters from the display interval would overstate the potential gain.

The first encounter averaged 26.89 fps across 220 fleet frames. The game thread used 31.33 ms of CPU time per frame. In the next encounter, 114 of 117 frames were late at 25.57 fps. Game-thread CPU time climbed to 34.76 ms per frame while waits for graphics fell from 3.37 to 2.92 ms. The later fight needs cheaper game-thread work even if scheduling improves. The test did not change thread placement or any player setting.

#### How much of the Endor graphics wait is CPU work?

The answer changes across the battle. **R964 averaged 26.26 fps in fleet combat.** The full flight averaged 33.61 fps. Only 32 of 319 fleet frames met the 30 fps deadline and at most two in a row did. R964 adds timing probes to the R932 renderer. Player builds are unchanged.

In the first encounter, the game spent **4.21 ms per frame waiting for the graphics worker** across 224 fleet frames. During those waits the worker used 2.75 ms of CPU time. In the slowest 60 consecutive frames, the wait grew to 5.58 ms while worker CPU stayed near 2.69 ms. The difference includes time the worker could be blocked or waiting to run. These clocks alone cannot distinguish the two.

In that stretch, frames averaged 38.90 ms and the game thread used 31.39 ms of CPU time. Of 164 rolling 60-frame windows in the first encounter, all took over two seconds on screen. In 35 the game thread itself used over two CPU seconds. The second encounter fell to 25.55 fps across 95 qualifying frames even though waits dropped to 2.40 ms and worker CPU during those waits to 1.92 ms.

The next test needs to separate graphics work from scheduling delays and look at game-thread costs later in the fight. The threads run concurrently, so adding their CPU times would double-count overlap. All 319 fleet frames had valid worker clocks.

#### Did decoding audio in pairs improve the Endor fleet battle?

**No measurable gain.** In R962, all 3,327 live comparisons with the previous decoder matched across 5,767,168 reported blocks. The flight averaged 32.47 fps, but fleet combat averaged **25.98 fps**. Of 320 fleet frames, 289 took longer than 1/30 second. The longest stretch that met the deadline lasted two frames.

The flight crossed the fleet threshold in three fights. The opening battle averaged 26.38 fps with 194 of 221 frames late. A later fight averaged 25.19 fps with 93 of 97 late, and another contributed just two frames, both late. R932 and R934 reached that threshold only in the opening fight.

Comparing only the opening fight, we matched 31 groups by draw count in steps of 25 and weighted each by the smallest sample, for 146 frames per test. Frame times averaged 36.58 ms in R932, 36.74 ms in R934 and 37.59 ms in R962. The audio change stays out of the player build.

#### How much of the later slowdown comes from sound?

At similar draw counts, the game thread in R956 used **5.97 ms more CPU time per frame** in the later battle. Three audio routines accounted for an estimated 2.26 ms of that increase.

| Game thread work | First fight | Later fight | Increase |
| --- | ---: | ---: | ---: |
| Audio command builder | 0.50 ms | 1.12 ms | 0.62 ms |
| DSP processing | 1.11 ms | 1.92 ms | 0.81 ms |
| Resampling | 0.43 ms | 1.26 ms | 0.83 ms |
| Other game thread work | 32.30 ms | 36.01 ms | 3.71 ms |
| Total | 34.33 ms | 40.31 ms | 5.97 ms |

We grouped fleet frames in bands of 25 draw calls. The fights shared 19 bands. Each band had the weight of the smaller sample, for a total weight of 51 frames per fight. The estimates use CPU samples from the two phases that contain these routines. Other work can include audio calls outside the three named routines. We rounded each value independently.

Across all 89 later fleet frames, the rest of the game thread still exceeded 33.33 ms on 87 frames after subtracting those estimates. These measurements help identify where to work. They do not predict how much faster a change will run.

#### Why do the opening and later Endor fights need different fixes?

**In the opening fight, the game thread spent about 6 ms per frame off the CPU.** In the last R950 encounter that fell to 2.06 ms, but game work alone took 38.26 ms per frame. That exceeds the 33.33 ms budget before any waiting.

| Endor encounter | Frames | Display interval | Game thread CPU | Time off CPU | Off CPU during drawing | 60-frame spans over 2 s of game CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R932 Opening | 223 | 36.81 ms | 30.92 ms | 5.80 ms | 3.74 ms | 0 of 163 |
| R934 Opening repeat | 221 | 36.93 ms | 30.80 ms | 6.04 ms | 4.28 ms | 0 of 161 |
| R950 Opening | 223 | 36.83 ms | 30.90 ms | 5.83 ms | 4.15 ms | 0 of 163 |
| R950 Next encounter | 110 | 37.03 ms | 33.27 ms | 3.81 ms | 3.25 ms | 14 of 14 |
| R950 Last encounter | 359 | 40.32 ms | 38.26 ms | 2.06 ms | 1.82 ms | 300 of 300 |

Every continuous 60-frame span in this table took more than two seconds to display. The spans overlap and restart at gaps in fleet combat. We subtract the game thread's CPU time from elapsed time between the same two game events. The result includes time waiting for other work and time the operating system gave another thread. These measurements alone cannot separate the two. The display clock uses its own timestamps.

#### How did the individual flight tests compare?

| RG CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R932 Eight vertices per scan | 34.21 | 27.17 | 177 of 223 | 54.62 ms | 80.79 ms | 48 | 43 | 0 / 0 |
| R934 Same R932 build repeated | 33.94 | 27.08 | 179 of 221 | 55.10 ms | 66.83 ms | 77 | 54 | 0 / 0 |
| R956 Measure four stages | 32.13 | 25.12 | 286 of 307 | 62.11 ms | 69.18 ms | 89 | 60 | 1 / 0 |
| R958 Four audio samples per filter pass | 32.57 | 26.28 | 215 of 244 | 62.75 ms | 67.34 ms | 51 | 56 | 0 / 0 |
| R960 R932 with ten more pipelines preloaded | 34.17 | 26.56 | 187 of 220 | 55.50 ms | 63.40 ms | 65 | 59 | 0 / 0 |
| R962 Decode partial audio blocks in pairs | 32.47 | 25.98 | 289 of 320 | 53.86 ms | 62.27 ms | 70 | 53 | 0 / 0 |
| R964 Measure worker CPU time during waits | 33.61 | 26.26 | 287 of 319 | 56.05 ms | 70.23 ms | 44 | 55 | 0 / 0 |
| R966 Measure worker scheduling delays | 34.08 | 26.41 | 288 of 337 | 57.75 ms | 69.92 ms | 65 | 60 | 0 / 0 |
| R968 Second audio gain ramp | 32.87 | 26.57 | 304 of 349 | 53.93 ms | 63.26 ms | 51 | 45 | 0 / 0 |
| R970 Swap the graphics and FIFO worker cores | 32.75 | 26.48 | 208 of 234 | 58.31 ms | 72.47 ms | 71 | 51 | 0 / 0 |
| R972 Adjust graphics queue batches | 31.67 | 25.69 | 405 of 442 | 58.51 ms | 68.22 ms | 121 | 59 | 0 / 0 |
| R974 Separate audio mixing thread | 32.98 | 25.74 | 261 of 282 | 56.53 ms | 71.27 ms | 65 | 55 | 0 / 0 |
| R976 Streaming stores for graphics snapshots | 34.23 | 27.10 | 175 of 221 | 57.68 ms | 63.83 ms | 84 | 48 | 0 / 0 |
| R978 Direct reads of immutable draw data | 33.22 | 25.98 | 295 of 324 | 58.39 ms | 69.77 ms | 87 | 56 | 0 / 0 |
| R980 Share snapshot copies with the graphics worker | 33.29 | 25.67 | 547 of 589 | 64.46 ms | 87.98 ms | 69 | 59 | 0 / 0 |

We counted frames under player control with at least 8,000 draw commands. The p99 column gives the time within which 99% of those frames finished. We compared the first and later fights in R956 in 19 shared groups of 25 draws, each weighted by its smaller frame count. The total weight was 51. Both groups averaged about 8,980 draws per frame.

| Time per matched frame | Opening fight | Later fight |
| --- | ---: | ---: |
| Display interval | 38.49 ms | 42.87 ms |
| Game thread CPU | 34.33 ms | 40.31 ms |
| Preparation | 21.28 ms | 24.31 ms |
| Graphics synchronization | 1.90 ms | 1.54 ms |
| Display copy | 0.36 ms | 0.31 ms |
| Game work after the copy | 9.79 ms | 13.21 ms |

The last four rows break down most of the game thread's CPU time. Preparation and work after the copy both grew. Samples put about 1.64 ms of the increase in sound processing and resampling across those two stages. Collision checks also cost more after the copy. Sampling estimates how the time divides among routines. The timings themselves come from thread clocks.

The slowest 60 fleet frames took 2.67 seconds to display. The game thread alone used 2.44 seconds of CPU time. A separate 227.33 ms hitch occurred at 6,810 draws, outside the fleet sample. The submission thread used 167.57 ms of CPU time during that frame.

**Large hitches outside fleet combat.** Across 15 development flights through R958, the submission thread used more than 80 ms on 17 of 101,350 frames under player control. All 17 occurred below the fleet threshold. A graphics program status message appeared between the previous and current submission records for 13 of them. These messages are rate limited and include cumulative counts, so they cannot establish which operation caused the delay.

**Does preloading more graphics pipelines prevent hitches?** R958 first used ten additional pipelines across eight frames. In five of those frames the submission thread spent over 100 ms on the CPU. Only one of the five happened during player control. That frame lasted 160.69 ms, including 114.06 ms of submission CPU time.

R960 used the R932 executable and the same graphics programs. We kept all 804 existing entries and preloaded those ten additional pipelines. The longest frame under player control was 67.35 ms across 6,805 frames. Neither R960 nor the original R934 repeat had any player frames over 80 ms. R932 had two. This is too little evidence to attribute the difference to preloading.

All three flights reached the fleet threshold only in the opening battle. Comparing 31 shared groups of 25 draws with total weight 140, R960 took 37.68 ms per frame versus 36.60 and 36.66 ms for R932 and R934. Preloading showed no improvement in sustained fleet performance. The cooling system reported a nonzero state in three of 58 R960 checks, with the same sampled CPU and GPU frequencies throughout.

**Can audio work be reduced without losing samples?** R958 processed four variable-rate samples together. On the emulated Cortex-A53 it reproduced 7,391,648 reference samples and the game memory from 2,048 sound command lists. On the CubeXX it took the new path for 5,413,875 of 6,029,312 blocks through the last report, with 3,155 checks passing. The flight had no recorded audio gaps or drops.

The opening fight averaged 26.62 fps in R958. We compared that fight with two flights using the original filter in 33 shared draw count groups. Applying the same weights gave 37.20 ms per frame in R958 versus 36.53 and 36.98 ms in R932 and R934. All 22 later fleet frames in R958 missed the deadline. We kept the original filter.

These are private development tests. The installed build is unchanged.

### Why does Rogue Leader slow down later in the Endor fleet battle?

**The opening battle averaged 27.15 fps in R950. Its later fleet encounters averaged 25.29 fps.** The slowest 60 consecutive fleet frames averaged **22.72 fps**. All 60 missed the deadline, with the game thread alone using 41.42 ms per frame. A steady 30 fps allows 33.33 ms.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R932 Eight vertices per scan | 34.21 | 27.17 | 177 of 223 | 54.62 ms | 80.79 ms | 48 | 43 | 0 / 0 |
| R934 Same R932 build repeated | 33.94 | 27.08 | 179 of 221 | 55.10 ms | 66.83 ms | 77 | 54 | 0 / 0 |
| R944 Single render target lookup | 34.13 | 26.95 | 202 of 235 | 52.12 ms | 67.01 ms | 87 | 59 | 0 / 0 |
| R946 Exact texture record directory | 35.42 | 26.68 | 274 of 315 | 53.35 ms | 67.30 ms | 66 | 60 | 1 / 0 |
| R950 Single instruction for direct 16-bit byte swaps | 33.23 | 25.86 | 627 of 692 | 56.19 ms | 64.87 ms | 150 | 60 | 0 / 0 |
| R952 R932 with queue timing enabled | 33.55 | 26.94 | 176 of 220 | 56.60 ms | 63.41 ms | 28 | 52 | 0 / 0 |
| R954 Finish commands when the worker is parked | 33.35 | 26.37 | 298 of 340 | 54.89 ms | 60.65 ms | 58 | 57 | 3 / 0 |

We timed player-controlled flight on the original RG CubeXX with sound enabled. Fleet combat includes frames with at least 8,000 draws. The streak and slowest 60 restart at any break in the fleet sequence. The audio columns count gaps and drops in the game's flight reports. R934 repeated the R932 executable. R944, R946 and R950 each changed one part of R932. R952 added queue timing to R932. Its timings include the cost of recording those measurements.

**Why is the full battle slower?** Neither control run encountered more fleet frames after the opening fight. R950 encountered 469 more. We matched the first and last encounters in R950 using 35 shared bands of 25 draws, weighting each band by its smaller sample for a total weight of 120. At about 8,677 draws per frame, game thread CPU time rose from 30.77 to 38.65 ms. Of that increase, 4.31 ms came in the part of the frame that includes work deferred until after the display copy. The time waiting for graphics commands fell from 3.40 to 1.60 ms. The scenes still differed.

**Did faster lookups help at first contact?** R932, R934, R944, R946 and R950 shared 28 draw count bands in the opening battle, with a total weight of 138. The two control runs took 36.70 and 36.77 ms per frame. The three experiments took 37.15, 36.51 and 36.74 ms. None held 30 fps.

R944 ruled out 1,704,113 render target matches through the last report. R946 found 1,282,833 texture records directly. Its flight log recorded one audio gap. R950 used one ARM instruction for byte reversal after certain 16-bit reads. All 110,583 visibility checks in R950 matched.

**Could the game thread help a sleeping graphics worker?** In R952 we found 13 waits for completion with at least 64 KiB pending, a sleep flag at both observations and no change in the completed position between them. The median wait was 5.82 ms. The flag alone cannot tell us exactly when the worker ran.

R954 let the game thread finish queued work if the graphics worker was parked. It did so in only 9 of 340 fleet frames. In a separate comparison of the opening fight, R932, R934 and R954 shared 32 bands of 25 draws with a total weight of 153. The controls took 36.60 and 36.67 ms per frame. R954 took 36.90 ms. It recorded three audio gaps during flight. Later in the battle **118 of 121 fleet frames** were late. We kept the player build unchanged.

### Did reusing vertex checks smooth out the Endor fleet battle on the RG CubeXX?

**The two repeat flights each averaged 27.08 fps in fleet combat.** Neither method for reusing vertex checks improved the opening fight. A separate change to frame setup reached **26.99 fps** in the battle, with 182 of 222 frames late. The installed player build stays unchanged.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R912 Extended compiler profile | 32.87 | 26.36 | 258 of 306 | 54.38 ms | 58.05 ms | 50 | 58 | 0 / 0 |
| R936 Same R912 build repeated | 32.89 | 27.08 | 177 of 220 | 53.43 ms | 75.99 ms | 22 | 53 | 0 / 0 |
| R932 Eight vertices per scan | 34.21 | 27.17 | 177 of 223 | 54.62 ms | 80.79 ms | 48 | 43 | 0 / 0 |
| R934 Same R932 build repeated | 33.94 | 27.08 | 179 of 221 | 55.10 ms | 66.83 ms | 77 | 54 | 0 / 0 |
| R938 Retain vector results from R932 | 32.34 | 24.74 | 417 of 445 | 54.42 ms | 65.67 ms | 113 | 60 | 1 / 0 |
| R940 Retain scalar results from R932 | 34.40 | 26.46 | 192 of 221 | 59.28 ms | 70.92 ms | 101 | 60 | 0 / 0 |
| R942 Check for an open frame at command entry | 33.22 | 26.99 | 182 of 222 | 64.71 ms | 65.70 ms | 32 | 56 | 0 / 0 |

Each row covers a controlled Endor flight with the same graphics settings and sound enabled. R936 repeated the R912 executable. R934 repeated R932, which scans eight vertices at a time in a common format. We counted frames with at least 8,000 draws as fleet combat. A late frame took longer than 1/30 second. We measured the longest late streak and the slowest 60 consecutive frames within continuous stretches of fleet combat.

**How much did the battle vary?** R938 encountered another 225 fleet frames later in the flight. All were late, averaging 23.31 fps. R940 had just one later fleet frame. To compare the same fight we grouped the first engagement by draw count in bands of 25. All seven runs shared 26 bands. We weighted each band by its smallest sample, for a total weight of 101. R932 and its repeat averaged 36.60 and 36.55 ms per frame. R938 and R940 took 38.25 and 37.55 ms. The target is 33.33 ms.

**Did the graphics worker finish sooner?** R938 and R940 remembered the largest vertex index in a block of immutable commands. R938 saved the results for groups of fields and R940 saved them individually. R940 skipped 441.8 million index comparisons through the last report. All 19,910 checks against the original calculation passed. Yet in the matched opening fight, the game waited 5.83 ms per frame for graphics commands to finish, up from 3.53 and 3.85 ms in the two runs with the original scan.

**What changed with frame setup?** R942 checked whether a frame was already open before calling the setup function for each graphics command. In the matched fight, the graphics wait fell to 3.12 ms but game thread CPU time rose to 31.04 ms from 30.64 and 30.52 ms. The resulting frame time was 36.97 ms. All 107,511 sampled visibility decisions matched the reference.

R942 had no recorded audio gaps or drops. The longest of its 6,808 controlled frames took 65.70 ms. All 160 overlapping sequences of 60 consecutive fleet frames took more than two seconds. The slowest averaged 26.01 fps. The CPU cooling state was active at five of 58 sample points. All 58 clock readings were 1,512 MHz for the CPU and 696 MHz for the GPU. They cannot rule out changes between readings.

### Can a faster vertex scan keep Rogue Leader at 30 fps during the Endor fleet battle?

**Rogue Leader averaged 27.17 fps in fleet combat and 34.21 fps across the Endor flight.** R932 checked eight vertices at once in a common ten-byte format. Of 223 fleet frames, 177 took longer than the 30 fps budget. The flight had no recorded audio gaps or drops.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R878 Early handoff reference | 32.72 | 26.28 | 225 of 269 | 59.43 ms | 82.12 ms | 38 | 52 | 0 / 0 |
| R912 Extended compiler profile | 32.87 | 26.36 | 258 of 306 | 54.38 ms | 58.05 ms | 50 | 58 | 0 / 0 |
| R922 Grouped word reads with new profile | 32.22 | 26.71 | 187 of 219 | 54.60 ms | 64.79 ms | 47 | 59 | 0 / 0 |
| R924 Grouped reads and extended profile | 33.50 | 25.68 | 285 of 316 | 57.08 ms | 62.87 ms | 79 | 60 | 0 / 0 |
| R930 Reuse vertex formats and index order | 32.61 | 26.20 | 236 of 266 | 58.02 ms | 65.98 ms | 41 | 56 | 0 / 0 |
| R932 Scan eight vertices at once | 34.21 | 27.17 | 177 of 223 | 54.62 ms | 80.79 ms | 48 | 43 | 0 / 0 |

The original RG CubeXX ran the same controls with the same graphics settings and 496 prepared programs. Flight covers player control. Fleet counts frames with at least 8,000 draws before batching. A late frame took more than 1/30 second between display returns. The p99 column shows the time within which 99% of fleet frames finished.

**Did the new scan help with comparable work?** All of R932's fleet frames came from the first engagement. In that encounter R912 averaged 26.95 fps and R930 averaged 26.52 fps. R912 and R930 crossed the fleet threshold again later. To compare the first engagement, we matched 25 groups of similar draw counts across all six runs. Each group spanned 25 draw counts, weighted by the smallest sample in the group, for a total weight of 114. Frame times were 36.787 ms in R912, 36.695 ms in R930 and 36.687 ms in R932. The small differences need another run.

R924 combined grouped memory reads and an extended compiler profile. R930 kept the layout when the vertex format stayed the same. It reused the previous layout on 98.5% of lookups. R932 used R912 as its base and tested the wider scan separately. Its last report covered 2,555,904 eligible draws, with 15,155 checks against the original index calculation. All 99,319 sampled visibility decisions agreed with the reference.

**How steady was R932?** All 163 overlapping sequences of 60 fleet frames took longer than two seconds. None required two full seconds of CPU time on either the game thread or the submission thread alone. The slowest stretch averaged 26.35 fps. The longest frame in the whole flight came outside fleet combat and lasted 161.72 ms. The submission thread used 111.62 ms of CPU time in that frame.

**Where is the game waiting?** In a separate diagnostic flight, R928 measured the graphics worker in all 266 fleet frames. The game thread waited an average of 4.31 ms per frame, including 2.34 ms for draws to finish and 1.97 ms at framebuffer copies. Of 1,258 waits, 439 began with at least 64 KiB in the command queue. These accounted for 76% of the total wait time.

Of 231 late frames in that flight, 159 used less than 33.33 ms of game thread CPU time. The other 72 already exceeded that budget on the game thread alone. We need to address both delays. These measurements include diagnostic overhead and are excluded from the speed comparison.

The CPU cooling state was active at four sampling points in R932. The CPU and GPU clocks read 1,512 MHz and 696 MHz at all 58 checks. The readings cannot rule out changes between samples. The installed player build is unchanged.

### Do grouped memory reads help Rogue Leader in the Endor fleet battle?

**R922 averaged 26.71 fps in the fleet battle and 32.22 fps during player control.** Every dense frame in this run came from the first engagement. R912 averaged 26.95 fps in that same engagement and encountered another 86 dense frames later. The difference in later combat makes the fleet averages hard to compare.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R878 Early handoff reference | 32.72 | 26.28 | 225 of 269 | 59.43 ms | 82.12 ms | 38 | 52 | 0 / 0 |
| R912 Extended compiler profile | 32.87 | 26.36 | 258 of 306 | 54.38 ms | 58.05 ms | 50 | 58 | 0 / 0 |
| R916 Preserve registers for memory calls | 32.67 | 26.01 | 357 of 393 | 60.22 ms | 66.44 ms | 70 | 60 | 0 / 0 |
| R922 Grouped word reads with new profile | 32.22 | 26.71 | 187 of 219 | 54.60 ms | 64.79 ms | 47 | 59 | 0 / 0 |

The RG CubeXX ran the same control sequence with the same graphics and sound settings and 804 preloaded graphics pipelines. Fleet frames contain at least 8,000 draws before batching. A late frame took more than 1/30 second. The p99 column gives the time within which 99% of fleet frames finished. The audio counters cover the full flight.

R922 groups 669 word reads into 328 sequences of two to four words across 13 modules. If the entire range lies in main memory the game checks it once. Otherwise each read follows the original path in order. We also rebuilt the compiler profile from 112 consecutive fleet intervals in a separate recording. That recording had one audio gap. We excluded it from the speed comparison. R922 matched all 99,319 sampled visibility checks.

**How did the first engagement compare?** We grouped fleet frames into bands of 25 draws, weighting each of the 29 shared bands by its smallest sample count across the four runs. The total weight was 147. Mean frame times were 37.84 ms for R878, 37.16 ms for R912, 37.58 ms for R916 and 37.34 ms for R922. R922 used 32.38 ms of game thread CPU time per matched frame compared with 31.07 ms for R912.

**Where does the game fall behind?** In R922 the 47 frames with at least 9,000 draws averaged 25.72 fps. Of those, 45 arrived late and 38 took more than 33.33 ms on the game thread alone. Across the fleet encounter, every one of the 159 overlapping groups of 60 consecutive frames took longer than two seconds to display. Game thread CPU time alone exceeded two seconds in 57 groups. The slowest group took 2.329 seconds to display and 2.033 seconds on the game thread, including 1.369 seconds of draw work.

The six frames over 80 ms during player control all occurred later in the flight, outside the fleet sample. The two longest took 164.87 and 167.36 ms. Their graphics submission thread used 118.37 and 114.69 ms of CPU time respectively. Those hitches need a separate check. We kept the installed build unchanged.

### Does changing memory calls help Rogue Leader in the Endor fleet battle?

**Two RG CubeXX flights averaged 32.67 and 33.21 fps overall. Both fell to about 26 fps against the fleet.** The second build missed fewer frames in a row, but it encountered only 44 dense frames after the first engagement. The first build encountered 173. We kept the installed player build unchanged.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R878 Early handoff | 32.72 | 26.28 | 225 of 269 | 59.43 ms | 82.12 ms | 38 | 52 | 0 / 0 |
| R912 Extended compiler profile | 32.87 | 26.36 | 258 of 306 | 54.38 ms | 58.05 ms | 50 | 58 | 0 / 0 |
| R916 Preserve registers for memory calls | 32.67 | 26.01 | 357 of 393 | 60.22 ms | 66.44 ms | 70 | 60 | 0 / 0 |
| R918 Both changes | 33.21 | 26.00 | 231 of 264 | 58.79 ms | 63.64 ms | 36 | 56 | 0 / 0 |

R916 changed which CPU registers the game saves around uncommon memory accesses. Across 13 modules, machine code shrank by 6.36%. The game still performs the same memory reads and writes. R918 also uses the R912 compiler profile in 16 more modules. All four tests used the same controls, graphics and sound settings and 804 preloaded graphics pipelines.

Fleet frames have at least 8,000 draws before batching. A late frame takes longer than 1/30 second. The p99 column gives the time within which 99% of fleet frames finished. The sound counters cover the entire flight.

**The first engagement was the closest comparison.** It contained 220 fleet frames in each new run. Both missed 188 deadlines. We grouped frames from that encounter into bands of 25 draws, weighting each band by the smallest sample across the four flights. The 29 shared bands had a combined weight of 153. Mean frame times were 37.71 ms for R878, 37.05 ms for R912, 37.57 ms for R916 and 37.87 ms for R918. Neither new build beat R912 here.

The bottleneck changed later in the flight. During the opening encounter in R918, the main thread used more than 33.33 ms of CPU time on 66 of 220 fleet frames. Later, it exceeded that budget on 42 of 44 fleet frames. R916 showed a similar shift from 69 of 220 to 171 of 173. Speeding up the graphics queue alone would still leave most of those later frames over budget.

### Can an expanded compiler profile keep Rogue Leader at 30 fps in the Endor fleet battle?

**R912 and R914 averaged 26.36 and 24.94 fps in the fleet battle.** Both averaged over 32 fps across the whole flight. All four tests used the same flight controls, audio, graphics settings and 804 preloaded pipelines on one Anbernic RG CubeXX. The player build stays unchanged.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R878 Early handoff | 32.72 | 26.28 | 225 of 269 | 59.43 ms | 82.12 ms | 38 | 52 | 0 / 0 |
| R912 Extended compiler profile | 32.87 | 26.36 | 258 of 306 | 54.38 ms | 58.05 ms | 50 | 58 | 0 / 0 |
| R894 Untouched texture pages | 33.65 | 26.67 | 272 of 310 | 52.66 ms | 63.55 ms | 96 | 60 | 2 / 0 |
| R914 Extended profile and untouched pages | 33.47 | 24.94 | 591 of 634 | 56.54 ms | 74.44 ms | 163 | 60 | 0 / 0 |

R912 adds profile data to 16 more game modules in R878. The profile came from 112 consecutive fleet intervals. R914 applies the same change to R894, which reuses texture pages that have stayed unchanged. The compiler changed the sizes of 802 of the 1,237 functions checked in each build.

We count fleet frames with at least 8,000 draws before batching. Late frames take longer than 1/30 second. Fleet p99 is the time within which 99% of fleet frames finished. Audio gap and drop counts cover the whole flight.

The first encounter was similar across all four runs. It included 219 to 223 fleet frames per flight, averaging 26.59 fps in R878, 26.94 in R912, 26.74 in R894 and 26.73 in R914. Later encounters varied considerably. R914 recorded 411 fleet frames after that first encounter, compared with 86 in R912. Of those 411 frames, 402 were late.

We compared the first encounter in bands of 25 draws. We weighted each of the 27 shared bands by its smallest sample count across the four flights, for a total weight of 127. The extra profile reduced game thread CPU time from 32.38 to 31.10 ms per frame in the first pair and from 32.25 to 30.91 ms in the second. The time between displayed frames moved from 37.22 to 36.84 ms in the first pair and from 37.64 to 37.76 ms in the second. Neither pair reached the 33.33 ms target.

In R914 the slowest 60 consecutive fleet frames took **2.70 seconds**. The game thread used 2.51 seconds of CPU time during the corresponding work, including 1.61 seconds preparing draws. At 30 fps, 60 frames have a total budget of 2 seconds.

### Does changing the code layout keep Rogue Leader at 30 fps in the Endor fleet battle?

**R910 averaged 32.64 fps across the flight and 25.48 fps in the fleet battle.** It missed 365 of 392 fleet deadlines, including 63 in a row. We kept the existing player build.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R878 Early handoff reference | 32.72 | 26.28 | 225 of 269 | 59.43 ms | 82.12 ms | 38 | 52 | 0 / 0 |
| R904 Vector math and box tests | 31.60 | 26.29 | 200 of 232 | 59.14 ms | 61.10 ms | 56 | 59 | 0 / 0 |
| R906 Reuse vector results | 31.18 | 25.90 | 210 of 235 | 58.71 ms | 61.43 ms | 55 | 55 | 1 / 0 |
| R908 Inline child box tests | 33.32 | 25.05 | 366 of 396 | 59.36 ms | 66.39 ms | 74 | 60 | 0 / 0 |
| R910 Profile-guided branch layout | 32.64 | 25.48 | 365 of 392 | 59.43 ms | 62.50 ms | 63 | 53 | 0 / 0 |

All five flights used the same controls, graphics settings, audio settings and 804 preloaded pipelines. Fleet frames have at least 8,000 draws before batching. A frame is late if it takes longer than 1/30 second. Fleet p99 is the time within which 99% of those frames finished. The audio counts cover the full flight.

R906 and R908 tested separate changes to R904. R906 reused about 77% of normalization results after checking the inputs. It logged one audio gap. R908 moved the collision test into the function that visits each child box. Only 1,059,250 of 12,126,006 direct tests took the simpler path for a segment with zero radius. Both runs were slower than R904 in the fleet sample.

R910 started from R878. We used a recorded fleet profile to place frequently executed instructions closer together. The code changed in 812 of the 1,095 translated game functions we inspected. The game thread averaged 34.81 ms of CPU time per fleet frame, already over the 33.33 ms budget.

Only 12 exact draw counts occurred in all five tests. R910 looked faster in this small sample. Grouping frames in bands of 25 draws covered 31 groups with a combined weight of 152. We used the smallest count per band across the five runs. R878 averaged 37.52 ms and R910 averaged 38.86 ms in this comparison. The change showed no consistent gain.

### Do faster vector and collision checks keep Rogue Leader at 30 fps at Endor?

**Both flights averaged over 30 fps, but the fleet battle averaged 26.23 and 26.29 fps.** In R904, 200 of 232 fleet frames took longer than 1/30 second. The game missed 56 deadlines in a row. We kept the usual player build.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R878 Early handoff reference | 32.72 | 26.28 | 225 of 269 | 59.43 ms | 82.12 ms | 38 | 52 | 0 / 0 |
| R902 Vector math | 32.19 | 26.23 | 622 of 659 | 55.46 ms | 74.02 ms | 90 | 58 | 0 / 0 |
| R904 Vector math and collision checks | 31.60 | 26.29 | 200 of 232 | 59.14 ms | 61.10 ms | 56 | 59 | 0 / 0 |

R902 checked whether another step in the vector length calculation would change any bits. When the result was already stable, it stopped. R904 also simplified the checks for where a line meets a collision box. The last periodic reports recorded 19,905 vector checks in R902, 19,541 in R904 and 11,455 collision checks in R904 against the original calculations. All sampled results matched. The tests kept the original rendering settings and used the same cached graphics programs.

The fleet sample includes frames with at least 8,000 draws. Fleet p99 is the time within which 99% of those frames finished. The last two columns count late frames in the slowest 60 consecutive fleet frames and audio events across the entire flight. Combat varied between runs. Even when we compared frames with exactly the same number of draws, the mean intervals were 37.82 ms for R878, 38.16 ms for R902 and 38.02 ms for R904. That small sample covered 35 shared draw counts and showed no clear gain.

### Can reusing command lengths keep Rogue Leader at 30 fps in the Endor fleet battle?

**Both tests dipped below 30 fps in the Endor fleet battle on the RG CubeXX.** R896 and R900 reused command lengths for protected display lists that used just one vertex format and left the format registers unchanged. The renderer received every original command. Full processing confirmed 14,718 sampled decisions in R896 and 14,835 in R900. The player build stays unchanged.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R878 Early handoff reference | 32.72 | 26.28 | 225 of 269 | 59.43 ms | 82.12 ms | 38 | 52 | 0 / 0 |
| R890 Wider core selection | 31.84 | 25.34 | 466 of 494 | 62.28 ms | 69.41 ms | 93 | 60 | 0 / 0 |
| R894 Earlier page tracking | 33.65 | 26.67 | 272 of 310 | 52.66 ms | 63.55 ms | 96 | 60 | 2 / 0 |
| R896 Reuse command lengths | 31.61 | 25.51 | 317 of 344 | 57.25 ms | 71.00 ms | 34 | 59 | 1 / 0 |
| R900 Page tracking and command lengths | 31.78 | 25.49 | 409 of 440 | 56.85 ms | 64.35 ms | 69 | 60 | 0 / 0 |

The fleet sample covers frames with at least 8,000 draws. A late frame took longer than 1/30 second. The slowest 60 column counts late frames in the slowest stretch of 60 consecutive fleet frames. Audio counts cover the whole flight. All runs used the same cached graphics programs.

R896 copied 993 KiB of graphics data per fleet frame, compared with 324 KiB for R878. This difference makes it hard to isolate the cost of command processing. R900 combined command reuse with the way R894 tracked unmodified memory pages. R894 copied 227 KiB per frame and R900 copied 261 KiB. We grouped frames by draw count and copy size, in steps of 100 draws and 32 KiB. Only 7 groups overlapped (total weight 56). In that sample, frames took 36.51 ms for R894 and 41.10 ms for R900. The share over budget was 82.9% for R894 and 100.0% for R900. Frames with similar draw counts and copy sizes can occur at different points in the battle.

**Does the timing change during the flight?** We also compared the sampling interval with the most fleet frames in each run. Both fell at the same point in the flight and averaged about 8,840 draws per frame. R894 averaged 37.96 ms per frame with 147 of 161 frames late. R900 averaged 38.27 ms with 144 of 157 late. In a later sample from R900, all 70 fleet frames used more than 33.33 ms of game thread CPU time alone, averaging 39.43 ms. Reducing waits alone cannot bring that sample to 30 fps.

**How much of the copy could we avoid?** In a separate diagnostic, R898 recorded when the renderer finished processing each replacement of an array, texture or palette. It still copied the full set of resources. Across 231 fleet frames, 3.63% of those bytes belonged only to bindings that had already been replaced. That works out to about 37 KiB of 1,021 KiB per frame. None of the 544,103 checked reads in these frames touched those earlier ranges. This covers one flight and does not establish safety on other missions.

### Can sharing graphics work smooth out the Endor fleet battle?

**R892 led the three new tests at 26.75 fps in the fleet battle.** It missed 216 of 257 frame deadlines. The player build stays unchanged.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Fleet p99 | Longest fleet frame | Longest late streak in fleet | Late in slowest 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R878 Early handoff reference | 32.72 | 26.28 | 225 of 269 | 59.43 ms | 82.12 ms | 38 | 52 | 0 / 0 |
| R890 Graphics worker on cores 0 to 2 | 31.84 | 25.34 | 466 of 494 | 62.28 ms | 69.41 ms | 93 | 60 | 0 / 0 |
| R892 Two threads copy graphics data | 33.39 | 26.75 | 216 of 257 | 57.38 ms | 66.75 ms | 29 | 54 | 0 / 0 |
| R894 Reuse untouched texture pages | 33.65 | 26.67 | 272 of 310 | 52.66 ms | 63.55 ms | 96 | 60 | 2 / 0 |

All four runs used the same automated flight, graphics settings, sound and experimental early handoff on one RG CubeXX. That handoff lets the game continue while the renderer reads a private copy of the data it still needs. R878 is the reference from the previous comparison.

* **R890** allowed the graphics worker to run on any of three cores. It had 494 fleet frames, almost twice as many as R878. The handheld kept its usual CPU governor.
* **R892** let the graphics worker help the game thread copy data when the worker was free. It copied 40.1% of the bytes across the fleet frames. The whole operation averaged 0.83 ms per frame.
* **R894** tested reuse of untouched texture pages. The game copied 227 KiB per fleet frame on average. The snapshot took 0.71 ms per frame. The last periodic report counted 45,294 uses of recovered pages, including 556 checks against the original bytes.

Fleet frames contain at least 8,000 draw commands. A late frame took longer than 1/30 second. The p99 column gives the time in which 99% of fleet frames finished. The streak and slowest 60 columns count only consecutive fleet frames. We also compared mean frame times at similar draw counts. The means were R878 37.94 ms, R890 39.08 ms, R892 37.56 ms, R894 37.48 ms. We used 14 groups of 100 draws and weighted each by its smallest frame count across all four flights, for a total weight of 197.

#### Did splitting the copy help?

At similar draw counts and copy sizes, R878 averaged 37.75 ms per frame and R892 averaged 37.34 ms. The copy itself took 0.881 and 0.873 ms. The share of late frames rose from 81.01% to 83.22%. The comparison used 23 groups of 100 draws and 32 KiB each, with a total weight of 203. This single pair of flights gives us little reason to change the player build.

#### How much time did the game spend waiting between frames?

A separate trace (R888) measured 223 fleet frames. The game thread used 34.68 ms of CPU time per frame. After the overlapping simulation work, the gap up to the start of the next command stream averaged 1.87 ms. The CPU was busy for 1.00 ms of that gap. Only 10 of 223 gaps contained at least 4 ms off the CPU. This limits how much time we could recover by starting the next frame earlier. We excluded this instrumented run from the table.

### Why does the Endor fleet battle still drop frames?

**With the regular memory wait, the combined renderer averaged 23.13 fps in the fleet battle. The experimental early handoff averaged 26.28 fps.** We compared the same two changes on both paths. The renderer checks groups of vertices together and rotates through three buffers for shader parameters.

| CubeXX test | Fleet fps | Late fleet frames | Main thread CPU per frame | Graphics queue synchronization | Frames with over 33.33 ms of main thread CPU |
| --- | ---: | ---: | ---: | ---: | ---: |
| R856 Regular wait | 23.02 | 222 of 224 | 29.44 ms | 10.01 ms | 3 of 224 |
| R872 Grouped checks | 22.92 | 296 of 298 | 29.68 ms | 10.47 ms | 11 of 298 |
| R876 Third buffer | 22.94 | 229 of 231 | 29.35 ms | 10.98 ms | 12 of 231 |
| R886 Both changes | 23.13 | 224 of 225 | 29.42 ms | 9.88 ms | 4 of 225 |
| R878 Both with early handoff | 26.28 | 225 of 269 | 33.09 ms | 1.74 ms | 109 of 269 |

The regular path waits for the renderer to finish reading game memory. R878 saves the data the renderer needs and lets the game continue sooner. This cut time in the graphics queue synchronization code from 9.88 to 1.74 ms per fleet frame in these runs. Even with that change, the game thread alone used over 1/30 second of CPU time on 109 of 269 fleet frames.

**How much did frame pacing improve?** The longest streak of late frames during the fleet fight fell from 165 to 38. At similar draw counts, the mean frame interval went from 43.18 to 38.06 ms. We grouped frames in steps of 100 draw calls, weighting each of 14 shared groups by the smaller sample for a total weight of 189. Matching draw counts exactly gave 42.30 and 38.58 ms across 46 shared counts with a total weight of 50.

The two timing columns overlap. Synchronization includes the work of saving vertex data and may involve waiting. Main thread CPU measures running time on that thread, including any work done during synchronization. Adding the two would count some time twice.

R886 used the regular wait and averaged 31.82 fps during player control. In each flight's slowest 60 consecutive fleet frames, R886 missed all 60 deadlines and R878 missed 52. Neither R886 nor R878 recorded an audio gap or drop. R856 used an earlier graphics cache. The other four used the same cache, and all five prepared 804 pipelines at startup. Fleet frames had at least 8,000 draws before batching, and encounters differed between runs. The early handoff remains a development test.

### Can the RG CubeXX hold 30 fps in the Endor fleet battle?

**The Endor flight averaged over 31 fps in all three tests. Inside the fleet battle, it averaged 25.30 to 26.56 fps.** The longest stretch of late fleet frames rose from 38 in the comparison run to 49 with longer polling and 75 with the new triangle check. The regular player build stays unchanged.

| RG CubeXX test | Flight fps | Lowest 5 s, fps | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in those 60 | Flight p99 | Flight frames over 80 ms | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R878 Comparison run | 32.72 | 23.65 | 26.28 | 225 of 269 | 39.50 ms | 52 | 46.47 ms | 1 | 0 / 0 |
| R882 Longer graphics worker polling | 32.90 | 24.62 | 26.56 | 196 of 225 | 38.76 ms | 59 | 46.67 ms | 5 | 1 / 0 |
| R884 Eight triangles per check | 31.45 | 24.56 | 25.30 | 394 of 419 | 40.95 ms | 60 | 48.71 ms | 4 | 0 / 0 |

* **R882** kept the graphics worker awake longer after a command. Of the first 131,072 times it found an empty queue, the next command arrived during the extended wait 16,646 times. The fleet average rose by 0.28 fps. The flight had one audio gap and five frames over 80 ms.
* **R884** returned to the original polling interval and checked eight triangles at a time. The new path handled 40.8% of the candidate indices in complete reporting windows. All 60 frames in its slowest fleet stretch took longer than 1/30 second.

The tests used the same early handoff, grouped visibility checks, third uniform buffer and cached programs. Each included at least 98,295 visibility comparisons with zero recorded mismatches. These checks do not cover every aspect of the image or mission. The early handoff is still experimental.

Flight covers player control. Fleet counts frames with at least 8,000 draws before batching. A frame was late if more than 1/30 second passed between display returns. The slowest 60 are consecutive fleet frames. The p99 column gives the time in which 99% of flight frames finished.

The encounters varied. To compare similar loads, we grouped fleet frames by draw count in steps of 100. We weighted each of 14 shared groups by the smallest sample from the three runs, for a total weight of 203. The average intervals were 38.00 ms, 37.60 ms and 39.22 ms respectively. None met the 33.33 ms target.

### Does another graphics buffer reduce pauses in Rogue Leader?

**Rogue Squadron II on the RG CubeXX had fewer long pauses during the Endor flight.** With the same early handoff and grouped visibility checks, the count of frames over 80 ms fell from 73 to one. The fleet battle still missed 225 of 269 deadlines.

| RG CubeXX test | Flight fps | Lowest 5 s, fps | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in those 60 | Flight p99 | Flight frames over 80 ms | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R872 Normal wait, grouped checks | 30.29 | 16.76 | 22.92 | 296 of 298 | 45.02 ms | 60 | 90.17 ms | 145 | 1 / 0 |
| R876 Normal wait, extra buffer | 32.65 | 22.48 | 22.94 | 229 of 231 | 43.82 ms | 59 | 48.08 ms | 0 | 0 / 0 |
| R866 Early handoff | 32.52 | 24.86 | 26.02 | 283 of 307 | 39.98 ms | 60 | 53.89 ms | 42 | 1 / 0 |
| R874 Early handoff, grouped checks | 32.34 | 25.27 | 26.67 | 259 of 300 | 38.58 ms | 58 | 84.46 ms | 73 | 0 / 0 |
| R880 Early handoff, extra buffer | 31.53 | 24.67 | 25.92 | 355 of 403 | 40.78 ms | 60 | 46.63 ms | 2 | 0 / 0 |
| R878 Early handoff, both changes | 32.72 | 23.65 | 26.28 | 225 of 269 | 39.50 ms | 52 | 46.47 ms | 1 | 0 / 0 |

**What changed?** The extra buffer holds 12 MiB of shader parameters. The renderer now has three sets of parameters to rotate through while keeping the same two geometry buffers. This gives the driver more time to finish reading a set before the next upload.

* With grouped checks, compare R874 and R878. The 99th percentile during player control fell from 84.46 to 46.47 ms. The slowest five seconds went from 25.27 to 23.65 fps. Fewer individual pauses did not make the slowest section faster.
* Without grouped checks, compare R866 and R880. The 99th percentile went from 53.89 to 46.63 ms, with 2 frames over 80 ms in R880. The fleet averaged 25.92 fps.
* R872 and R876 keep the normal graphics wait. Each tests a different change. Neither reached 23 fps in the fleet.

**How we measured it.** Flight covers player control. For each flight, 99% of frame intervals were at or below the time in the p99 column. Fleet covers frames with at least 8,000 draws before batching. The slowest 60 are consecutive fleet frames. An interval longer than 1/30 second between display returns counts as late. Each run started with the same 496 cached graphics programs. The action and number of frames varied.

The early handoff lets the game continue while the renderer reads saved vertex data. Grouped checks reuse a visibility result only while the inputs remain within the tested bounds. Every run logged at least 93,175 sampled comparisons with zero mismatches. These checks cover visibility decisions, and we still need to verify the rest of the scene. The regular player build stays unchanged.

## 2026-12-27

### Does the Endor fleet battle hold 30 fps after checking saved vertex arrays?

**Rogue Leader averaged 32.52 fps during player control and 26.02 fps in the fleet battle on the RG CubeXX.** In R866, 283 of 307 fleet frames ran late. All 60 frames in the slowest continuous stretch missed the deadline. The handheld still uses the normal wait for regular play.

| RG CubeXX test | Flight fps | Lowest 5 s, fps | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in those 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R866 Check saved vertex arrays during early handoff | 32.52 | 24.86 | 26.02 | 283 of 307 | 39.98 ms | 60 | 1 / 0 |
| R868 Reuse matrix loads, normal wait | 30.08 | 22.47 | 23.22 | 225 of 226 | 43.58 ms | 60 | 1 / 0 |

R866 fixes a gap in the earlier experiment. When the game resumes while graphics work continues, the visibility check now reads indexed vertex positions from the saved array. The log confirms at least 1,900,544 such lookups. The last report showed 97,271 sampled visibility comparisons with no differences across the run. That check covers draw decisions. It cannot establish that every rendered frame was correct. The flight also had one audio gap.

R868 keeps the normal wait and reuses each loaded matrix row across four vertices. Its last report showed 105,463 sampled comparisons with no differences. These runs test separate changes. Both started with 496 cached graphics programs, including the one R862 compiled during a transition. The earlier five runs started with 495.

Flight timing covers player control. Fleet timing uses frames with at least 8,000 draws before batching. We count an interval longer than 1/30 second between display returns as late. The slowest 60 are consecutive fleet frames.

### How much does waiting for graphics cost in the Endor fleet battle?

**Rogue Leader averaged 23.02 fps in the fleet fight with the normal wait for graphics to finish reading game memory.** A test that saved the data still in use and let the game resume earlier reached 27.16 fps. The newer test missed 187 of 224 fleet deadlines. We kept the normal wait for players.

| RG CubeXX test | Flight fps | Lowest 5 s, fps | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in those 60 | Flight audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R854 Early handoff | 31.80 | 24.90 | 25.67 | 523 of 554 | 40.80 ms | 59 | 1 / 0 |
| R856 Normal wait | 29.65 | 22.92 | 23.02 | 222 of 224 | 44.25 ms | 59 | 0 / 0 |
| R858 Publish commands earlier | 32.54 | 25.27 | 27.38 | 193 of 235 | 37.88 ms | 58 | 2 / 0 |
| R860 Larger batches, normal wait | 30.88 | 21.45 | 22.61 | 379 of 379 | 46.76 ms | 60 | 0 / 0 |
| R862 Track bindings across frames | 32.21 | 25.14 | 27.16 | 187 of 224 | 38.76 ms | 60 | 0 / 0 |

R856 and R860 use the normal memory rules with the same scripted flight. Sending up to 32 draws together in R860 helped the flight average in this run, but every fleet frame was late. R854, R858 and R862 use an experimental memory handoff only during the test. R858 lets the graphics thread start processing completed commands before the game copies the remaining data. R862 also tracks the last vertex arrays, textures and palettes bound in earlier frames. All 1,771,279 instrumented reads in R862 fell within the captured ranges. A later code review found that the visibility check for four indexed vertices could still read live memory outside that instrumentation. The three early handoff results are timing observations only. They do not establish rendering correctness. R856 and R860 kept the game waiting until the graphics thread finished reading.

Fleet frames had at least 8,000 draws before batching. A frame was late if the interval between display returns exceeded 1/30 second. We matched 11 groups of 100 draws, weighting each group by its smallest frame count across all five runs for a total weight of 156. Under that comparison, the wait for graphics commands averaged 9.95 ms in R856 and 2.10 ms in R862. Mean frame intervals were 43.53 and 36.79 ms respectively. Each row's slowest 60 covers consecutive fleet frames in that run.

The flight columns count only intervals with player control. During a scene transition outside that window, R862 recorded a gap of 1.11 seconds between frames. The graphics log reported 945 ms compiling one program during that gap. All five tests started with the same 495 cached programs.

### Do smaller game binaries improve the Endor fleet battle?

No. Both compiler changes reduced the size of the game code in the 13 profiled modules, but the main thread took longer in combat. We kept the existing installed build.

| Test | Fleet fps | Late fleet frames | Slowest 60, mean interval | Main CPU time per frame in those 60 | Late in those 60 | Flight frames over 80 ms | Sound gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Control | 27.42 | 178 of 222 | 38.62 ms | 33.01 ms | 56 | 57 of 6,417 | 0 / 0 |
| R696 Control repeat | 27.27 | 173 of 221 | 38.08 ms | 33.28 ms | 58 | 63 of 6,789 | 2 / 0 |
| R850 Shared instruction sequences | 25.99 | 193 of 223 | 40.45 ms | 37.78 ms | 58 | 27 of 5,959 | 0 / 0 |
| R852 Save registers in memory helpers | 26.27 | 201 of 222 | 39.74 ms | 36.77 ms | 60 | 44 of 6,173 | 0 / 0 |

R692 and R696 used the same executable. R850 moved repeated instructions into shared functions. R852 changed how the memory helpers preserve registers. All four runs used the same controls, graphics settings and audio settings. The fleet sample includes frames with at least 8,000 draws before batching. Each row uses its own slowest 60 consecutive fleet frames. A late frame took longer than 1/30 second. The two rightmost columns cover the full flight.

We also compared 13 common groups of 100 draws, weighting each by its smallest frame count across the runs (total weight 151). In table order, mean frame intervals were 36.50, 36.61, 38.23 and 37.95 ms. The corresponding main thread CPU times were 31.85, 31.83, 35.75 and 35.46 ms. Both smaller builds exceeded the 33.33 ms budget on that thread alone, even before waits.

### Does a third graphics buffer reduce stutter in Rogue Leader on the RG CubeXX?

The flights with a third uniform buffer had fewer frames over 80 ms. The fleet battle still ran below 30 fps, and the longest pause in each of those two flights exceeded 190 ms. The installed build is unchanged.

| Test | Flight frames over 80 ms | Longest flight frame | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in those 60 | Sound gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Two buffers | 57 of 6,417 | 113.76 ms | 27.42 | 178 of 222 | 38.62 ms | 56 of 60 | 0 / 0 |
| R696 Two buffers, repeat | 63 of 6,789 | 198.49 ms | 27.27 | 173 of 221 | 38.08 ms | 58 of 60 | 2 / 0 |
| R846 Three buffers | 1 of 6,672 | 196.69 ms | 26.46 | 334 of 381 | 40.03 ms | 60 of 60 | 0 / 0 |
| R848 Adaptive | 4 of 6,579 | 219.87 ms | 25.79 | 317 of 357 | 40.58 ms | 60 of 60 | 1 / 0 |

We used the same Endor route, graphics settings and audio settings. R692 and R696 used the same executable. R846 rotated three buffers for shader parameters. R848 switched between two and three based on recent geometry size and slow submissions. All four used two sets of geometry buffers.

Fleet samples cover frames with at least 8,000 draw commands. A frame is late if it takes longer than 1/30 second. Matching similar draw counts across all four flights gave mean frame times of 36.42 and 36.57 ms for the controls, 38.02 ms for R846 and 38.38 ms for R848. We used 14 groups of 100 draws, weighting each by its smallest frame count across runs, with a total weight of 176.

R848 also copied about 805 KiB per fleet frame on the game thread, compared with about 126 KiB in the other three flights. The measured copy time rose from roughly 0.5 to 1.6 ms. That difference makes it hard to isolate the cost of switching buffers from this run alone.

### Did multithreading help Rogue Leader audio on the RG CubeXX?

With a worker preparing reverb, the game thread spent about 46 ms per 512 calls, up from about 25 ms. With the simpler loop on the game thread, reverb CPU time was 3.5% lower than the average of two control flights. Both experimental builds ran the fleet battle more slowly than either control. The installed build is unchanged.

| CubeXX test | CPU time per 512 reverb calls | Flight fps | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in those 60 | Longest fleet frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Control | 25.34 ms | 32.10 | 27.42 | 178 of 222 | 38.62 ms | 56 of 60 | 69.74 ms |
| R696 Control repeat | 25.35 ms | 33.33 | 27.27 | 173 of 221 | 38.08 ms | 58 of 60 | 130.20 ms |
| R842 Reverb on a separate thread | 46.37 ms | 30.61 | 25.35 | 375 of 399 | 42.68 ms | 60 of 60 | 58.37 ms |
| R844 Reverb on the game thread | 24.47 ms | 32.71 | 26.88 | 291 of 343 | 38.13 ms | 58 of 60 | 125.82 ms |

These tests used the same flight controls and audio settings. R692 and R696 ran the same executable. The reverb column averages complete groups of 512 calls within controlled flight. Fleet pacing covers individual frames with at least 8,000 draw commands. A frame is late if it takes more than 1/30 second.

In a separate test, R840 computed reverb on both threads and compared 189,937 ready blocks with matching inputs. All compared outputs agreed. R842 then used the worker for 98.0% of the effect samples in heavy flight groups. It passed 754 spot checks across the run, but that accuracy came with extra copying and thread coordination.

R844 kept the original interrupt checks. Before the flight we compared 8,192 simulated calls with the original code on a PC and under ARM emulation, including changes to the sound data during an interrupt. The tests compared memory and register state.

The flight logs counted one sound gap and one drop in R844 during the same five-second interval. R842 logged one gap and no drops. The controls logged zero and two gaps respectively, with no drops. These runs give us no reason to ship either audio change.

### Can Rogue Leader prepare sound effects early during the Endor fleet battle?

In a CubeXX test, accounting for the stereo mix let the port predict the exact reverb inputs for 8,446 of 8,448 channel blocks in heavy combat. The two misses mean the game still needs to check the actual inputs before using an early result. The normal audio path handled every block. This test measured prediction accuracy. The player build is unchanged.

The table shows frame pacing from separate flights with the same controls. R820 averaged 32.96 fps over the flight and 26.72 fps in the fleet fight. In its slowest 60 consecutive fleet frames, only two met the 33.33 ms target.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Mean interval in slowest 60 fleet frames | Late in those 60 | Longest fleet frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Control | 32.10 | 27.42 | 178 of 222 | 38.62 ms | 56 of 60 | 69.74 ms |
| R696 Control repeat | 33.33 | 27.27 | 173 of 221 | 38.08 ms | 58 of 60 | 130.20 ms |
| R820 Three uniform buffers and texture recovery | 32.96 | 26.72 | 239 of 284 | 39.12 ms | 58 of 60 | 89.30 ms |
| R826 Private audio buffer | 31.93 | 27.44 | 183 of 224 | 38.30 ms | 59 of 60 | 59.36 ms |

Fleet frames had at least 8,000 draw commands. R692 and R696 ran the same executable. The audio diagnostics used groups of 256 sound command lists recorded during flight, with an average of at least 8,000 draw commands per frame across each heavy group. Each list had three channels.

In the first diagnostic, R834 matched 1,792 of 5,376 channel blocks. The filter history matched throughout, but a stereo mixing step changed two channels before reverb. R838 applied that step to a private copy and checked the samples and filter inputs against the game. It matched 99.98% in the heavy groups. A separate run recorded 4,270 interrupt checks before the effects finished, so moving the work also requires preserving the order of those checks.

### Can the RG CubeXX keep 30 fps in the Endor fleet fight?

R826 averaged 31.93 fps across the flight and 27.44 fps in the fleet battle. The slowest 60 consecutive fleet frames averaged 38.30 ms. Only one of those frames met the 33.33 ms target. The installed build is unchanged.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in that stretch | Graphics data copied per fleet frame | Mean copy time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Control | 32.10 | 27.42 | 178 of 222 | 38.62 ms | 56 of 60 | 127 KiB | 0.52 ms |
| R696 Control repeat | 33.33 | 27.27 | 173 of 221 | 38.08 ms | 58 of 60 | 126 KiB | 0.51 ms |
| R818 Early copy check | 31.95 | 26.12 | 258 of 287 | 39.50 ms | 59 of 60 | 807 KiB | 1.53 ms |
| R826 Private audio buffer | 31.93 | 27.44 | 183 of 224 | 38.30 ms | 59 of 60 | 127 KiB | 0.56 ms |

R818 checked whether the graphics command reader had finished reading the data early enough to skip a copy. All 287 fleet frames still needed the full copy. In a separate diagnostic, R824 correctly predicted the memory ranges the sound mixer used for 70,144 command lists. R826 processed all 63,488 logged lists in a private buffer and wrote the results back before play continued. The mixer still ran on the game thread.

The flights used the same controls. Fleet frames had at least 8,000 draw commands. Grouping frames by draw count in steps of 100 gave 13 groups in common with R692, R696 and a third control, R746. At the same mix of draw counts, R826 averaged 36.44 ms compared with 36.70 and 36.77 ms for R692 and R696. Those two controls used the same executable. The small difference needs a repeat before we can claim a gain.

### Does faster audio mixing keep the Endor fleet battle above 30 fps?

R810 prepared stereo voices on another core. The main thread spent 253 microseconds per mix call, down from 323 and 306 in the two control flights. The fleet battle still averaged 25.76 fps, and all 60 frames in its slowest stretch missed the 33.33 ms deadline. These tests leave the installed build unchanged.

| CubeXX test | Flight fps | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in that stretch | Graphics data copied per fleet frame | Mean copy time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Control | 32.10 | 27.42 | 178 of 222 | 38.62 ms | 56 of 60 | 127 KiB | 0.52 ms |
| R696 Control repeat | 33.33 | 27.27 | 173 of 221 | 38.08 ms | 58 of 60 | 126 KiB | 0.51 ms |
| R804 Vector normalization | 32.41 | 26.36 | 230 of 259 | 39.87 ms | 58 of 60 | 805 KiB | 1.60 ms |
| R806 Prepared sample blocks | 31.93 | 24.44 | 282 of 330 | 52.07 ms | 46 of 60 | 128 KiB | 0.50 ms |
| R810 Prepared stereo voices | 31.16 | 25.76 | 239 of 257 | 39.64 ms | 60 of 60 | 805 KiB | 1.62 ms |
| R814 Reverb conversion | 32.26 | 26.58 | 241 of 267 | 38.59 ms | 59 of 60 | 806 KiB | 1.50 ms |

The audio timings cover complete groups of 512 calls during controlled flight. The R810 mixer used a prepared voice only when the input bytes and state still matched. In 33 groups of 1,024 sound updates, the mixer reused 78.93% of eligible voice results. R806 prepared decoded samples alone. Its longest flight interval lasted 653.05 ms outside the fleet battle, with 547.45 ms of CPU time on the graphics submission thread.

The last two columns measure the data copied for the graphics worker and the time spent preparing that copy. R804, R810 and R814 copied over six times as much per fleet frame as either control. This makes it hard to attribute differences in frame time to audio alone. The flights used identical controls. R692 and R696 used the same executable. Fleet frames contain at least 8,000 draw commands. Each stretch covers 60 consecutive fleet frames.

### Can the CubeXX reduce long stutters during the Endor flight?

The two flights with three uniform buffers had zero and two intervals over 80 ms. The two flights with two buffers had 57 and 63. The fleet battle remained below 30 fps in all four runs. R812 reached 34.02 fps across the flight, but 206 of 252 fleet frames took longer than 1/30 second.

| Development test | Flight fps | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in that stretch | Longest flight frame | Flight frames over 80 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Two uniform buffers | 32.10 | 27.42 | 178 of 222 | 38.62 ms | 56 of 60 | 113.76 ms | 57 of 6417 |
| R696 Two buffers, repeat | 33.33 | 27.27 | 173 of 221 | 38.08 ms | 58 of 60 | 198.49 ms | 63 of 6789 |
| R698 Three uniform buffers | 32.92 | 25.97 | 344 of 386 | 41.85 ms | 60 of 60 | 73.45 ms | 0 of 6734 |
| R812 Three buffers and smaller texture uploads | 34.02 | 26.75 | 206 of 252 | 39.01 ms | 50 of 60 | 192.10 ms | 2 of 6887 |

R698 added a third buffer for per-frame shader values. R812 also skipped unchanged rows inside large geometry texture updates after checking the bytes. This saved 17.17% of the rows for vertex attributes and 0.43% for vertices in the recorded counters. One R812 frame outside the fleet fight still took 192.10 ms.

In a separate run with two buffers and OpenGL timing enabled, R808, all 106 controlled frames over 80 ms included a buffer upload of at least 50 ms. None of its 293 fleet frames included a buffer upload that took 5 ms or more. This points to different causes for the long flight stutters and the sustained combat slowdown. R808 includes tracing overhead and is excluded from the table.

The flights used the same controls. R692 and R696 used the same executable. Fleet frames contain at least 8,000 draw commands. The slowest stretch covers 60 consecutive fleet frames. The length and complexity of combat varied. These are development tests. The installed build is unchanged.

### Does moving sound work to another core help Rogue Leader in the Endor battle?

Neither approach held 30 fps in the fleet battle on the RG CubeXX. Splitting the voices across two cores reduced main-thread mixing time to 225 microseconds per call in R780. The two reference flights took 323 and 306 microseconds per call. The fleet still averaged 25.50 fps in R780.

| Development test | Flight fps | Fleet fps | Late fleet frames | Slowest 60 fleet frames, mean interval | Late in that stretch | Longest flight frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Reference | 32.10 | 27.42 | 178 of 222 | 38.62 ms | 56 of 60 | 113.76 ms |
| R696 Reference repeat | 33.33 | 27.27 | 173 of 221 | 38.08 ms | 58 of 60 | 198.49 ms |
| R780 Split voice mixing | 30.61 | 25.50 | 202 of 227 | 40.09 ms | 56 of 60 | 188.13 ms |
| R800 Faster stack access | 32.41 | 26.80 | 198 of 237 | 39.03 ms | 50 of 60 | 174.27 ms |
| R806 Decode sound in advance | 31.93 | 24.44 | 282 of 330 | 52.07 ms | 46 of 60 | 653.05 ms |

R806 decoded sound samples in advance on another core. It reused 2,836,739 of 3,236,659 results (87.64%) in complete measurement windows during controlled flight. Mixing still took 322 microseconds per call on the main thread. One frame outside the fleet fight took 653.05 ms, including 554.69 ms in graphics submission. The longest fleet frame took 111.84 ms.

A separate timing run, R802, measured the sound callback on 666 of 667 fleet frames with usable timing records. It averaged 8.24 ms of main-thread CPU time per frame, including 2.54 ms for mixing and 1.30 ms for reverb. The callback also does other work. These timings include measurement overhead.

Every flight used the same controls. The reference runs used the same executable. Fleet frames have at least 8,000 draw commands. A late frame takes longer than 1/30 second. The slowest stretch covers 60 consecutive fleet frames. The exact workload varies between runs. The installed build is unchanged.

### Did copying less graphics data keep Rogue Leader at 30 fps in the Endor fleet battle?

R798 copied about 80% less graphics data per fleet frame than R794 on the RG CubeXX. Copy time fell by about 1 ms per frame. R798 averaged 31.59 fps over the full flight, but the fleet fight averaged 25.86 fps. Of the 315 fleet frames, 270 took longer than the 33.33 ms budget. The longest took 102.17 ms.

| Development test | Flight fps | Fleet fps | Late fleet frames | Slowest 60, mean interval | Late in that stretch | Copied per fleet frame | Copy time per fleet frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Reference | 32.10 | 27.42 | 178 of 222 | 38.62 ms | 56 of 60 | 126.9 KiB | 0.52 ms |
| R696 Reference repeat | 33.33 | 27.27 | 173 of 221 | 38.08 ms | 58 of 60 | 126.4 KiB | 0.51 ms |
| R776 Less inlining | 31.60 | 25.87 | 289 of 321 | 43.30 ms | 60 of 60 | 809.6 KiB | 1.56 ms |
| R772 Broader compiler training and page reuse | 31.37 | 27.39 | 230 of 282 | 37.91 ms | 57 of 60 | 326.8 KiB | 0.95 ms |
| R794 Vector byte swaps | 32.59 | 26.94 | 192 of 226 | 39.22 ms | 57 of 60 | 806.2 KiB | 1.67 ms |
| R798 Vector byte swaps and page reuse | 31.59 | 25.86 | 270 of 315 | 40.87 ms | 48 of 60 | 164.7 KiB | 0.62 ms |

These runs used the same flight script. The reference and its repeat used the same executable. Fleet frames have at least 8,000 draw commands. Each slowest stretch covers 60 consecutive fleet frames. The copy measurements cover graphics memory snapshots. Copy time is already part of the frame interval.

The number and complexity of battle frames varied between runs. The smaller copies saved time in that operation, but the measurements do not establish a gain in overall frame rate. The installed build is unchanged.

### How close is Rogue Leader to a steady 30 fps during the Endor fleet fight?

R788 averaged 31.67 fps over the flight on an RG CubeXX. During the fleet fight, it delivered 25.69 fps and missed the 33.33 ms deadline on 321 of 351 frames. All 60 frames in its slowest continuous stretch took longer than the budget. The main thread alone used 40.49 ms of CPU time per frame there.

| Development test | Flight fps | Fleet fps | Late fleet frames | Slowest 60, mean interval | Late in that stretch | Graphics wait per fleet frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R692 Reference | 32.10 | 27.42 | 178 of 222 | 38.62 ms | 56 of 60 | 2.66 ms |
| R696 Reference repeat | 33.33 | 27.27 | 173 of 221 | 38.08 ms | 58 of 60 | 2.26 ms |
| R782 Mixed index widths | 32.35 | 25.43 | 323 of 359 | 42.75 ms | 60 of 60 | 2.40 ms |
| R784 Shared audio work and memory reuse | 31.30 | 26.63 | 239 of 273 | 38.30 ms | 59 of 60 | 3.48 ms |
| R788 Separate wake signal | 31.67 | 25.69 | 321 of 351 | 42.89 ms | 60 of 60 | 3.30 ms |

Fleet frames have at least 8,000 draw commands. Each slowest stretch covers 60 consecutive fleet frames. Graphics wait is already included in the frame time. The two reference runs used the same executable. Workloads varied across runs, so these results cannot rank small differences between builds.

R782 tested narrower indices where possible. R784 combined shared audio mixing and graphics memory reuse. R788 gave the graphics worker a dedicated wake signal. None held 30 fps through the battle. The installed build is unchanged.

### Did moving audio mixing to a second core help Rogue Leader at Endor?

The RG CubeXX spent less main-thread time mixing audio, but the fleet fight still fell below 30 fps. R774 shared independent voices between two cores. R780 also batched uninterrupted voices and kept mixing on the game thread when the graphics queue had work pending. That queue check kept 22.5% of the first 59,393 lists on the game thread.

| Development test | Main CPU per audio call | Graphics copy per fleet frame | Wait for graphics commands | Fleet fps | Late fleet frames | Slowest 60 frames, mean interval |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R696 Reference | 306 µs | 126 KiB | 2.26 ms | 27.27 | 173 of 221 | 38.08 ms |
| R750 Batched voice processing | 274 µs | 129 KiB | 3.15 ms | 26.31 | 344 of 400 | 40.98 ms |
| R774 Two-core mixing | 226 µs | 126 KiB | 4.30 ms | 26.54 | 244 of 285 | 38.91 ms |
| R778 Memory reuse follow-up | 322 µs | 117 KiB | 3.16 ms | 26.22 | 257 of 297 | 39.16 ms |
| R780 Adaptive mixing and batching | 225 µs | 806 KiB | 5.68 ms | 25.50 | 202 of 227 | 40.09 ms |

Audio times cover complete groups of 512 calls during controlled flight. The other columns cover the fleet fight at 8,000 or more draw commands per frame. Waits are part of each frame, and the last column uses consecutive frames. R780 missed 56 deadlines in its slowest 60 frames. Its graphics snapshots exceeded 512 KiB on all 227 fleet frames. R778 gave the memory reuse scan two extra passes, but none of its 297 fleet frames reached that copy volume. The runs had different workloads, so these numbers do not isolate the effect of sharing audio work.

These are development builds. The installed build is unchanged.

### How much memory does Rogue Leader copy during the Endor fleet battle?

Flight averages ranged from 126 to 807 KiB per fleet frame on the RG CubeXX. R770 selected 120 pages for reuse and invalidated a page on its first write. It averaged 325 KiB per fleet frame and missed the 33.33 ms deadline on all 60 frames in its slowest continuous stretch. All 736 spot checks of reused data across the run matched.

| Development test | Fleet fps | Late fleet frames | Slowest 60 frames, mean interval | Copied per frame | Snapshot time per frame |
| --- | ---: | ---: | ---: | ---: | ---: |
| R696 Reference | 27.27 | 173 of 221 | 38.08 ms | 126 KiB | 0.51 ms |
| R758 Reference repeat | 27.49 | 204 of 259 | 37.95 ms | 128 KiB | 0.50 ms |
| R764 Narrower audio arithmetic | 25.48 | 282 of 315 | 41.29 ms | 807 KiB | 1.54 ms |
| R768 Additional compiler training | 26.97 | 281 of 337 | 40.12 ms | 129 KiB | 0.51 ms |
| R770 Selective page reuse | 26.48 | 254 of 283 | 39.56 ms | 325 KiB | 0.94 ms |

These counts cover graphics snapshots in player-controlled frames with at least 8,000 draw commands. R696 and R758 ran the same executable. We compared 13 shared groups of 100 draws, weighting each group by its smallest frame count across flights. At comparable loads the two reference flights took 36.79 and 36.46 ms per frame. R768 took 37.12 ms after the compiler used fleet measurements from 16 more game modules. R770 took 37.57 ms.

The page scan stopped as soon as copying fell below its starting threshold. The next test gives each successful batch two more chances to find reusable pages even after the copy volume falls. Camera movement, enemy activity and memory use vary between flights, so these comparisons cannot isolate the cost of any one change. The installed build is unchanged.

### How long do frame drops last in the Endor fleet battle?

On the RG CubeXX the slowdown can last for every frame in a two-second stretch. During the slowest 60 consecutive fleet frames of the reference flight, the game thread alone used 36.45 ms per frame on average. It exceeded the 33.33 ms budget in all 60 frames.

| Development test | Fleet average | Late fleet frames | Slowest 60 frames, mean interval | Late in those 60 |
| --- | ---: | ---: | ---: | ---: |
| R746 Reference flight | 26.55 fps | 378 of 430 | 40.51 ms | 60 of 60 |
| R748 Paired array commands | 26.46 fps | 313 of 354 | 40.27 ms | 60 of 60 |
| R750 Batched audio gain | 26.31 fps | 344 of 400 | 40.98 ms | 60 of 60 |
| R752 Inline array commands | 26.28 fps | 621 of 675 | 40.97 ms | 59 of 60 |
| R754 Inline matrix transforms | 24.83 fps | 803 of 861 | 46.27 ms | 60 of 60 |
| R758 Repeat reference flight | 27.49 fps | 204 of 259 | 37.95 ms | 56 of 60 |

Each fleet frame started with at least 8,000 draw commands. The 60-frame windows exclude gaps and never join separate parts of a flight. R746 and R758 used the same executable. At comparable draw counts they averaged 37.64 and 36.32 ms per frame. We used 13 shared groups of 100 draws, weighted by the smallest sample in each group across the six flights (total weight 189). Enemy activity and camera position still vary.

Batching audio gain reduced the average CPU cost per mixer call from 305.86 to 273.82 microseconds. The fleet still ran below 30 fps. These measurements cover development builds. The installed build is unchanged.

### Does batching audio help Rogue Leader hold 30 fps on Endor?

The fleet battle still missed the target on the RG CubeXX. We repeated the original executable, then tested longer blocks of ADPCM voice data. The decoder could use the longer block on 1,131,750 of 1,179,648 voice calls in the last counter report. Average CPU time per mixer call barely changed, from 305.86 to 304.95 microseconds.

| Development run | Controlled flight | Lowest 5 s | Fleet battle | Fleet frames over 1/30 s | Audio gaps |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original executable, repeat | 32.56 fps | 25.19 fps | 26.55 fps | 378 of 430 | 1 |
| Longer voice blocks | 31.56 fps | 24.83 fps | 26.03 fps | 235 of 268 | 0 |
| Separate reverb experiment | 32.44 fps | 25.59 fps | 26.27 fps | 207 of 240 | 1 |

Flights differ even with the same executable. We compared frames with at least 8,000 draws in 13 shared groups of 100 draws, weighting each group by its smallest sample across four flights (total weight 182). The three runs of the original averaged 36.57, 36.66 and 37.40 ms per frame. Longer voice blocks averaged 38.06 ms. The separate reverb change raised CPU time per reverb call from 49.49 to 53.84 microseconds. Neither change went into the player build.

### How fast is Rogue Leader during the Endor fleet battle on RG CubeXX?

Pairing two adjacent graphics commands produced **26.33 fps in the fleet battle** and 31.91 fps across controlled flight. Of 279 fleet frames, 248 took longer than 1/30 second. The 30 fps target still needs work.

| Test with CPU counters | Controlled flight | Lowest 5 s | Fleet at 8,000+ draws | Fleet frames over budget | Audio gaps during flight |
| --- | ---: | ---: | ---: | ---: | ---: |
| Reference | 30.78 fps | 23.94 fps | 25.52 fps | 338 of 372 | 0 |
| Omit frame pointers | 31.49 fps | 24.39 fps | 25.67 fps | 340 of 372 | 0 |
| Pair adjacent commands | 31.91 fps | 25.52 fps | 26.33 fps | 248 of 279 | 1 |
| Specialize two graphics state calls | 32.65 fps | 24.23 fps | 25.87 fps | 265 of 288 | 1 |

The flights encountered different workloads. To compare the paired commands with the reference, we grouped fleet frames by draw count (steps of 100) and graphics command volume (steps of 64 KiB). The 20 shared groups had a total weight of 223, using the smaller count in each group. Mean frame time fell from 38.71 to 37.71 ms and the game thread executed 17.22 million instructions per frame, down from 17.87 million.

A separate test combined both graphics changes and placed them beside the calling code. With CPU counters off, it reached 25.52 fps in the fleet battle and missed 310 of 332 deadlines. At similar draw counts it averaged 39.20 ms against 36.65 and 36.71 ms in two earlier runs. We kept the installed build unchanged.

## 2026-12-26

### Does optimizing for smaller code help Rogue Leader in the Endor fleet battle?

A new build trained on 112 consecutive intervals in the battle reached **26.83 fps at 8,000 or more draws per frame** on the Anbernic RG CubeXX. The training flight is excluded from the scores.

| Game code with processor counters enabled | Controlled flight | Lowest 5 s | Fleet battle | Fleet frames over 33.33 ms |
| --- | ---: | ---: | ---: | ---: |
| Original compiler profile | 30.78 fps | 23.94 fps | 25.52 fps | 338 of 372 |
| Size optimization and fresh profile | 32.70 fps | 25.33 fps | 26.83 fps | 258 of 308 |

At comparable draw counts and graphics command volumes, mean frame time fell from 38.61 to 37.12 ms. We grouped frames in steps of 100 draws and 64 KiB and weighted each of the 17 shared groups by the smaller frame count, for a total weight of 251. The game thread retired fewer instructions per frame (17.85 million to 17.14 million), while its instruction cache still refilled about 350,000 times per frame in both runs.

The result depends on the baseline. Two earlier runs without the counters took 36.63 and 36.69 ms against 37.35 ms for the new build when matched by draw count alone. These flights do not establish a repeatable speedup. The installed build stays in place.

### Does packing game code closer together improve Rogue Leader at Endor?

**The fleet battle still averaged about 26 to 27 fps on the Anbernic RG CubeXX.** Both flights averaged over 32 fps across all player-controlled sections. The denser fleet scenes, with at least 8,000 draw calls per frame, missed the 30 fps deadline most of the time.

| Game code layout | Full flight | Fleet battle | Fleet frames over 33.33 ms |
| --- | ---: | ---: | ---: |
| Existing layout | 32.35 fps | 26.79 fps | 197 of 225 |
| Frequent functions grouped, rare branches moved aside | 32.46 fps | 26.45 fps | 240 of 265 |

Both builds recorded the same processor counters on the game thread. To compare similar workloads, we grouped fleet frames by draw count in steps of 100 and by graphics command volume in steps of 64 KiB. We weighted each of the 15 shared groups by its smaller frame count, for a total weight of 192. Average frame time was 37.34 ms with the existing layout and 37.83 ms after the change. Waiting for the two graphics queues took 4.51 and 4.65 ms respectively.

We also tried processing more vertex indices together. The vector code covered 99.1% of index checks at the last report. In fleet sections matched by draw count, that version took 37.93 ms per frame against 36.61 and 36.71 ms in two control runs. These tests left the installed game and system settings unchanged.

### Can a cheaper stereo mix keep Rogue Leader at 30 fps over Endor?

**The fleet battle still fell below 30 fps.** A test build skipped work for separate 5.1 and 7.1 speakers when the RG CubeXX was using stereo. It kept the rear effects encoded in stereo. The full flight averaged 32.72 fps, but the busiest fleet section averaged 26.75 fps and missed the 33.33 ms deadline on 267 of 305 frames.

| Endor run | Fleet fps | Matched frame time | Matched frames over 33.33 ms | Audio gaps over the flight |
| --- | ---: | ---: | ---: | ---: |
| Two buffers, first run | 27.42 | 36.64 ms | 81.50% | 0 |
| Same build, second run | 27.27 | 36.70 ms | 79.59% | 2 |
| Stereo experiment | 26.75 | 37.35 ms | 88.97% | 1 |

Fleet fps uses all player-controlled frames with at least 8,000 draws. The matched columns compare 14 shared draw-count ranges, weighted by the smallest sample in each range. The flights varied in length and combat activity.

The mixer used 238 microseconds of CPU time per audio block across complete gameplay samples, down from 323 and 306. For samples averaging at least 6,500 draws per frame, it took 241 microseconds versus 243 and 228. The savings did not hold in heavy combat. The existing audio path stays in place.

### Does a larger graphics cache keep Rogue Leader at 30 fps over Endor?

The fleet fight still dipped below 30 fps. Two flights on the RG CubeXX used the same three-buffer executable, graphics settings and controls with different startup caches.

| Prepared pipelines | Controlled flight fps | Slowest 5 s in fps | Worst controlled frame | Fleet fps | Late fleet frames | Matched fleet frame time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 804 (R698) | 32.92 | 24.22 | 73.45 ms | 25.97 | 344 of 386 | 38.33 ms |
| 833 (R702) | 33.05 | 23.32 | 72.91 ms | 26.93 | 181 of 221 | 37.00 ms |

Fleet frames include at least 8,000 draws. We compared 14 shared groups of 100 draws each, weighted by the smaller sample in each group (total weight 204). The larger cache had a faster fleet result and a slower five-second low. A single pair of runs cannot establish how much the cache contributed.

Both runs also had 14 intervals over 100 ms during scenes or transitions after flight first began. The longest lasted 498.62 and 308.52 ms respectively. Those pauses are visible to the player and sit outside the controlled flight figures.

In a separate diagnostic flight with the expanded cache (R708), the seven Dawn cache misses spanned 331.02 ms in total. Only 0.78 ms overlapped active flight, in a 25.41 ms frame. That leaves the sustained fleet slowdown unexplained. The player build is unchanged.

### Does a third upload buffer fix stuttering in Rogue Leader on the RG CubeXX?

**With a third buffer, one full flight had no pauses over 100 ms. Heavy combat still slowed below 30 fps.** We timed Endor from the start of controlled play, and counted a fleet frame whenever the game issued at least 8,000 draws. A frame is late if it takes longer than 1/30 second.

| Endor test | Full flight fps | Lowest 5 s | Longest frame | Over 100 ms | Fleet fps | Late fleet frames | Matched fleet time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Two buffers (R692) | 32.10 | 25.08 | 113.76 ms | 17 | 27.42 | 178 / 222 | 36.39 ms |
| Same build again (R696) | 33.33 | 26.40 | 198.49 ms | 9 | 27.27 | 173 / 221 | 36.56 ms |
| Three buffers (R698) | 32.92 | 24.22 | 73.45 ms | 0 | 25.97 | 344 / 386 | 38.57 ms |
| Two or three buffers (R700) | 31.35 | 23.09 | 193.53 ms | 5 | 26.05 | 229 / 260 | 38.47 ms |

The two-buffer build combines faster index scans with reuse of unchanged textures within a frame. R692 and R696 used the same executable. All four flights used the same startup data and graphics settings. The last column compares 14 shared groups of 100 draws each, weighted by the smallest number of frames in each group (total weight 175).

A separate two-buffer timing run (R694) found 54 frames longer than 60 ms where submission spent over 30 ms off the CPU. In every case, a single graphics buffer upload lasted at least 80% of that wait. The longest pause in that run had a different cause. The render thread used over 140 ms of CPU time.

R700 switched to two uniform buffers after frames with at least 7,400 draws and used three elsewhere. It chose two for 259 of 260 fleet frames and recorded 0 frames with an upload over 30 ms during controlled play. Fleet speed stayed close to the three-buffer result, and a 193.53 ms pause outside the fleet fight included 138.88 ms of CPU work on the render thread. The player build is unchanged.

### Do more cached programs or faster index scans smooth out Endor?

Neither test sustained 30 fps in the fleet battle. R658 and R690 used the same executable and 833 graphics pipelines. R690 added four previously observed programs to the startup cache. Both flights reported zero new compilations and zero omitted draws.

| Rogue Leader on RG CubeXX | Full flight fps | Lowest 5 s | Longest pause | Fleet fps | Late fleet frames |
| --- | ---: | ---: | ---: | ---: | ---: |
| R658, 495 cached programs | 32.49 | 25.53 | 109.05 ms | 27.21 | 181 / 222 |
| R690, 499 cached programs | 32.53 | 24.39 | 141.10 ms | 26.69 | 273 / 325 |
| R688, vectorized index scan | 31.21 | 24.52 | 189.84 ms | 25.54 | 306 / 331 |

The longest R690 pause came outside the fleet sample. The render thread spent 133.42 ms submitting that frame but used only 15.64 ms of CPU time. Finding what held up submission is the next step.

R688 used the original R614 startup data. Its vectorized path handled 45.88% of the measured scan calls. Across 13 shared groups of 100 draws, fleet frames took 38.44 ms on R688 versus 36.76 and 36.78 ms on the two control flights. Each group was weighted by its smallest count across the three flights (total weight 198). The player build is unchanged.

### Does the Endor fleet battle run at 30 fps on the RG CubeXX?

**The same build averaged 27.17 and 27.11 fps in heavy combat.** Both full flights averaged above 30 fps, but roughly four in five fleet frames missed the 33.33 ms deadline. The two tests used identical game executables, controller inputs and startup caches.

| Flight | Full flight fps | Lowest 5 s | Fleet fps | Late fleet frames | Slowest fleet frame | Matched frame time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R614 | 31.58 | 24.84 | 27.17 | 187 / 225 | 69.43 ms | 36.81 ms |
| R678 repeat | 32.25 | 25.76 | 27.11 | 191 / 239 | 64.11 ms | 36.87 ms |

The fleet sample includes every controlled frame with at least 8,000 game draws. The last column compares 13 shared groups of 100 draws, weighted by the smaller frame count in each group (total weight 203). The lowest five-second rate covers the full controlled flight.

The worst pauses occurred elsewhere during play. One frame took 229.55 ms on the first flight and another took 209.03 ms on the repeat. The render thread used 175.44 and 146.49 ms of CPU time respectively to submit those frames. Both the sustained combat slowdown and the isolated pauses still need work.

### Did shorter memory lookups help Rogue Leader in the Endor fleet battle?

**R674 had the best five-second minimum of these four flights. R614 was still faster in heavy combat.** R614 took 36.68 ms per frame at comparable draw counts. The 30 fps budget is 33.33 ms, and the slowest frames need larger improvements.

| CubeXX test | Fleet fps | Late fleet frames | Matched frame | Matched main CPU | Matched queue wait | Flight low 5 s | Flight p99 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Frame overlap (R614) | 27.17 | 187 / 225 | 36.68 ms | 31.59 ms | 1.24 ms | 24.84 | 56.00 ms |
| Smaller game code (R628) | 26.11 | 299 / 337 | 38.20 ms | 34.17 ms | 0.87 ms | 24.90 | 57.68 ms |
| Grouped command reads (R668) | 25.95 | 472 / 520 | 38.22 ms | 33.83 ms | 0.87 ms | 24.27 | 89.22 ms |
| Shorter memory lookup (R674) | 26.27 | 242 / 274 | 37.73 ms | 33.27 ms | 0.98 ms | 25.53 | 51.89 ms |

Each build flew once with the same startup caches. Fleet counts include all controlled frames with at least 8,000 game draws. The three matched columns use the 13 groups of 100 draws shared by these four runs, weighted by the smallest count per group (total weight 199). That selection changes with the builds under comparison. The final two columns cover every controlled section of each flight.

R672 measured direct memory access in the outer model routine for 238 complete fleet frames. In 92.91% of neighboring call pairs, both calls wrote to some of the same bytes. In 1.18% of pairs, the second call read an address written by the first without first overwriting that byte. The trace excluded direct stack operations and nested functions. It cannot establish which calls are safe to run in parallel. The game still runs those calls in order. The installed build is unchanged.

### Has Rogue Leader improved in the Endor fleet fight on RG CubeXX?

**Fleet combat rose from 23.69 fps to 27.17 fps between R538 and R614.** R614 still missed the 33.33 ms deadline on 187 of 225 heavy frames. The longest single pause across the controlled flight was worse, and the audio log recorded three gaps.

| Test | Fleet fps | Late fleet frames | Matched frame time | Matched FIFO wait | Flight low over 5 s | Longest flight frame | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Earlier build (R538) | 23.69 | 262 / 271 | 42.36 ms | 6.71 ms | 22.69 | 111.92 ms | 0 / 0 |
| Frame overlap and shared lists (R614) | 27.17 | 187 / 225 | 36.58 ms | 1.29 ms | 24.84 | 229.55 ms | 3 / 0 |
| Texture pages and vertex ranges (R656) | 26.73 | 258 / 297 | 37.13 ms | 1.16 ms | 25.08 | 190.30 ms | 1 / 0 |
| Texture pages and byte comparisons (R664) | 26.08 | 419 / 454 | 38.48 ms | 0.82 ms | 24.83 | 113.63 ms | 1 / 0 |
| Array and texture setup (R666) | 26.57 | 259 / 304 | 37.04 ms | 1.03 ms | 25.57 | 160.46 ms | 1 / 0 |

Each row covers one flight with the same startup caches. Fleet figures include frames with at least 8,000 game draws. The matched columns use 12 groups of 100 draws common to all five runs. Each group has the weight of its smallest sample across runs, for a total weight of 120. The last three columns cover all player-controlled sections.

R614 lets the game process part of the next frame while graphics work finishes. It also shares more unchanged command lists. Time waiting on the graphics command queue fell by 5.42 ms in the matched comparison. Other changes landed between these builds, so these runs cannot isolate the contribution of each one.

R664 had the shortest queue wait and the slowest matched frames of the four newer builds. R666 had the highest five-second minimum. None of these tests sustained 30 fps in combat. The installed build is unchanged.

### How close is Rogue Leader to 30 fps in Endor fleet combat?

**The best of three RG CubeXX flights averaged 27.26 fps during heavy combat.** That flight averaged 32.62 fps across all player-controlled sections, with 2,082 of 6,656 frames over 33.33 ms. Each row is one flight. The fleet columns include only frames with at least 8,000 game draws.

| Compiler training and preloaded pipelines | Fleet fps | Late fleet frames | Matched fleet mean | Flight fps | Lowest 5 s | Longest frame | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fleet combat, 804 (R614) | 27.17 | 187 / 225 | 36.76 ms | 31.58 | 24.84 | 229.55 ms | 3 / 0 |
| Fleet combat, 833 (R658) | 27.21 | 181 / 222 | 36.63 ms | 32.49 | 25.53 | 109.05 ms | 1 / 0 |
| Mixed workloads, 804 (R660) | 27.26 | 229 / 271 | 36.70 ms | 32.62 | 26.43 | 197.08 ms | 1 / 0 |

R614 and R658 ran the same executable. With 833 preloaded pipelines the longest frame fell to 109.05 ms, but the 99th percentile rose from 56.00 to 91.38 ms. R660 kept the 804-pipeline cache and used a mix of flight workloads to guide compiler optimization of 13 game modules. Its 99th percentile was 57.94 ms. Timing and audio columns on the right cover the whole controlled flight.

To compare similar workloads, we grouped heavy frames into 13 common bands of 100 draws. The matched means weight each band by the smallest frame count in that band across the three flights, for a total weight of 198. Only 0.13 ms separated the three means. None sustained 30 fps, and the installed build is unchanged.

### Did loading 21 more graphics pipelines prevent pauses in Endor?

**No. Long frames remained in both tests on the RG CubeXX.** We compared 804 and 825 preloaded pipelines. Within each pair the game executable and the set of preloaded shader programs were identical.

| Configuration and pipeline count | Fleet fps | Late fleet frames | Matched fleet mean | Flight fps | Lowest 5 s | Longest frame | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Cache tracing, 804 (R630) | 26.22 | 205 / 231 | 38.06 ms | 31.39 | 25.59 | 163.08 ms | 0 / 0 |
| Cache tracing, 825 (R632) | 25.41 | 368 / 389 | 38.78 ms | 30.60 | 22.40 | 174.72 ms | 5 / 0 |
| Three buffers, 804 (R618) | 25.92 | 356 / 404 | 38.29 ms | 32.05 | 24.50 | 185.87 ms | 0 / 0 |
| Three buffers, 825 (R636) | 26.18 | 309 / 347 | 37.94 ms | 33.19 | 25.11 | 63.71 ms | 0 / 0 |

In R630, two frames lasting 163.08 and 162.19 ms overlapped graphics cache misses for 118.09 and 125.99 ms. With the larger cache in R632, two other frames lasted 171.25 and 174.72 ms. They overlapped misses for 116.72 and 121.68 ms. All four frames had fewer than 8,000 draws. These measurements show when the work happened. They cannot tell us how long it blocked the game.

R618 and R636 used three buffers for shader parameters. Their longest controlled frame fell from 185.87 ms to 63.71 ms with the larger cache, but 309 of 347 fleet frames still ran late. Each row is one controlled flight. The late counts cover fleet frames with at least 8,000 draws and a 33.33 ms budget. The matched means use 13 common bands of 100 draws weighted by the smallest frame count in each band, with total weight 205. Flight timing and audio columns cover all controlled play. The installed build is unchanged.

### Can Rogue Leader queue texture copies and keep 30 fps in Endor?

**All four flights had late frames in fleet combat on the RG CubeXX.** We tested two changes separately and together. One lets the graphics worker queue a copy when the command cannot update the display. The other keeps unchanged memory pages available to that worker across frames. The game still waits for display copies and synchronization commands.

| Change | Fleet fps | Late fleet frames | Matched fleet mean | KiB copied per fleet frame | Flight fps | Lowest 5 s | Peak frame | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Reference (R614) | 27.17 | 187 / 225 | 36.74 ms | 126.67 | 31.58 | 24.84 | 229.55 ms | 3 / 0 |
| Keep unchanged pages (R624) | 26.50 | 254 / 283 | 37.41 ms | 156.78 | 31.95 | 24.60 | 180.32 ms | 2 / 0 |
| Queue texture copies (R644) | 25.15 | 354 / 377 | 39.53 ms | 807.62 | 32.42 | 17.31 | 150.70 ms | 2 / 0 |
| Both changes (R650) | 26.42 | 594 / 636 | 37.46 ms | 159.61 | 32.32 | 23.75 | 168.88 ms | 0 / 0 |

The worker consumed all 13,842 queued copies counted in R644 and 13,671 in R650 through the last recorded sample of each run. The KiB column measures memory copied to keep game data stable while the worker is reading it.

Fleet frames have at least 8,000 draws. For the matched mean, we grouped them into bands of 100 draws and weighted each of the 12 shared bands by its smallest count across runs. The combined weight was 206. The lowest five seconds, longest frame and audio counts cover the whole controlled flight. Each build had one run, with differences in the flight path and workload. The installed build is unchanged.

### Did direct memory reads improve Rogue Leader in the Endor fleet fight?

**The reference build remained fastest in the fleet fight at 27.17 fps.** A diagnostic counted an average of 45,863 virtual memory reads per frame across 280 fleet frames on the RG CubeXX. Both subsequent tests let the CPU read those pages directly. The game kept its normal write checks. Neither test met the 33.33 ms frame budget consistently, so the installed build is unchanged.

| Change from the reference | Fleet fps | Late fleet frames | Flight fps | Lowest 5 s | Flight p99 | Peak frame | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Reference with larger display lists | 27.17 | 187 / 225 | 31.58 | 24.84 fps | 56.00 ms | 229.55 ms | 3 / 0 |
| Count memory reads during play | 25.41 | 274 / 285 | 32.70 | 24.47 fps | 50.58 ms | 119.19 ms | 0 / 0 |
| Read directly within each page | 25.41 | 271 / 289 | 32.45 | 24.51 fps | 56.21 ms | 138.40 ms | 2 / 0 |
| Also read across adjacent pages | 26.08 | 206 / 225 | 30.77 | 24.34 fps | 56.76 ms | 118.62 ms | 0 / 0 |

The two direct-read builds passed 2,189 and 2,235 live page comparisons respectively. For a closer comparison we grouped fleet frames with at least 8,000 draws into bands of 100 draws. The four flights shared 13 bands. Weighting each band by its smallest frame count across the flights gave a combined weight of 167. Mean frame times in table order were 36.92, 39.60, 39.15 and 38.21 ms. The diagnostic includes the cost of counting reads. Each flight followed a separate run of the same controller script.

### Did more command reuse keep Rogue Leader at 30 fps in Endor?

**The fleet fight still fell below 30 fps on all four RG CubeXX flights.** One change let the renderer reuse drawing commands when the vertex sizes still matched. It passed 1,891 runtime checks and reused 108,021 more lists by the last counter sample. That run still took 37.77 ms per frame at comparable draw counts. The player build is unchanged.

| Change from the 256 KiB, two-buffer setup | Fleet fps | Late fleet frames | Flight fps | Lowest 5 s | Flight p99 | Peak frame | Audio gaps / drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Reference flight from the table below | 27.17 | 187 / 225 | 31.58 | 24.84 fps | 56.00 ms | 229.55 ms | 3 / 0 |
| Faster matrix and point operations in local memory | 25.15 | 340 / 358 | 31.95 | 23.95 fps | 51.67 ms | 113.69 ms | 0 / 0 |
| Keep frequently read pages available to the renderer | 26.50 | 254 / 283 | 31.95 | 24.60 fps | 82.56 ms | 180.32 ms | 2 / 0 |
| Reuse lists with matching vertex sizes | 26.29 | 256 / 278 | 30.09 | 24.31 fps | 60.67 ms | 109.12 ms | 1 / 0 |

Each row covers one flight. Fleet frames have at least 8,000 incoming draws. Late frames exceed 1/30 second. To compare similar workloads, we grouped fleet frames in bands of 100 draws and weighted each band by its smallest count across the four flights. The 12 common bands had a combined weight of 151 frames. Mean frame times in table order were 36.91, 39.30, 37.62 and 37.77 ms. Enemy positions and effects can still vary within each band.

### How much does reusing larger display lists help in the Endor fleet fight?

**Rogue Leader reached 27.17 fps in the fleet fight on the RG CubeXX.** Even on that flight, 187 of 225 fleet frames took longer than 33.33 ms. The player build is unchanged.

The game sends lists of drawing commands to a worker. We tested keeping unchanged lists up to 256 KiB instead of 64 KiB. The worker can keep using its own copy while the game updates memory. Once the game writes to a watched page, later commands use the normal copy path.

| List limit | Uniform buffers | Fleet fps | Late fleet frames | Flight fps | Lowest 5 s | Flight p99 | Peak frame | Audio gaps / drops |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 64 KiB | 2 | 26.89 | 189 / 227 | 32.42 | 24.28 fps | 54.65 ms | 208.20 ms | 2 / 0 |
| 256 KiB | 2 | 27.17 | 187 / 225 | 31.58 | 24.84 fps | 56.00 ms | 229.55 ms | 3 / 0 |
| 64 KiB | 3 | 25.84 | 215 / 237 | 33.73 | 24.43 fps | 45.64 ms | 99.24 ms | 0 / 0 |
| 256 KiB | 3 | 25.92 | 356 / 404 | 32.05 | 24.50 fps | 46.92 ms | 185.87 ms | 0 / 0 |

The two 64 KiB rows reuse the earlier measurements below. Each row represents one flight. The three-buffer runs also timed uploads. Across 13 shared bands of 100 incoming draws at 8,000 draws or more, weighted by the smallest sample in each band, the effective sample was 166 frames. Mean frame times in table order were 36.84, 36.42, 38.87 and 38.18 ms. Those small differences need repeat tests.

In the last row, no measured buffer write of at least 4 KiB took longer than 5.34 ms. Three graphics submissions still took over 60 ms. None of those three contained a measured buffer write lasting 3 ms or longer.

### Does a third uniform buffer help Rogue Leader on the RG CubeXX?

Three buffers cut the longest measured upload from 81.38 ms to 6.46 ms in these Battle of Endor tests. The full flight averaged **33.73 fps** and its slowest five seconds averaged **24.43 fps**. In the fleet fight, 215 of 237 frames still missed the 30 fps deadline. The player build is unchanged.

| Uniform buffers | Longest upload | Submissions over 60 ms | Flight fps | Late flight frames | Flight p99 | Fleet fps | Late fleet frames |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 81.38 ms | 38 | 32.24 | 2273 / 6462 | 53.24 ms | 25.75 | 247 / 270 |
| 3 | 6.46 ms | 0 | 33.73 | 1978 / 6932 | 45.64 ms | 25.84 | 215 / 237 |
| 4 | 6.08 ms | 2 | 30.86 | 2666 / 5926 | 50.78 ms | 25.33 | 260 / 281 |

Each run used the same two geometry buffers per stream. Each extra uniform buffer costs 12 MiB. The probe timed writes of at least 4 KiB. All three runs recorded zero audio gaps and zero dropped audio blocks during the controlled flight.

The two and four buffer runs are the same measurements reported below. Each configuration has only one flight. For a closer comparison, we grouped fleet frames with at least 8,000 incoming draws into bands of 100 draws. Weighting each of the 13 shared bands by its smallest sample gave an effective sample of 190 frames. Mean frame times were 38.60, 38.84 and 39.56 ms respectively. The game thread alone used 33.32 ms of CPU time with three buffers, leaving little room for waits within a 33.33 ms frame.

### What improved Rogue Leader frame pacing in the Battle of Endor?

**The best run averaged 26.89 fps in the fleet fight on the RG CubeXX.** It averaged 32.42 fps over the controlled flight. Even in that run, 189 of 227 fleet frames took longer than 33.33 ms. The installed build is unchanged.

The renderer now records which geometry arrays are active at the start of a frame and when a binding changes. It can use this information when the game moves on to the next frame. The two timed upload tests used this same change. They kept two sets of geometry and index data while rotating through four or two buffers for shader settings.

| Endor run | Fleet fps | Late fleet frames | Copy time per fleet frame | Flight fps | Lowest 5 s | Flight p99 | Longest frame | Audio gaps / dropped blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Previous run | 25.67 | 258 / 300 | 0.51 ms | 31.61 | 22.67 fps | 73.18 ms | 244.27 ms | 0 / 0 |
| Track array changes | 26.89 | 189 / 227 | 0.55 ms | 32.42 | 24.28 fps | 54.65 ms | 208.20 ms | 2 / 0 |
| Timed uploads, four buffers | 25.33 | 260 / 281 | 1.55 ms | 30.86 | 24.50 fps | 50.78 ms | 188.34 ms | 0 / 0 |
| Timed uploads, two buffers | 25.75 | 247 / 270 | 1.42 ms | 32.24 | 25.23 fps | 53.24 ms | 166.89 ms | 0 / 0 |

Fleet frames have at least 8,000 incoming draws. All 1,106,626 checked reads fell within the recorded ranges across the four samples. Matching load across 12 shared groups of 100 draws, weighted by the smallest sample in each group, gives an effective weight of 158 frames. The first two runs averaged 38.87 and 36.99 ms per frame. Time on the game thread CPU was almost identical at 32.41 and 32.42 ms, while its wait for graphics fell from 4.48 to 2.78 ms. The runs varied in scene timing and the amount of data copied.

With two buffers, 36 of the 38 graphics submissions over 60 ms contained a slow write matching the size of that frame's shader settings. The longest measured write took 81.38 ms. With four buffers, the longest measured write took 6.08 ms. These timings cover uploads of at least 4 KiB. The long writes occurred outside the fleet sample. Four buffers used an extra 24 MiB and the fleet average was lower, so that change remains experimental.

### Can Rogue Leader keep 30 fps in the Endor fleet battle?

**The fastest of four RG CubeXX tests averaged 25.75 fps in the fleet battle.** Its full flight averaged 32.41 fps, but 220 of 240 fleet frames took longer than 33.33 ms. The installed build is unchanged.

The game can start preparing the next frame while the graphics workers finish the previous one. To keep both frames consistent, the first test copied the data the workers might still read. The second reused protected memory when the underlying bytes had stayed unchanged. The third test added paired transforms and reused command lengths. The fourth also passed protected command lists by reference.

| Test | Fleet fps | Late fleet frames | Copy time per fleet frame | Flight fps | Lowest 5 s | Flight p99 | Longest frame | Audio gaps / dropped blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Overlap | 24.25 | 225 / 227 | 2.93 ms | 29.90 | 23.54 fps | 59.22 ms | 193.26 ms | 1 / 0 |
| + Protected arrays | 25.75 | 220 / 240 | 0.53 ms | 32.41 | 25.33 fps | 54.30 ms | 172.85 ms | 1 / 0 |
| + Paired transforms and lengths | 25.17 | 222 / 232 | 1.54 ms | 31.98 | 24.30 fps | 54.58 ms | 166.73 ms | 0 / 0 |
| + Command references | 25.67 | 258 / 300 | 0.51 ms | 31.61 | 22.67 fps | 73.18 ms | 244.27 ms | 0 / 0 |

Each row covers one controller run using the same 416 × 312 scene settings, 804 prepared pipelines and 495 cached GL programs. Flight measurements use consecutive presentations while the player has control. Each rolling five-second window stays within one continuous segment. Fleet frames have at least 8,000 raw draws. All 810,822 checked fleet reads fell within the recorded memory ranges. This checks coverage only.

At comparable loads, the first and last tests averaged 41.01 and 38.57 ms per frame. That comparison weights 11 shared groups of 100 draws by the smallest sample in each group, for a total weight of 173. In those same groups in the last test, the game thread spent 32.43 ms on the CPU and waited 4.51 ms for the graphics worker on average. The two longest stalls in that flight occurred outside the fleet sample. Graphics submission took 209 and 137 ms on those frames. Reducing those stalls and the steady cost of fleet frames are separate priorities.

## 2026-12-25

### Does reusing command lengths help Rogue Leader on the RG CubeXX?

**The Endor fleet battle averaged 24.36 fps with command length reuse, up from 23.69 fps with the same renderer scanning every list.** Only 4 of 221 fleet frames met the 33.33 ms deadline. The 32.34 fps whole-flight average includes lighter scenes. The installed build is unchanged.

The **command_lengths** build starts with **paired_references** and reuses the length of a complete graphics command list when its bytes are protected, the input configuration matches and there are no side effects to replay in the scanner. The renderer still receives the commands in order. Through the last report, including loading, 285,245 of 655,360 lists used this path. The scanner repeated 4,762 of those checks independently.

All three runs used the same controller routine, 416 × 312 scene, audio, 495 prepared GL programs and 804 pipelines. The two reference flights are the ones used in the earlier paired transform tests. No new GL programs compiled in any of these runs. The new flight logged one audio gap and zero dropped blocks.

At similar draw counts, **command_lengths** reduced game thread CPU time from 31.16 to 30.41 ms and graphics submission CPU time from 20.47 to 18.72 ms. Waiting for the GX worker rose from 2.77 to 4.04 ms. These costs can overlap. Frame time fell from 42.05 to 41.15 ms, while the share of late frames rose from 96.57% to 98.23%. One flight per build leaves the size of the gain uncertain.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| prepared_control | 31.18 | 22.14 | 2,701 / 6,447 | 351 / 359 | 42.66 | 33.62 | 6.49 | 21.57 |
| paired_references | 31.28 | 22.69 | 2,481 / 6,237 | 262 / 271 | 42.21 | 31.28 | 6.34 | 21.50 |
| command_lengths | 32.34 | 23.69 | 2,231 / 6,548 | 217 / 221 | 41.05 | 30.42 | 5.71 | 19.77 |

**prepared_control** used over 33.33 ms of game thread CPU time in 176 of 359 fleet frames. The draw phase exceeded that time on 134. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,124,916 of 30,670,848 visibility checks through the last sample, including loading. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 12.83 seconds.

**paired_references** used over 33.33 ms of game thread CPU time in 32 of 271 fleet frames. The draw phase exceeded that time on 18. Audio gaps totaled 0 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,551,798 of 29,884,416 visibility checks through the last sample, including loading. Through the last report, 7,295 of 3,473,408 point transforms were checked against the original. Through the last report, 4,735 of 2,162,688 matrix transforms were checked against the original. The test checked 2,229 references against the original bytes through the last report. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 10.22 seconds.

**command_lengths** used over 33.33 ms of game thread CPU time in 8 of 221 fleet frames. The draw phase exceeded that time on 4. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,437,965 of 30,146,560 visibility checks through the last sample, including loading. Through the last report, 7,423 of 3,538,944 point transforms were checked against the original. Through the last report, 4,607 of 2,097,152 matrix transforms were checked against the original. The test checked 2,398 references against the original bytes through the last report. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 9.04 seconds.

**Fleet frames at similar draw counts.** The three flights shared 12 groups of 100 draws each, with a total weight of 174 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | GX wait ms | Submit CPU ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| prepared_control | 42.29 | 32.91 | 32.06 | 6.87 | 1.43 | 21.95 | 96.80% |
| paired_references | 42.05 | 31.16 | 30.31 | 6.29 | 2.77 | 20.47 | 96.57% |
| command_lengths | 41.15 | 30.41 | 29.55 | 5.79 | 4.04 | 18.72 | 98.23% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py prepared_control paired_references command_lengths` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py --stages prepared_control paired_references command_lengths` for the same mix of 100-draw groups.

### Can smaller vertex uploads speed up the Endor battle on RG CubeXX?

**The fleet battle averaged 23.44 fps with the original uploads, 23.59 fps with smaller texture coordinate uploads and 22.58 fps with smaller uploads across all vertex attributes.** Whole-flight averages above 31 fps include lighter sections. No build sustained 30 fps in the fleet.

The same controller routine flew all three tests at 416 × 312 with audio enabled. Each started with 495 prepared GL programs and 804 pipelines. No new programs compiled. The control is the same flight used in the paired transform comparison below.

- **texture_coords** rounds two large texture coordinate allocations to 256-byte boundaries.
- **line_uploads** rounds vertex attribute transfers larger than 256 bytes to 64-byte boundaries.

Both versions retain the requested vertex range and its 16-byte read allowance within mapped memory. Smaller allocations can require a second transfer as later draws reference more vertices. The first variant averaged 72 such extensions per fleet frame. The broader variant averaged 705. The byte counters compare each individual request with its original rounding, so they do not measure total traffic across builds.

At similar draw counts, the broad change reduced time waiting for graphics commands from 6.92 to 5.65 ms. Game CPU time and waiting for the GX worker both increased. Mean frame time rose from 42.37 to 44.27 ms. The narrow change was within 0.1 ms of the control. These are single flights. The installed build is unchanged.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| prepared_control | 31.18 | 22.14 | 2,701 / 6,447 | 351 / 359 | 42.66 | 33.62 | 6.49 | 21.57 |
| texture_coords | 31.66 | 22.86 | 2,510 / 6,407 | 258 / 259 | 42.38 | 32.06 | 6.67 | 19.52 |
| line_uploads | 31.42 | 20.50 | 2,451 / 6,395 | 316 / 318 | 44.29 | 33.95 | 5.68 | 21.85 |

**prepared_control** used over 33.33 ms of game thread CPU time in 176 of 359 fleet frames. The draw phase exceeded that time on 134. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,124,916 of 30,670,848 visibility checks through the last sample, including loading. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 12.83 seconds.

**texture_coords** used over 33.33 ms of game thread CPU time in 51 of 259 fleet frames. The draw phase exceeded that time on 34. Audio gaps totaled 0 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,158,179 of 29,622,272 visibility checks through the last sample, including loading. The renderer skipped 122.25 KiB of unused vertex data per fleet frame on average. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 11.80 seconds.

**line_uploads** used over 33.33 ms of game thread CPU time in 164 of 318 fleet frames. The draw phase exceeded that time on 129. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,447,683 of 29,884,416 visibility checks through the last sample, including loading. The renderer skipped 1494.94 KiB of unused vertex data per fleet frame on average. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 12.96 seconds.

**Fleet frames at similar draw counts.** The three flights shared 12 groups of 100 draws each, with a total weight of 216 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | GX wait ms | Submit CPU ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| prepared_control | 42.37 | 32.93 | 32.08 | 6.92 | 1.50 | 21.91 | 96.46% |
| texture_coords | 42.30 | 31.99 | 31.11 | 6.61 | 2.57 | 18.86 | 99.64% |
| line_uploads | 44.27 | 33.77 | 32.88 | 5.65 | 2.62 | 21.38 | 99.37% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py prepared_control texture_coords line_uploads` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py --stages prepared_control texture_coords line_uploads` for the same mix of 100-draw groups.

### Does copying less data improve the Endor fleet battle on RG CubeXX?

**The combined build averaged 23.69 fps in the fleet battle, with 262 of 271 frames over 33.33 ms.** It averaged 31.28 fps across the full flight. Its slowest five seconds averaged 22.69 fps.

All three runs used the same 416 × 312 scene, audio, controller inputs and prepared graphics data. Startup supplied 495 GL programs, 804 pipelines and 1,344 Dawn cache entries. The game compiled no new GL programs during these flights.

- **prepared_control** provides the baseline with the larger startup caches.
- **paired_transforms** uses ARM NEON for two frequent point and matrix calculations. The original routines handle unsupported inputs and check a sample of the new results.
- **paired_references** adds references to a private copy of protected command data. The game still copies other commands and preserves their order. Across loading and flight, 285,219 references avoided 2,317,803,488 bytes of copying through the last report.

At comparable fleet loads, game thread CPU time fell from 33.24 to 31.17 ms in the combined test. Waiting for the GX worker rose from 1.43 to 2.68 ms. Mean frame time changed by only 0.27 ms. One flight per build leaves that difference within plausible run variation. We have kept the installed build unchanged.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| prepared_control | 31.18 | 22.14 | 2,701 / 6,447 | 351 / 359 | 42.66 | 33.62 | 6.49 | 21.57 |
| paired_transforms | 31.25 | 20.96 | 2,575 / 6,379 | 340 / 342 | 43.79 | 34.27 | 7.11 | 23.56 |
| paired_references | 31.28 | 22.69 | 2,481 / 6,237 | 262 / 271 | 42.21 | 31.28 | 6.34 | 21.50 |

**prepared_control** used over 33.33 ms of game thread CPU time in 176 of 359 fleet frames. The draw phase exceeded that time on 134. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,124,916 of 30,670,848 visibility checks through the last sample, including loading. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 12.83 seconds.

**paired_transforms** used over 33.33 ms of game thread CPU time in 166 of 342 fleet frames. The draw phase exceeded that time on 141. Audio gaps totaled 0 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,572,644 of 30,146,560 visibility checks through the last sample, including loading. Through the last report, 7,423 of 3,538,944 point transforms were checked against the original. Through the last report, 4,735 of 2,162,688 matrix transforms were checked against the original. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 14.67 seconds.

**paired_references** used over 33.33 ms of game thread CPU time in 32 of 271 fleet frames. The draw phase exceeded that time on 18. Audio gaps totaled 0 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,551,798 of 29,884,416 visibility checks through the last sample, including loading. Through the last report, 7,295 of 3,473,408 point transforms were checked against the original. Through the last report, 4,735 of 2,162,688 matrix transforms were checked against the original. The test checked 2,229 references against the original bytes through the last report. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 10.22 seconds.

**Fleet frames at similar draw counts.** The three flights shared 12 groups of 100 draws each, with a total weight of 222 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | GX wait ms | Submit CPU ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| prepared_control | 42.48 | 33.24 | 32.38 | 6.67 | 1.43 | 21.26 | 97.19% |
| paired_transforms | 43.74 | 34.17 | 33.32 | 7.03 | 1.33 | 22.52 | 99.29% |
| paired_references | 42.21 | 31.17 | 30.31 | 6.42 | 2.68 | 20.44 | 97.24% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py prepared_control paired_transforms paired_references` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py --stages prepared_control paired_transforms paired_references` for the same mix of 100-draw groups.

### Can preparing shaders prevent a one-second hitch on Endor?

**The longest frame fell from 1,126.54 ms to 101.10 ms in a repeat with a larger cache.** No graphics programs compiled during the repeat. Both runs still averaged about 22 fps in the fleet battle on the RG CubeXX.

These two flights use the same executable, 416 × 312 scene, sound, controls and detail settings. The renderer tests small triangle strips against a conservative size bound. If that check is inconclusive, the original projection code decides what to draw.

| Startup data | GL programs supplied | Dawn entries | Pipelines built | Startup time | Low 1 s | Longest frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| projection_test | 468 | 1,302 | 774 | 4.4 s | 0.89 fps | 1,126.54 ms |
| projection_prepared | 495 | 1,344 | 804 | 4.6 s | 19.51 fps | 101.10 ms |

The first run recorded an 886.1 ms program compilation. Its worst interval included 1,061.35 ms in graphics submission and occurred at 6,338 draws. It counts toward the full flight, below the 8,000-draw cutoff for the fleet comparison. The larger set includes the missing program. All three cache inputs changed together, so this pair cannot separate their individual effects.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| projection_test | 30.83 | 18.49 | 2,493 / 6,294 | 268 / 269 | 44.89 | 34.61 | 7.75 | 22.50 |
| projection_prepared | 30.60 | 20.76 | 2,722 / 6,346 | 544 / 545 | 45.62 | 37.29 | 5.70 | 20.99 |

**projection_test** used over 33.33 ms of game thread CPU time in 197 of 269 fleet frames. The draw phase exceeded that time on 143. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,551,734 of 28,835,840 visibility checks through the last sample, including loading. The bounded projection test accepted 7,970,411 of 20,185,088 eligible strips and checked 16,589 decisions against the original code. The last cache report recorded 1 additional program compilation. The longest unbroken sequence of late frames lasted 18.84 seconds.

**projection_prepared** used over 33.33 ms of game thread CPU time in 480 of 545 fleet frames. The draw phase exceeded that time on 421. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,993,932 of 30,408,704 visibility checks through the last sample, including loading. The bounded projection test accepted 8,827,269 of 21,757,952 eligible strips and checked 18,262 decisions against the original code. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 16.12 seconds.

**Fleet frames at similar draw counts.** The two flights shared 12 groups of 100 draws each, with a total weight of 262 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | GX wait ms | Submit CPU ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| projection_test | 44.89 | 34.62 | 33.75 | 7.74 | 1.49 | 21.34 | 99.62% |
| projection_prepared | 45.17 | 36.11 | 35.25 | 6.25 | 1.71 | 20.98 | 99.66% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py projection_test projection_prepared` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py --stages projection_test projection_prepared` for the same mix of 100-draw groups.

### Does caching vertex bounds keep the Endor fleet fight at 30 fps?

The vertex bounds test averaged 31.52 fps across the full flight. During the fleet battle, 291 of 297 frames with at least 8,000 draws missed the 33.33 ms deadline. The slowest five seconds averaged 22.81 fps.

Both RG CubeXX tests use the protected display lists from **repeat_lists** with the standard 416 × 312 scene, sound and 468 prepared graphics programs. The game still submits every draw in order and waits at the same synchronization points.

- **decoded_lists** remembers the draw count and vertex count for lists containing only draws with a single vertex format and padding. The game checks that the list remains protected and the vertex stride matches.
- **cached_bounds** stores the largest index for each vertex array in the private copy of a draw. It checks the current layout, buffer size and stride, repeating the scan when necessary.

At comparable fleet loads, the two tests cut submission CPU time by 2.53 and 2.75 ms relative to **profile_batches**. Overall frame time improved by just 0.35 and 0.09 ms. These are individual runs, so differences this small may be run variation. The reuse counters include loading.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| decoded_lists | 30.64 | 21.57 | 2,590 / 6,153 | 248 / 251 | 41.95 | 30.77 | 6.00 | 20.09 |
| cached_bounds | 31.52 | 22.81 | 2,538 / 6,411 | 291 / 297 | 42.59 | 31.49 | 7.09 | 19.81 |

**decoded_lists** used over 33.33 ms of game thread CPU time in 20 of 251 fleet frames. The draw phase exceeded that time on 11. Audio gaps totaled 9 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,557,124 of 30,932,992 visibility checks through the last sample, including loading. The game thread reused 297,249 of 299,194 eligible lists through the last sample, covering 12,329,212 draws. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 11.66 seconds.

**cached_bounds** used over 33.33 ms of game thread CPU time in 52 of 297 fleet frames. The draw phase exceeded that time on 26. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,207,901 of 30,670,848 visibility checks through the last sample, including loading. The graphics worker reused index bounds for 11,844,859 of 13,631,488 eligible draws through the last sample, covering 262,444,636 vertices. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 9.99 seconds.

**Fleet frames at similar draw counts.** The three flights shared 12 groups of 100 draws each, with a total weight of 224 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | GX wait ms | Submit CPU ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| profile_batches | 42.44 | 32.73 | 31.90 | 7.02 | 1.54 | 21.68 | 98.10% |
| decoded_lists | 42.09 | 30.74 | 29.89 | 6.06 | 4.21 | 19.15 | 98.96% |
| cached_bounds | 42.35 | 31.35 | 30.47 | 7.01 | 2.70 | 18.93 | 97.93% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py decoded_lists cached_bounds` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py --stages profile_batches decoded_lists cached_bounds` for the same mix of 100-draw groups.

### Can reusing display lists keep Rogue Leader at 30 fps during the Endor fleet battle?

Rechecking lists that first appeared during loading saved 54.54% of eligible copy traffic. At similar fleet loads the game thread used 1.97 ms less CPU time per frame than **profile_batches**. The wait for the graphics worker rose by 2.17 ms. The mean frame interval improved from 42.69 to 41.49 ms, but 96.37% of matched fleet frames still missed 30 fps.

The RG CubeXX rendered the 416 × 312 scene with sound and 468 prepared graphics programs. Both trials pass a reference to an immutable copy of a repeated command list when the original pages are still protected against writes. Other commands still go through the usual queue. The game still waits for the graphics worker at synchronization points.

- **held_lists** records lists seen repeatedly in flight.
- **repeat_lists** also retries lists seen during loading and uses a larger lookup table.

The reuse counters include loading. The fleet columns count frames with at least 8,000 raw draws.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| held_lists | 30.34 | 22.43 | 2,623 / 6,071 | 222 / 227 | 41.95 | 32.03 | 5.43 | 22.49 |
| repeat_lists | 30.42 | 23.08 | 2,647 / 5,840 | 256 / 263 | 41.65 | 30.77 | 5.98 | 20.49 |

**held_lists** used over 33.33 ms of game thread CPU time in 35 of 227 fleet frames. The draw phase exceeded that time on 21. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,084,770 of 30,408,704 visibility checks through the last sample, including loading. Through the last sample, 185,683 of 2,490,368 requests used the stored list. That saved 1,299,727,808 of 4,725,431,520 eligible bytes (27.50%). All 1,451 sampled lists matched the original bytes. The last cache report recorded 2 additional program compilations. The longest unbroken sequence of late frames lasted 17.52 seconds.

**repeat_lists** used over 33.33 ms of game thread CPU time in 21 of 263 fleet frames. The draw phase exceeded that time on 9. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 23,098,225 of 31,457,280 visibility checks through the last sample, including loading. Through the last sample, 321,751 of 2,490,368 requests used the stored list. That saved 2,617,463,744 of 4,799,358,496 eligible bytes (54.54%). All 2,514 sampled lists matched the original bytes. The last cache report recorded 3 additional program compilations. The longest unbroken sequence of late frames lasted 12.37 seconds.

**Fleet frames at similar draw counts.** The three flights shared 12 groups of 100 draws each, with a total weight of 188 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | GX wait ms | Submit CPU ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| profile_batches | 42.69 | 32.73 | 31.89 | 7.26 | 1.53 | 21.83 | 99.00% |
| held_lists | 41.90 | 31.92 | 31.10 | 5.41 | 2.64 | 21.40 | 97.54% |
| repeat_lists | 41.49 | 30.76 | 29.92 | 5.94 | 3.70 | 19.66 | 96.37% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py held_lists repeat_lists` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py --stages profile_batches held_lists repeat_lists` for the same mix of 100-draw groups.

### How much would it cost to copy Endor graphics data before the game reuses it?

Moving work off the game thread means keeping the renderer’s inputs valid after the game starts changing memory again. In fleet combat on the RG CubeXX, copying all the textures took **14.30 ms** per sampled frame. Keeping a private copy of unchanged pages brought that cost down to **1.59 ms**. The game still waited for the renderer in every test.

These numbers measure the added work. The tests kept the game’s actual memory reads, draw order and synchronization in place. They used one frame in twelve for each of three modes. The first recorded the ranges, the second also copied geometry and palettes, and the third added textures. Only frames with at least 8,000 draws during controlled flight and a single draw completion signal are included.

| Run and mode | Frames | Mean draws | Geometry ms | Textures ms | Final queue wait ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Copy all, record only | 30 | 8,691 | 0.07 | 0.01 | 5.67 |
| Copy all, geometry and palettes | 29 | 8,695 | 2.29 | 0.01 | 3.00 |
| Copy all, including textures | 28 | 8,701 | 2.24 | 14.30 | 1.65 |
| Reuse pages, record only | 23 | 8,628 | 0.12 | 0.01 | 4.33 |
| Reuse pages, geometry and palettes | 22 | 8,632 | 2.62 | 0.01 | 2.08 |
| Reuse pages, including textures | 23 | 8,694 | 2.44 | 1.59 | 1.36 |

With reuse enabled, 8,055 of 8,795 KiB of texture ranges on the average fleet sample already had an unchanged copy. Only pages that remained protected qualified. A write permanently disqualified the affected page. Sampled byte comparisons found zero mismatches across the run.

The queue can get shorter because copying delays the game thread. For example, in the second run the mean wait for the graphics bridge rose from 5.58 to 9.28 ms as the final queue wait fell. The timings overlap. A full implementation still needs a separate test of frame pacing, audio and input response.

Run the following command from the repository root to recalculate the table from [the recorded intervals](docs/endor-capture.csv).

~~~sh
python -B docs/endor_capture.py
~~~

### Does reserving geometry storage for battle improve Endor frame pacing?

Reserving space for busy scenes more than doubled the share of repeated attribute bytes that the renderer could reuse. At comparable fleet loads, submission took 3.85 ms less CPU time, but the wait for the command queue grew by 0.85 ms. The mean frame interval went from 42.74 to 43.29 ms. Storing merged vertex groups instead took 44.61 ms. Both experiments missed 30 fps on over 99% of matched frames.

The RG CubeXX used a 416×312 scene, sound and 468 prepared graphics programs. Both experiments keep 2 MiB per graphics stream for repeat requests. They start storing data when at least eight of the last twelve frames each have 1 MiB of storage requests, at least 448 draw calls and at least 1,700 calls including merges. A byte comparison must succeed before reuse.

- **late_arrays** stores indexed attributes. It reused 88.99% of eligible bytes in busy windows, up from 30.70% with **resident_arrays**.
- **late_vertices** stores final groups of vertices after consecutive draws have merged. It reused 34.95% of eligible bytes in busy windows.

Reuse counts cover complete 60-frame windows averaging at least 8,000 raw draws. The three runs contributed 300, 360 and 420 frames respectively. A byte can be requested several times. The fleet columns below instead count individual frames with at least 8,000 raw draws.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| late_arrays | 31.52 | 21.46 | 2,548 / 6,382 | 287 / 288 | 43.34 | 32.13 | 8.09 | 18.88 |
| late_vertices | 30.45 | 19.80 | 2,725 / 6,286 | 467 / 467 | 45.36 | 34.49 | 6.94 | 20.46 |

**late_arrays** used over 33.33 ms of game thread CPU time in 79 of 288 fleet frames. The draw phase exceeded that time on 60. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,184,531 of 29,622,272 visibility checks through the last sample, including loading. Through frame 9,060, 518,456 of 643,199 eligible requests matched stored data. They accounted for 83.98% of requested bytes after activation. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 12.90 seconds.

**late_vertices** used over 33.33 ms of game thread CPU time in 256 of 467 fleet frames. The draw phase exceeded that time on 218. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,293,204 of 30,670,848 visibility checks through the last sample, including loading. Through frame 8,940, 106,698 of 231,584 eligible requests matched stored data. They accounted for 39.10% of requested bytes after activation. All 34,808 sampled vertex groups matched their original bytes. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 14.87 seconds.

**Fleet frames at similar draw counts.** The three flights shared 12 groups of 100 draws each, with a total weight of 260 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | GX wait ms | Submit CPU ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| profile_batches | 42.74 | 32.88 | 32.04 | 7.16 | 1.54 | 21.79 | 98.77% |
| late_arrays | 43.29 | 32.15 | 31.31 | 8.01 | 1.26 | 17.94 | 99.63% |
| late_vertices | 44.61 | 33.77 | 32.87 | 6.89 | 1.40 | 19.17 | 100.00% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py late_arrays late_vertices` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py --stages profile_batches late_arrays late_vertices` for the same mix of 100-draw groups.

### Can reusing geometry uploads speed up the Endor fleet fight?

Neither change held 30 fps. Across comparable fleet loads, rotating upload buffers saved 3.26 ms of submission CPU time, but the mean frame interval grew from 42.88 to 45.00 ms. Keeping attribute arrays resident brought the mean to 43.39 ms. More than 97% of those frames missed the deadline in all three runs.

Both trials used the original RG CubeXX, a 416×312 scene, sound, 468 prepared graphics programs and the same controls as **profile_batches**.

- **stream_rows** uses six rotating pixel buffers for large transfers, including row ranges that begin partway down a texture. A transfer must cover at least 128 complete rows. The driver controls buffer synchronization.
- **resident_arrays** keeps a copy of repeated attribute arrays in 2 MiB of extra space per graphics stream. It compares every byte before reusing an address. New data still goes through the original upload path until a complete set of rows is ready.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| stream_rows | 29.38 | 21.76 | 2,751 / 5,754 | 332 / 334 | 44.93 | 33.20 | 8.22 | 20.39 |
| resident_arrays | 31.15 | 22.01 | 2,445 / 6,297 | 339 / 347 | 43.42 | 33.19 | 7.66 | 21.97 |

**stream_rows** used over 33.33 ms of game thread CPU time in 136 of 334 fleet frames. The draw phase exceeded that time on 97. Audio gaps totaled 5 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,791,781 of 30,932,992 visibility checks through the last sample, including loading. The last transfer sample recorded 3,073 uploads with no reported failures. A separate sample counted 2,021 buffer reuses in the first 2,049 uploads. The last cache report recorded 5 additional program compilations. The longest unbroken sequence of late frames lasted 11.17 seconds.

**resident_arrays** used over 33.33 ms of game thread CPU time in 137 of 347 fleet frames. The draw phase exceeded that time on 111. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,725,474 of 29,097,984 visibility checks through the last sample, including loading. Through frame 9,060, 494,862 of 992,071 eligible array requests matched stored data. That covers 27.43% of the requested bytes. Multiple requests can refer to one allocation, so this percentage measures reuse and does not establish how much traffic the GPU avoided. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 12.62 seconds.

**Fleet frames at similar draw counts.** The three flights shared 12 groups of 100 draws each, with a total weight of 275 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | GX wait ms | Submit CPU ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| profile_batches | 42.88 | 33.09 | 32.25 | 7.16 | 1.44 | 21.56 | 98.65% |
| stream_rows | 45.00 | 33.26 | 32.38 | 8.25 | 2.23 | 18.30 | 99.35% |
| resident_arrays | 43.39 | 33.18 | 32.33 | 7.69 | 1.43 | 21.08 | 97.31% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py stream_rows resident_arrays` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py --stages profile_batches stream_rows resident_arrays` for the same mix of 100-draw groups.

### Can smaller vertex arrays keep the Endor fleet fight at 30 fps?

**Smaller arrays reduced the time spent submitting graphics commands. The fleet still dropped below 30 fps.** At similar draw counts, **index_growth** used 19.03 ms of submission CPU time per frame against 21.53 ms for the control. The game spent more time waiting for the graphics bridge. The frame interval changed from 42.61 to 42.41 ms, and 99.61% of the matched frames missed the deadline in the new run. These stages overlap, so their durations cannot be added together.

Both runs used the same original RG CubeXX, 416×312 picture, sound and 468 prepared graphics programs as **profile_batches**. The visibility rules and the vertex data used by each draw stayed the same.

- **index_range** trims excess space after the last possible index when a whole index range already fits.
- **index_growth** also uses smaller growth steps for partially filled arrays.

Request counts include loading. The byte totals compare the two capacity rules for the requests observed in each run. Cached data can be reused, so a reduction in requested space does not translate directly into a reduction in copied bytes.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| index_range | 30.55 | 18.24 | 2,624 / 6,205 | 296 / 301 | 43.94 | 33.37 | 6.45 | 22.47 |
| index_growth | 30.60 | 21.94 | 2,476 / 6,081 | 295 / 296 | 42.52 | 32.25 | 6.65 | 20.09 |

**index_range** used over 33.33 ms of game thread CPU time in 123 of 301 fleet frames. The draw phase exceeded that time on 93. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,828,021 of 29,097,984 visibility checks through the last sample, including loading. Across 3,702,784 requests through the last sample, 249,441 had a tighter bound. Requested capacity decreased from 8,494,298,368 to 8,400,802,880 bytes (1.10%). The worst frame took 1,124.27 ms at 7,299 draws. The graphics log reported one 883.3 ms program compilation during the stall. The full flight includes that frame. It fell below the 8,000-draw fleet threshold. The last cache report recorded 1 additional program compilation. The longest unbroken sequence of late frames lasted 13.70 seconds.

**index_growth** used over 33.33 ms of game thread CPU time in 75 of 296 fleet frames. The draw phase exceeded that time on 42. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 23,045,746 of 31,457,280 visibility checks through the last sample, including loading. Across 4,194,304 requests through the last sample, 883,764 had a tighter bound. Requested capacity decreased from 9,475,116,032 to 8,246,139,392 bytes (12.97%). The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 11.72 seconds.

**Fleet frames at similar draw counts.** The three flights shared 12 groups of 100 draws each, with a total weight of 247 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | GX wait ms | Submit CPU ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| profile_batches | 42.61 | 32.87 | 32.03 | 7.07 | 1.48 | 21.53 | 98.73% |
| index_range | 44.05 | 33.39 | 32.52 | 6.47 | 3.07 | 21.46 | 98.40% |
| index_growth | 42.41 | 32.20 | 31.31 | 6.60 | 2.41 | 19.03 | 99.61% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py index_range index_growth` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py --stages profile_batches index_range index_growth` for the same mix of 100-draw groups.

### How much do buffer reuse and link-time optimization help in the Endor fleet fight?

**All three builds averaged over 30 fps across the flight. Each missed at least 97% of the 33.33 ms deadlines in the matched fleet fight.** Full link-time optimization (LTO) took 42.28 ms per frame against 42.53 ms for the control. ThinLTO took 42.56 ms. These small differences in single flights give little evidence of a speedup. Retaining separate buffers took 44.50 ms, the slowest result.

The three trials use **profile_batches** as the control. Each flew the same route once on the original RG CubeXX with a 416×312 picture, sound and 468 graphics programs prepared at launch. The bridge, scene detail and depth settings stayed fixed.

- **keep_planes** retains the completed vertex and attribute buffers separately. When the same texture needs an update, the renderer can compare against those buffers without copying the data into a second set.
- **batch_thin_lto** uses ThinLTO to optimize calls across 13 game modules using the existing fleet profile.
- **batch_full_lto** gives the compiler all 13 modules together. Both builds preserve all 1,098 externally callable functions in those modules.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| keep_planes | 30.33 | 20.84 | 2,650 / 6,006 | 360 / 361 | 44.60 | 33.80 | 7.80 | 25.12 |
| batch_thin_lto | 31.87 | 22.99 | 2,355 / 6,527 | 226 / 231 | 42.47 | 32.79 | 6.75 | 22.94 |
| batch_full_lto | 31.13 | 22.24 | 2,486 / 6,198 | 329 / 336 | 42.62 | 33.49 | 6.68 | 22.62 |

**keep_planes** used over 33.33 ms of game thread CPU time in 171 of 361 fleet frames. The draw phase exceeded that time on 139. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,673,653 of 30,932,992 visibility checks through the last sample, including loading. The renderer kept 7,825 vertex buffers and 7,089 attribute buffers for reuse through the last reports. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 17.03 seconds.

**batch_thin_lto** used over 33.33 ms of game thread CPU time in 81 of 231 fleet frames. The draw phase exceeded that time on 44. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,361,120 of 29,884,416 visibility checks through the last sample, including loading. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 11.60 seconds.

**batch_full_lto** used over 33.33 ms of game thread CPU time in 152 of 336 fleet frames. The draw phase exceeded that time on 100. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,722,363 of 31,195,136 visibility checks through the last sample, including loading. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 14.81 seconds.

**Fleet frames at similar draw counts.** The four flights shared 12 groups of 100 draws each, with a total weight of 213 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| profile_batches | 42.53 | 32.71 | 31.88 | 7.16 | 98.83% |
| keep_planes | 44.50 | 33.39 | 32.52 | 7.81 | 99.70% |
| batch_thin_lto | 42.56 | 32.81 | 31.95 | 6.76 | 97.87% |
| batch_full_lto | 42.28 | 33.26 | 32.40 | 6.60 | 98.39% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py keep_planes batch_thin_lto batch_full_lto` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py profile_batches keep_planes batch_thin_lto batch_full_lto` for the same mix of 100-draw groups.

### Do faster visibility checks keep the Endor fleet battle at 30 fps?

**All four trials missed the 33.33 ms deadline on more than 99% of heavy fleet frames.** Reusing the position layout came closest at 44.17 ms per frame under comparable draw counts. The control took 44.31 ms. A single flight per build cannot establish a gain that small. Deferring the triangle facing test raised the time waiting for the graphics command queue from 7.16 to 8.77 ms and the frame interval to 46.63 ms.

All four builds start from **strips**. Each changes one part of the visibility check. The original RG CubeXX used the same controls, sound, 416×312 picture and 468 startup programs on all five flights. Each row represents one run.

- **project_once** shares one division between the horizontal and vertical coordinates of a projected point.
- **position_layout** reuses the position format for consecutive draw commands in the same call.
- **later_faces** postpones the triangle facing test while a strip is still small enough to skip. If the strip grows, the game checks the saved triangles.
- **later_size** tracks the same bounds and waits until the size can affect the result before calculating the width and height.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| project_once | 29.90 | 20.67 | 2,519 / 5,968 | 316 / 317 | 45.33 | 34.39 | 7.49 | 23.20 |
| position_layout | 30.51 | 21.11 | 2,590 / 6,245 | 308 / 309 | 44.52 | 34.76 | 7.02 | 22.44 |
| later_faces | 29.80 | 19.99 | 2,545 / 5,920 | 304 / 305 | 46.76 | 34.78 | 8.79 | 21.47 |
| later_size | 30.46 | 21.81 | 2,713 / 6,318 | 341 / 342 | 44.91 | 35.21 | 7.19 | 22.17 |

**project_once** used over 33.33 ms of game thread CPU time in 218 of 317 fleet frames. The draw phase exceeded that time on 167. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,055,149 of 29,097,984 visibility checks through the last sample, including loading. The new path handled 50,318,998 of 50,331,648 eligible cases through the last report. All 25,593 comparisons matched. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 16.39 seconds.

**position_layout** used over 33.33 ms of game thread CPU time in 241 of 309 fleet frames. The draw phase exceeded that time on 186. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,040,810 of 29,360,128 visibility checks through the last sample, including loading. The new path handled 21,726,141 of 24,117,248 eligible cases through the last report. All 43,455 comparisons matched. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 18.14 seconds.

**later_faces** used over 33.33 ms of game thread CPU time in 206 of 305 fleet frames. The draw phase exceeded that time on 166. Audio gaps totaled 5 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,111,773 of 29,097,984 visibility checks through the last sample, including loading. The loop deferred 36,278,722 groups of face tests and revisited 2,741,345 of them. The last cache report recorded 1 additional program compilation. The longest unbroken sequence of late frames lasted 20.87 seconds.

**later_size** used over 33.33 ms of game thread CPU time in 256 of 342 fleet frames. The draw phase exceeded that time on 194. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,273,585 of 30,670,848 visibility checks through the last sample, including loading. The loop delayed the final size calculation on 13,643,773 of 53,477,376 groups. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 14.88 seconds.

**Fleet frames at similar draw counts.** The five flights shared 11 groups of 100 draws each, with a total weight of 195 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.31 | 34.12 | 33.27 | 7.16 | 99.56% |
| project_once | 44.85 | 34.31 | 33.47 | 7.26 | 99.49% |
| position_layout | 44.17 | 34.88 | 34.02 | 6.78 | 99.57% |
| later_faces | 46.63 | 34.78 | 33.92 | 8.77 | 99.63% |
| later_size | 44.44 | 34.71 | 33.85 | 7.39 | 99.50% |

The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py project_once position_layout later_faces later_size` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips project_once position_layout later_faces later_size` for the same mix of 100-draw groups.

### Do faster virtual memory accesses help Rogue Leader at Endor?

**Both trials used less game thread CPU time, but the fleet still missed almost every 30 fps deadline.** At similar draw counts, page_all reduced game thread CPU time from 38.02 to 34.81 ms. Its wait for the graphics queue grew from 4.29 to 6.27 ms. Time between frames fell by 0.60 ms for page_all and 0.20 ms for page_most. Each result comes from one flight. The fastest matched interval was 43.94 ms, still 10.61 ms above budget.

All five trials keep the 416×312 picture, sound, 468 startup programs and automated controls on the original RG CubeXX. **strips** is the original control. The earlier **save_all** and **save_most** builds preserve different sets of ARM registers across memory calls in 13 game modules.

**page_all** and **page_most** each add a check inside the corresponding memory functions. If a read or write fits in one resident page, the function uses that page directly. It still reports watched writes. A missing page, a boundary crossing or an access to a device register goes to the original handler. Both tests keep the original direct path for main memory.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| page_all | 28.49 | 19.55 | 2,979 / 5,655 | 322 / 324 | 44.77 | 35.11 | 6.28 | 21.95 |
| page_most | 29.23 | 21.59 | 2,945 / 5,834 | 270 / 271 | 44.15 | 34.08 | 6.77 | 21.90 |

**page_all** used over 33.33 ms of game thread CPU time in 246 of 324 fleet frames. The draw phase exceeded that time on 192. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,542,225 of 30,670,848 visibility checks through the last sample, including loading. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 21.30 seconds.

**page_most** used over 33.33 ms of game thread CPU time in 166 of 271 fleet frames. The draw phase exceeded that time on 120. Audio gaps totaled 7 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,489,782 of 30,670,848 visibility checks through the last sample, including loading. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 18.23 seconds.

**Fleet frames at similar draw counts.** The five flights shared 10 groups of 100 draws each, with a total weight of 194 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.30 | 34.12 | 33.27 | 7.15 | 99.53% |
| save_all | 44.83 | 38.02 | 37.15 | 4.29 | 99.48% |
| save_most | 44.14 | 35.10 | 34.28 | 6.31 | 100.00% |
| page_all | 44.23 | 34.81 | 33.96 | 6.27 | 98.97% |
| page_most | 43.94 | 34.08 | 33.22 | 6.67 | 99.50% |

Every variant missed more than 90% of fleet deadlines after weighting the flights to similar draw counts. The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py page_all page_most` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips save_all save_most page_all page_most` for the same mix of 100-draw groups.

### Can the game send Endor commands to the graphics worker with fewer copies?

**Yes. Both direct paths skipped a copy for about 46% of eligible bytes.** At comparable draw counts, direct commands took 43.84 ms per frame versus 44.24 ms for strips. Grouping those commands took 43.88 ms versus 43.26 ms for the grouped control. These small differences point in opposite directions. The fastest result remains 42.36 ms with profile_batches. Its repeat with more cached programs took 42.68 ms. Both runs reported zero new program compilations and both missed over 96% of the matched fleet deadlines.

All six flights use the same automated controls, sound and 416×312 image on the original RG CubeXX. The busy sample includes frames with at least 8,000 draws.

- **pooled_profile** runs the exact **profile_batches** executable with 495 local graphics programs available at launch. The other flights start with 468.
- **direct_commands** uses **strips** as its control. If the command bytes are contiguous and the worker can copy them immediately, the game skips one temporary copy. It checks any partial command against the source before continuing. The original copy remains available for callbacks, wrapped buffers and mismatches.
- **direct_runs** adds the same command grouping used by **command_runs**. A group of draws with the same vertex format can share one size calculation. The graphics worker still receives each draw.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| pooled_profile | 31.35 | 22.05 | 2,429 / 6,313 | 323 / 331 | 43.57 | 33.31 | 7.48 | 24.11 |
| direct_commands | 30.50 | 22.28 | 2,529 / 6,105 | 243 / 245 | 44.30 | 34.52 | 6.74 | 22.49 |
| direct_runs | 30.78 | 22.10 | 2,530 / 6,375 | 248 / 252 | 44.10 | 34.58 | 6.87 | 22.64 |

**pooled_profile** used over 33.33 ms of game thread CPU time in 135 of 331 fleet frames. The draw phase exceeded that time on 96. Audio gaps totaled 4 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,322,370 of 30,670,848 visibility checks through the last sample, including loading. The command processor grouped 33,554,438 draws into 5,393,873 runs. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 9.10 seconds.

**direct_commands** used over 33.33 ms of game thread CPU time in 174 of 245 fleet frames. The draw phase exceeded that time on 125. Audio gaps totaled 0 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,523,625 of 29,884,416 visibility checks through the last sample, including loading. Of 639,194,459 eligible input bytes, 46.26% bypassed the temporary command vector. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 15.37 seconds.

**direct_runs** used over 33.33 ms of game thread CPU time in 166 of 252 fleet frames. The draw phase exceeded that time on 128. Audio gaps totaled 0 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,915,364 of 29,360,128 visibility checks through the last sample, including loading. The command processor grouped 31,457,363 draws into 5,224,717 runs. Of 638,649,586 eligible input bytes, 46.93% bypassed the temporary command vector. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 16.92 seconds.

**Fleet frames at similar draw counts.** The six flights shared 11 groups of 100 draws each, with a total weight of 177 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.24 | 34.14 | 33.29 | 7.12 | 99.48% |
| command_runs | 43.26 | 33.92 | 33.06 | 6.60 | 99.47% |
| profile_batches | 42.36 | 32.72 | 31.88 | 7.21 | 98.72% |
| pooled_profile | 42.68 | 32.83 | 32.00 | 7.35 | 96.99% |
| direct_commands | 43.84 | 34.47 | 33.59 | 6.67 | 98.93% |
| direct_runs | 43.88 | 34.56 | 33.71 | 6.80 | 98.75% |

Every variant missed more than 90% of fleet deadlines after weighting the flights to similar draw counts. The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py pooled_profile direct_commands direct_runs` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips command_runs profile_batches pooled_profile direct_commands direct_runs` for the same mix of 100-draw groups.

### Can faster line checks or fewer array copies keep Endor at 30 fps?

**All four tests still fell below 30 fps in the fleet battle.** The quickest matched result was 43.94 ms per frame for **line_bounds**. Repeating that executable with the extra program cached took 45.08 ms at similar draw counts. The 30 fps budget is 33.33 ms. The difference between the two flights was larger than the first flight’s advantage over the 44.36 ms control.

The **inside_lane** flight averaged 30.52 fps but missed all 252 measured fleet deadlines. The **array_slot** test skipped 53.76% of eligible copy bytes and took 44.73 ms per matched frame. Four graphics programs compiled during that flight, including one that took 1.04 seconds. The **warm_bounds** repeat had no new compilations and still missed all 327 fleet deadlines. Its game thread alone used 35.01 ms of CPU time per matched frame. These results leave the player build unchanged.

The **strips** control and the first three tests use 468 cached graphics programs on the original RG CubeXX. The repeat starts with 469. All flights use the same 416×312 picture, audio and gamepad routine.

- **line_bounds** specializes the screen test for expanded lines and points. It keeps the original projection, margin and fallback.
- **inside_lane** also stops testing when a projected point is safely inside every edge.
- **array_slot** uses the original visibility path. It compares large vertex arrays with the existing bytes in the current CPU staging buffer before copying. Only a full match permits reuse.
- **warm_bounds** repeats the **line_bounds** executable with its one new graphics program already available.

A separate timing run sampled around one in sixteen copies. During groups dominated by frames with 8,000 or more draws, vertex arrays larger than 1,024 bytes accounted for **37.34% of sampled buffer transfer time**. That measurement includes timing overhead. This diagnostic flight is excluded from the scores.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| line_bounds | 29.73 | 21.90 | 2,744 / 5,824 | 237 / 239 | 43.98 | 34.12 | 7.00 | 21.61 |
| inside_lane | 30.52 | 21.80 | 2,575 / 6,098 | 252 / 252 | 44.72 | 34.67 | 6.60 | 22.47 |
| array_slot | 28.84 | 16.28 | 2,823 / 5,750 | 307 / 308 | 45.17 | 34.94 | 6.67 | 21.97 |
| warm_bounds | 29.51 | 20.92 | 2,709 / 5,886 | 327 / 327 | 45.36 | 35.29 | 6.90 | 21.89 |

**line_bounds** used over 33.33 ms of game thread CPU time in 158 of 239 fleet frames. The draw phase exceeded that time on 113. Audio gaps totaled 5 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,234,122 of 30,408,704 visibility checks through the last sample, including loading. The specialized check ran 5,373,952 times. All 10,752 reference comparisons agreed. The last cache report recorded 1 additional program compilations. The longest unbroken sequence of late frames lasted 12.32 seconds.

**inside_lane** used over 33.33 ms of game thread CPU time in 181 of 252 fleet frames. The draw phase exceeded that time on 127. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,321,092 of 29,622,272 visibility checks through the last sample, including loading. The specialized check ran 5,505,024 times. All 11,008 reference comparisons agreed. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 14.15 seconds.

**array_slot** used over 33.33 ms of game thread CPU time in 233 of 308 fleet frames. The draw phase exceeded that time on 180. Audio gaps totaled 4 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,460,461 of 30,408,704 visibility checks through the last sample, including loading. The staging check found 327,935 exact matches among 557,056 eligible arrays. It skipped 53.76% of eligible bytes. The last cache report recorded 4 additional program compilations. The longest unbroken sequence of late frames lasted 21.20 seconds.

**warm_bounds** used over 33.33 ms of game thread CPU time in 254 of 327 fleet frames. The draw phase exceeded that time on 210. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,783,799 of 29,884,416 visibility checks through the last sample, including loading. The specialized check ran 5,373,952 times. All 10,752 reference comparisons agreed. The last cache report recorded 0 additional program compilations. The longest unbroken sequence of late frames lasted 20.70 seconds.

**Fleet frames at similar draw counts.** The five flights shared 11 groups of 100 draws each, with a total weight of 172 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.36 | 34.10 | 33.25 | 7.16 | 99.55% |
| line_bounds | 43.94 | 34.11 | 33.24 | 7.00 | 99.01% |
| inside_lane | 44.51 | 34.64 | 33.79 | 6.59 | 100.00% |
| array_slot | 44.73 | 34.75 | 33.88 | 6.51 | 99.54% |
| warm_bounds | 45.08 | 35.01 | 34.15 | 6.94 | 100.00% |

Every variant missed more than 90% of fleet deadlines after weighting the flights to similar draw counts. The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py line_bounds inside_lane array_slot warm_bounds` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips line_bounds inside_lane array_slot warm_bounds` for the same mix of 100-draw groups.

### What happens when Endor uses command batches with profile feedback?

**Command batches made little difference to the time between fleet frames.** With comparable draw counts, the two experimental flights took 42.54 and 43.07 ms per frame. The earlier **both_profiles** flight took 42.69 ms. The small difference between 42.54 and 42.69 ms needs a repeat. All three missed over 98% of their fleet deadlines. The **bridge_depth** run had the lowest game thread CPU cost of the four, but spent 8.23 ms waiting for the graphics queue.

Both RG CubeXX flights used the same fleet-trained game code, grouped compatible commands, a profile-trained graphics bridge and 468 prepared graphics programs. They kept the 416×312 picture and sound. Neither flight compiled another graphics program.

- **profile_batches** also uses the profile-trained command processor and keeps the full depth calculation.
- **bridge_depth** uses the regular command processor with the **depth_last** optimization. That change affects both compiler feedback and depth work, so the comparison cannot separate their contributions.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| profile_batches | 31.42 | 22.70 | 2,558 / 6,445 | 351 / 357 | 42.86 | 33.09 | 7.08 | 22.55 |
| bridge_depth | 30.92 | 23.10 | 2,413 / 6,067 | 222 / 222 | 43.09 | 32.32 | 8.21 | 23.16 |

**profile_batches** used over 33.33 ms of game thread CPU time in 144 of 357 fleet frames. The draw phase exceeded that time on 102. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,391,328 of 30,932,992 visibility checks through the last sample, including loading. The parser processed 33,554,436 draws in 5,479,168 runs through the last sample. The longest unbroken sequence of late frames lasted 9.59 seconds.

**bridge_depth** used over 33.33 ms of game thread CPU time in 51 of 222 fleet frames. The draw phase exceeded that time on 22. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,962,415 of 29,360,128 visibility checks through the last sample, including loading. The parser processed 31,457,284 draws in 5,342,895 runs through the last sample. The next draw replaced 21,681,306 of 24,117,248 depth references. The longest unbroken sequence of late frames lasted 14.15 seconds.

**Fleet frames at similar draw counts.** The four flights shared 11 groups of 100 draws each, with a total weight of 197 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.35 | 34.20 | 33.34 | 7.14 | 99.54% |
| both_profiles | 42.69 | 33.12 | 32.28 | 6.54 | 98.65% |
| profile_batches | 42.54 | 32.79 | 31.95 | 7.27 | 98.82% |
| bridge_depth | 43.07 | 32.33 | 31.46 | 8.23 | 100.00% |

Every variant missed more than 90% of fleet deadlines after weighting the flights to similar draw counts. The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py profile_batches bridge_depth` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips both_profiles profile_batches bridge_depth` for the same mix of 100-draw groups.

### Can graphics profiling or precomputed indices save enough time in Endor?

**The fastest combination still missed 98.77% of deadlines in comparable fleet traffic.** Training both the game and graphics code brought the matched interval from 44.32 to 42.67 ms. Adding precomputed indices to that build reduced game CPU time by 1.25 ms, but the wait for the graphics queue grew by 0.95 ms and the interval rose to 42.99 ms. The fleet still needs another 9.34 ms per frame even in the fastest trial.

All four trials used the same 468 prepared graphics programs, 416×312 picture and sound. The **strips** flight is the control. All four reported zero additional compilations.

- **graphics_profile** uses compiler profiling on the graphics bridge and command processor. A separate run recorded 161 consecutive frames with at least 8,500 draws each.
- **both_profiles** adds the **mixed_profile** game code to that graphics build.
- **index_tables** uses precomputed indices for triangle strips, fans, triangles and quads up to 256 vertices. ARM NEON adds the starting offset when necessary. Unsupported requests take the original path.
- **profile_tables** combines those tables with **mixed_profile** game code.

The index tests compared 187,820 outputs on both the host and emulated ARM64. All matched the original bytes, including 89,387 that used the tables. No training frames enter the timings. The first three columns after each name cover the controlled flight. Fleet results cover frames with at least 8,000 draws. Each late frame took longer than 1/30 second.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| graphics_profile | 29.56 | 20.33 | 2,903 / 5,917 | 305 / 307 | 43.93 | 36.02 | 4.72 | 23.01 |
| both_profiles | 31.49 | 22.00 | 2,459 / 6,325 | 315 / 318 | 43.36 | 33.31 | 6.77 | 23.31 |
| index_tables | 30.94 | 21.01 | 2,563 / 6,297 | 315 / 317 | 44.84 | 35.92 | 5.88 | 21.92 |
| profile_tables | 30.75 | 22.51 | 2,570 / 6,060 | 220 / 222 | 43.15 | 31.92 | 7.49 | 20.59 |

**graphics_profile** used over 33.33 ms of game thread CPU time in 273 of 307 fleet frames. The draw phase exceeded that time on 230. Audio gaps totaled 4 and dropped blocks totaled 1 across complete reports. The strip loop handled 23,162,708 of 31,457,280 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 15.68 seconds.

**both_profiles** used over 33.33 ms of game thread CPU time in 142 of 318 fleet frames. The draw phase exceeded that time on 99. Audio gaps totaled 0 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,192,357 of 29,622,272 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 11.07 seconds.

**index_tables** used over 33.33 ms of game thread CPU time in 256 of 317 fleet frames. The draw phase exceeded that time on 211. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,817,829 of 29,097,984 visibility checks through the last sample, including loading. Precomputed tables handled 6,490,631 of 10,223,616 index requests through the last report. Of these, 5,919,497 required an offset. The longest unbroken sequence of late frames lasted 17.12 seconds.

**profile_tables** used over 33.33 ms of game thread CPU time in 47 of 222 fleet frames. The draw phase exceeded that time on 23. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,220,215 of 30,670,848 visibility checks through the last sample, including loading. Precomputed tables handled 6,701,650 of 10,485,760 index requests through the last report. Of these, 6,113,202 required an offset. The longest unbroken sequence of late frames lasted 14.85 seconds.

**Fleet frames at similar draw counts.** The five flights shared 11 groups of 100 draws each, with a total weight of 174 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.32 | 34.17 | 33.31 | 7.14 | 99.59% |
| graphics_profile | 43.03 | 35.53 | 34.68 | 4.60 | 98.85% |
| both_profiles | 42.67 | 33.09 | 32.25 | 6.55 | 98.77% |
| index_tables | 44.70 | 35.82 | 34.99 | 5.87 | 99.60% |
| profile_tables | 42.99 | 31.84 | 30.95 | 7.50 | 99.11% |

Every variant missed more than 90% of fleet deadlines after weighting the flights to similar draw counts. The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py graphics_profile both_profiles index_tables profile_tables` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips graphics_profile both_profiles index_tables profile_tables` for the same mix of 100-draw groups.

### Can faster vertex index scans prevent late frames in Endor?

**The fastest matched fleet result took 42.60 ms per frame with runs_profile.** It improved on 44.36 ms for the original strip loop. Adding the vector scan brought the interval to 43.27 ms. All five builds missed more than 98% of the deadlines at comparable fleet loads.

The game sends commands with 8-bit and 16-bit references to vertex data. The renderer must find the largest index in each active attribute to send enough data. A separate profile of 161 consecutive fleet frames with at least 8,500 draws each pointed to this loop. None of those recording times enter the results.

The program log for **runs_depth** recorded two additional compilations during the run. The other three experiments reported zero. Flight paths, visible objects and effects also varied.

- **runs_depth** groups consecutive commands that use the same vertex format and skips a depth reference only when the next draw replaces it before use.
- **runs_profile** adds the dense game profile from **fleet_profile** below to **runs_depth**.
- **vector_scan** reads multiple indices together with ARM NEON instructions. It checks the full vertex declaration before reusing a layout, keeps array requests in order and uses the original scan when the format does not fit.
- **combined_scan** adds that scan to **runs_profile**.

The host and emulated ARM64 checks each matched 5,305,391 ordered array requests across 786,432 randomized draws. Another 73,063 tests ended a draw immediately before a protected page. The game still checks individual scans during play.

All four flights start with 468 prepared graphics programs, a 416×312 picture and sound. The first three results after each trial name cover the controlled flight. Fleet results use frames with at least 8,000 draws. A frame is late if it takes longer than 1/30 second.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| runs_depth | 29.56 | 20.54 | 2,804 / 5,859 | 341 / 344 | 45.37 | 35.86 | 6.71 | 23.42 |
| runs_profile | 31.71 | 22.70 | 2,538 / 6,497 | 250 / 251 | 42.80 | 32.57 | 6.11 | 21.54 |
| vector_scan | 31.04 | 22.54 | 2,604 / 6,367 | 248 / 249 | 44.11 | 34.66 | 6.24 | 22.35 |
| combined_scan | 29.96 | 22.44 | 2,756 / 5,822 | 307 / 307 | 43.51 | 32.59 | 7.39 | 21.67 |

**runs_depth** used over 33.33 ms of game thread CPU time in 274 of 344 fleet frames. The draw phase exceeded that time on 235. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,231,808 of 30,408,704 visibility checks through the last sample, including loading. The parser processed 32,505,927 draws in 5,096,952 runs and the next draw replaced 22,974,422 of 25,427,968 depth references. The longest unbroken sequence of late frames lasted 16.49 seconds.

**runs_profile** used over 33.33 ms of game thread CPU time in 66 of 251 fleet frames. The draw phase exceeded that time on 39. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,084,659 of 29,622,272 visibility checks through the last sample, including loading. The parser processed 32,505,863 draws in 5,510,943 runs and the next draw replaced 21,662,573 of 24,117,248 depth references. The longest unbroken sequence of late frames lasted 10.88 seconds.

**vector_scan** used over 33.33 ms of game thread CPU time in 187 of 249 fleet frames. The draw phase exceeded that time on 141. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,112,846 of 29,622,272 visibility checks through the last sample, including loading. The vector scan handled 18,276,880 of 26,214,400 array checks through the last report. The original calculation agreed on 72,414 sampled scans. The longest unbroken sequence of late frames lasted 16.14 seconds.

**combined_scan** used over 33.33 ms of game thread CPU time in 74 of 307 fleet frames. The draw phase exceeded that time on 47. Audio gaps totaled 4 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,878,155 of 31,195,136 visibility checks through the last sample, including loading. The parser processed 33,554,432 draws in 5,233,537 runs and the next draw replaced 23,691,244 of 26,214,400 depth references. The vector scan handled 20,059,139 of 28,311,552 array checks through the last report. The original calculation agreed on 79,376 sampled scans. The longest unbroken sequence of late frames lasted 13.90 seconds.

**Fleet frames at similar draw counts.** The five flights shared 11 groups of 100 draws each, with a total weight of 179 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.36 | 34.11 | 33.25 | 7.16 | 99.51% |
| runs_depth | 44.49 | 35.38 | 34.54 | 6.58 | 98.69% |
| runs_profile | 42.60 | 32.44 | 31.57 | 6.17 | 99.65% |
| vector_scan | 43.93 | 34.57 | 33.74 | 6.15 | 99.44% |
| combined_scan | 43.27 | 32.51 | 31.63 | 7.35 | 100.00% |

Every variant missed more than 90% of fleet deadlines after weighting the flights to similar draw counts. The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py runs_depth runs_profile vector_scan combined_scan` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips runs_depth runs_profile vector_scan combined_scan` for the same mix of 100-draw groups.

### Can compiler profiles keep Endor above 30 fps?

**All four flights averaged over 30 fps. Every one missed more than 97% of the fleet frame deadlines.** The fastest at comparable fleet draw counts, **fleet_profile**, averaged 42.66 ms per frame, down from 44.37 ms for **strips**. A steady 30 fps requires a frame every 33.33 ms.

We used the same 13 game modules as the register tests below. Each unmodified control compiled to the original bytes. The flight route, 416×312 picture, sound and 468 startup programs stayed the same. All timing builds ran without the profiling counters. The last program report in **fleet_profile** included two new compilations. The corresponding reports in the three other tests included none. All four reported zero omitted draws.

- **mixed_profile** uses counts from 3,175 frame intervals. The first and last frames had at least 8,000 draw calls. Only 97 frames met that threshold across both endpoints and the frames between them.
- **fleet_profile** uses 160 frame intervals with at least 8,500 draws on each of 161 consecutive frames.
- **thin_link** enables ThinLTO so the compiler can optimize calls across those 13 modules.
- **fleet_link** uses ThinLTO together with the dense fleet profile.

The two profiling runs are excluded from all timing tables. The first three columns after each trial name cover the whole controlled flight. The remaining columns use frames with at least 8,000 draws. A late frame took longer than 1/30 second.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| mixed_profile | 31.58 | 22.94 | 2,452 / 6,364 | 227 / 230 | 43.39 | 32.19 | 7.08 | 20.80 |
| fleet_profile | 30.52 | 20.74 | 2,692 / 6,056 | 226 / 229 | 42.85 | 31.98 | 6.54 | 20.47 |
| thin_link | 31.01 | 21.99 | 2,258 / 6,167 | 349 / 350 | 44.43 | 34.91 | 7.14 | 21.64 |
| fleet_link | 30.86 | 22.24 | 2,489 / 6,155 | 295 / 301 | 43.83 | 33.01 | 6.87 | 21.18 |

**mixed_profile** used over 33.33 ms of game thread CPU time in 54 of 230 fleet frames. The draw phase exceeded that time on 30. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,116,976 of 29,622,272 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 12.45 seconds.

**fleet_profile** used over 33.33 ms of game thread CPU time in 51 of 229 fleet frames. The draw phase exceeded that time on 25. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,263,546 of 30,408,704 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 16.79 seconds.

**thin_link** used over 33.33 ms of game thread CPU time in 276 of 350 fleet frames. The draw phase exceeded that time on 222. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,369,167 of 29,622,272 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 16.69 seconds.

**fleet_link** used over 33.33 ms of game thread CPU time in 109 of 301 fleet frames. The draw phase exceeded that time on 76. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,369,849 of 29,884,416 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 13.07 seconds.

**Fleet frames at similar draw counts.** The five flights shared 11 groups of 100 draws each, with a total weight of 161 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.37 | 34.10 | 33.24 | 7.17 | 99.63% |
| mixed_profile | 43.37 | 32.20 | 31.30 | 7.06 | 98.61% |
| fleet_profile | 42.66 | 31.98 | 31.10 | 6.55 | 98.85% |
| thin_link | 44.18 | 34.76 | 33.91 | 7.06 | 99.38% |
| fleet_link | 43.51 | 32.70 | 31.83 | 6.85 | 98.16% |

Every variant missed more than 90% of fleet deadlines after weighting the flights to similar draw counts. The player build is unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py mixed_profile fleet_profile thin_link fleet_link` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips mixed_profile fleet_profile thin_link fleet_link` for the same mix of 100-draw groups.

### Does preparing more graphics programs prevent long frames in Endor?

**warm_commands** repeats [command_runs](#can-fewer-command-calculations-keep-endor-above-30-fps) with the same executable, controls, sound and 416×312 image. The only input change was a local cache of 494 graphics programs instead of 468, built from 51 compatible flights. These programs are specific to the test environment.

The original flight encountered a 651.6 ms compilation. The replay reported no new compilations and no omitted draws at the final program check. The longest frame fell from 848.78 to 224.84 ms in this pair of runs. The replay still missed 285 of 287 fleet deadlines and had two audio gaps. A warm cache can help with compilation stalls. It cannot guarantee 30 fps in combat.

Two separate tests use the standard 468 programs and start from [strips](#how-much-time-do-position-loads-and-visibility-tests-take-at-endor). We rebuilt 13 busy game modules and verified byte-identical controls. **save_all** and **save_most** ask Clang to preserve more ARM registers in private functions for memory reads and writes. This reduced code size across those modules from 1,716,744 bytes to 1,584,228 and 1,596,864 bytes respectively. Both passed comparisons with the original memory handlers on the host and under ARM64 emulation.

The first three results cover the controlled flight. The others include only fleet frames with at least 8,000 draws. Late frames took longer than 1/30 second.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| warm_commands | 29.92 | 21.48 | 2,640 / 5,902 | 285 / 287 | 45.13 | 34.76 | 6.90 | 22.24 |
| save_all | 28.12 | 19.11 | 3,221 / 5,640 | 247 / 248 | 44.91 | 38.01 | 4.37 | 21.40 |
| save_most | 29.48 | 21.79 | 2,765 / 5,761 | 301 / 301 | 44.48 | 35.39 | 6.25 | 21.52 |

**warm_commands** used over 33.33 ms of game thread CPU time in 212 of 287 fleet frames. The draw phase exceeded that time on 158. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,412,964 of 30,670,848 visibility checks through the last sample, including loading. The parser processed 33,554,453 draws in 5,321,938 runs. Of those runs, 4,242,010 contained only one draw. The longest unbroken sequence of late frames lasted 16.02 seconds.

**save_all** used over 33.33 ms of game thread CPU time in 245 of 248 fleet frames. The draw phase exceeded that time on 244. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,601,419 of 30,670,848 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 21.18 seconds.

**save_most** used over 33.33 ms of game thread CPU time in 238 of 301 fleet frames. The draw phase exceeded that time on 192. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,896,346 of 30,146,560 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 32.59 seconds.

**Fleet frames at similar draw counts.** The five flights shared 11 groups of 100 draws each, with a total weight of 186 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.24 | 34.18 | 33.33 | 7.12 | 99.55% |
| command_runs | 43.30 | 33.96 | 33.10 | 6.60 | 99.54% |
| warm_commands | 44.66 | 34.48 | 33.62 | 6.89 | 98.92% |
| save_all | 44.74 | 38.06 | 37.18 | 4.24 | 99.51% |
| save_most | 44.08 | 35.02 | 34.20 | 6.35 | 100.00% |

Both smaller builds used more game CPU time at similar draw counts. All five flights missed over 97% of weighted fleet deadlines. The player build and its settings are unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py warm_commands save_all save_most` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips command_runs warm_commands save_all save_most` for the same mix of 100-draw groups.

### Can we avoid updating depth data for every draw in Endor?

All four trials start from [strips](#how-much-time-do-position-loads-and-visibility-tests-take-at-endor) at 416×312 with the same 468 cached programs and audio. The first three results after each label cover the controlled flight. The others cover fleet frames with at least 8,000 draws. Late frames took more than 1/30 second.

- **depth_last** checks the next command in the same buffer. When a complete draw in the same format will replace the current depth reference before it can be read, only the last write matters. Tests covered 1,314,816 headers and 25,000 command sequences per architecture.
- **draw_projection** lets visibility checks use the projection and position layout captured for depth on the same draw. It compares samples with independent calculations on the handheld.
- **one_matrix** stores one matrix for all three reference vertices on draws with no matrix index. Both the host and emulated ARM64 tests checked 131,072 cases.
- **depth_mix** combines all three changes and uses the original calculation whenever the reference for the current draw was skipped.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| depth_last | 30.88 | 22.88 | 2,445 / 6,134 | 220 / 224 | 43.29 | 34.78 | 5.44 | 23.03 |
| draw_projection | 30.78 | 20.25 | 2,513 / 6,055 | 389 / 391 | 45.83 | 36.71 | 5.71 | 22.64 |
| one_matrix | 30.56 | 21.82 | 2,611 / 6,193 | 240 / 241 | 43.98 | 34.69 | 6.28 | 22.05 |
| depth_mix | 31.44 | 22.68 | 2,502 / 6,443 | 224 / 226 | 43.60 | 34.47 | 6.42 | 23.34 |

**depth_last** used over 33.33 ms of game thread CPU time in 184 of 224 fleet frames. The draw phase exceeded that time on 139. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,617,284 of 28,835,840 visibility checks through the last sample, including loading. A following draw replaced 21,235,001 of 23,592,960 depth references. The longest unbroken sequence of late frames lasted 9.48 seconds.

**draw_projection** used over 33.33 ms of game thread CPU time in 314 of 391 fleet frames. The draw phase exceeded that time on 270. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,126,352 of 29,360,128 visibility checks through the last sample, including loading. The renderer read 24,436,047 fresh projections across 25,952,256 checks. All 48,748 comparisons agreed. The longest unbroken sequence of late frames lasted 17.69 seconds.

**one_matrix** used over 33.33 ms of game thread CPU time in 191 of 241 fleet frames. The draw phase exceeded that time on 141. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,481,282 of 28,835,840 visibility checks through the last sample, including loading. One matrix covered all three vertices on 23,386,733 of 23,592,960 references. The longest unbroken sequence of late frames lasted 21.51 seconds.

**depth_mix** used over 33.33 ms of game thread CPU time in 166 of 226 fleet frames. The draw phase exceeded that time on 126. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,341,948 of 28,835,840 visibility checks through the last sample, including loading. A following draw replaced 20,931,762 of 23,330,816 depth references. The renderer read 2,401,264 fresh projections across 24,903,680 checks. All 5,711 comparisons agreed. One matrix covered all three vertices on 2,332,708 of 2,359,296 references. The longest unbroken sequence of late frames lasted 16.08 seconds.

**Fleet frames at similar draw counts.** The five flights shared 11 groups of 100 draws each, with a total weight of 180 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.31 | 34.16 | 33.30 | 7.13 | 99.51% |
| depth_last | 43.09 | 34.67 | 33.83 | 5.41 | 97.91% |
| draw_projection | 45.24 | 36.10 | 35.25 | 5.81 | 99.51% |
| one_matrix | 43.75 | 34.68 | 33.82 | 6.27 | 99.48% |
| depth_mix | 43.59 | 34.47 | 33.65 | 6.47 | 99.37% |

At comparable draw counts **depth_last** cut average queue wait by 1.72 ms. Game CPU time went up by 0.51 ms, leaving a 1.22 ms improvement per frame in this comparison. The fleet still needed 43.09 ms per frame on average, about 10 ms over budget. Every variant missed more than 97% of the weighted deadlines.

**depth_mix** reached 31.44 fps across the flight. It missed 224 of 226 fleet deadlines and reported three audio gaps. The changes remain experimental. Player settings are unchanged.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py depth_last draw_projection one_matrix depth_mix` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips depth_last draw_projection one_matrix depth_mix` for the same mix of 100-draw groups.

### Can fewer command calculations keep Endor above 30 fps?

Each test uses [strips](#how-much-time-do-position-loads-and-visibility-tests-take-at-endor) at 416×312 with the same 468 cached programs and audio. The first three columns after the name cover the controlled flight. The remaining columns cover fleet frames with at least 8,000 draws. A deadline is 1/30 second. We include stalls and keep separate flights apart.

- **array_writes** combines six writes into three when setting a vertex array. We compared 94,080 cases against the original, including writes near the end of the command buffer.
- **command_runs** calculates the vertex stride once for a sequence of draws in the same format. The parser matched the original on 173,056 traces.
- **active_inputs** counts active transform inputs with a bit count. We compared 393,216 cases on both the host and emulated ARM64.
- **command_mix** uses all three changes together with the [two matrix experiments](#how-much-do-shader-preparation-and-position-transforms-affect-the-endor-fleet).

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| array_writes | 30.15 | 21.52 | 2,740 / 6,180 | 287 / 288 | 44.11 | 35.59 | 5.11 | 21.78 |
| command_runs | 29.54 | 18.89 | 2,795 / 5,782 | 220 / 221 | 43.37 | 33.94 | 6.59 | 22.52 |
| active_inputs | 30.39 | 21.10 | 2,696 / 6,275 | 359 / 363 | 44.50 | 35.49 | 6.12 | 21.37 |
| command_mix | 30.11 | 21.92 | 2,640 / 5,963 | 289 / 291 | 44.92 | 34.25 | 7.76 | 21.60 |

**array_writes** used over 33.33 ms of game thread CPU time in 242 of 288 fleet frames. The draw phase exceeded that time on 194. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,373,701 of 29,622,272 visibility checks through the last sample, including loading. The combined stores ran on 2,097,152 of 2,786,145 calls. The longest unbroken sequence of late frames lasted 17.25 seconds.

**command_runs** used over 33.33 ms of game thread CPU time in 140 of 221 fleet frames. The draw phase exceeded that time on 97. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,194,006 of 29,360,128 visibility checks through the last sample, including loading. The parser processed 31,457,708 draws in 5,291,205 runs. Of those runs, 4,265,929 contained only one draw. The longest unbroken sequence of late frames lasted 15.71 seconds.

**active_inputs** used over 33.33 ms of game thread CPU time in 300 of 363 fleet frames. The draw phase exceeded that time on 241. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,812,634 of 30,146,560 visibility checks through the last sample, including loading. The direct input count applied to 786,432 of 789,636 calls. The longest unbroken sequence of late frames lasted 15.12 seconds.

**command_mix** used over 33.33 ms of game thread CPU time in 175 of 291 fleet frames. The draw phase exceeded that time on 114. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,343,319 of 29,622,272 visibility checks through the last sample, including loading. The combined stores ran on 2,097,152 of 2,783,136 calls. The parser processed 32,505,856 draws in 5,405,342 runs. Of those runs, 4,336,837 contained only one draw. The direct input count applied to 786,432 of 789,630 calls. The longest unbroken sequence of late frames lasted 12.45 seconds.

**Fleet frames at similar draw counts.** The five flights shared 11 groups of 100 draws each, with a total weight of 190 frames. Each group has the weight of its smallest sample. Enemy movements and effects can still vary.

| Trial | Frame ms | Game CPU ms | Draw CPU ms | Queue wait ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| strips | 44.24 | 34.19 | 33.34 | 7.11 | 99.53% |
| array_writes | 43.86 | 35.26 | 34.41 | 5.35 | 99.87% |
| command_runs | 43.29 | 33.98 | 33.11 | 6.59 | 99.52% |
| active_inputs | 43.66 | 34.94 | 34.07 | 6.24 | 98.36% |
| command_mix | 44.34 | 34.04 | 33.16 | 7.60 | 98.98% |

Every change still missed more than 90% of the weighted fleet deadlines. **active_inputs** averaged 30.39 fps across the flight, but 359 of its 363 fleet frames were late. **command_runs** had a 651.6 ms shader compilation during the test. These are development results. The player settings are unchanged.

A separate diagnostic timed one in eleven waits for the graphics command queue to empty. We kept the largest sampled transfer of at least 64 KiB per fleet frame, giving 28 samples. The game thread spent 14.75 ms on average before processing began on the graphics worker, 22.50 ms until the wait started, 6.61 ms waiting and 1.78 ms after it, for a total of 45.64 ms. The worker was active for 26.85 ms over a 29.08 ms span that overlapped the game thread.

The game submitted an average of 1,736.65 KiB per sampled transfer. When the wait started, 607.14 KiB remained to be processed. Only 0.83 KiB had yet to be made available to the worker. Processing continued for 6.58 ms of the 6.61 ms wait. Sending the final bytes sooner would leave most of the work in place. The diagnostic is excluded from the timing tables.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py array_writes command_runs active_inputs command_mix` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips array_writes command_runs active_inputs command_mix` for the same mix of 100-draw groups.

### How much do shader preparation and position transforms affect the Endor fleet?

All three trials run at 416×312 on the RG CubeXX. The first three columns after the name cover the controlled flight. The last five cover fleet frames with at least 8,000 draws. Late intervals exceed 1/30 second.

- **pooled_levels** starts [paired_levels](#can-earlier-model-detail-transitions-improve-endor) with 489 cached programs. The original cache contained 468. We verified all 21 additions against the same handheld's saved programs across 39 flights. The executable and controller inputs match the first run.
- **fixed_matrix** uses [strips](#how-much-time-do-position-loads-and-visibility-tests-take-at-endor) with the original 468 programs. It looks up the transform once for triangle strips that use one position matrix. Strips with per-vertex matrix indices keep the original checks. We compared the decisions in two suites of 1,018,000 inputs each under ARM64 emulation.
- **matrix_rows** also starts from **strips**. It computes four columns of a game object transform together. The original calculation handles exceptional inputs and memory accesses. We checked the register state and memory writes against the original across 65,536 ARM64 cases, including 12,206 where the new calculation read and wrote overlapping areas.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| pooled_levels | 29.38 | 20.55 | 2,971 / 5,916 | 194 / 195 | 46.27 | 34.99 | 7.23 | 24.21 |
| fixed_matrix | 30.23 | 15.69 | 2,502 / 5,833 | 221 / 222 | 44.33 | 34.08 | 6.97 | 21.77 |
| matrix_rows | 28.92 | 20.31 | 3,040 / 5,841 | 269 / 270 | 44.82 | 34.54 | 7.62 | 22.16 |

**pooled_levels** used over 33.33 ms of game thread CPU time in 156 of 195 fleet frames. The draw phase exceeded that time on 122. Audio gaps totaled 4 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,341,737 of 29,360,128 visibility checks through the last sample, including loading. The last complete report covered 2,359,296 distance tests. Of 2,193,408 automatic tests, 1,329,616 used a recognized detail sequence. The trial changed the distance used by 1,329,616 tests, including loading. Of these, 56,149 moved out of their draw range and 56,567 moved into range. The longest unbroken sequence of late frames lasted 21.18 seconds.

**fixed_matrix** used over 33.33 ms of game thread CPU time in 158 of 222 fleet frames. The draw phase exceeded that time on 98. Audio gaps totaled 5 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,700,477 of 28,835,840 visibility checks through the last sample, including loading. Of 20,700,477 strip checks, 20,506,564 used a single position matrix through the last complete report. The longest unbroken sequence of late frames lasted 12.31 seconds.

**matrix_rows** used over 33.33 ms of game thread CPU time in 188 of 270 fleet frames. The draw phase exceeded that time on 152. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,714,331 of 30,932,992 visibility checks through the last sample, including loading. Game code used the four-column calculation for 2,621,440 of 3,958,311 calls through the last complete report. The longest unbroken sequence of late frames lasted 19.31 seconds.

The pooled cache avoided new OpenGL compilations during the flight. The longest interval fell from 1,322.13 ms in **paired_levels** and 911.79 ms in **warm_levels** to 372.54 ms in **pooled_levels**. Five intervals still took more than 100 ms. The longest coincided with 275.79 ms of submission work. Across the same 14 fleet draw ranges, frame times averaged 46.19, 45.41 and 46.09 ms respectively. The cache reduced the largest observed hitch while leaving fleet pacing far short of the target.

The single-matrix path ran on 20,506,564 of 20,700,477 strip checks. Despite a 30.23 fps flight average, **fixed_matrix** took more than a second on its slowest frame and missed 221 of 222 fleet deadlines. Its log recorded five new program compilations. Across 11 shared fleet draw ranges, **strips**, **fixed_matrix** and **matrix_rows** averaged 44.36, 44.07 and 44.35 ms. Those small differences need a repeat. All three missed more than 99% of the weighted deadlines.

A separate experiment tried to avoid submitting distant models that the renderer had repeatedly rejected. First we checked 2,570 nonempty predictions without skipping any calls. None contained a draw that survived the original checks. A second flight alternated the change and the original renderer in blocks of eight frames. The 21 qualifying pairs had predictions on at least four frames of each block. The changed blocks issued 793 fewer draws per frame on average. Frame times averaged 42.66 ms with the change and 43.05 ms without it. Each group missed 167 of 168 deadlines. Predictions can still be wrong on untested views. The experiment is excluded from the table because skipping calls changes the draw count used to identify fleet frames.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py paired_levels warm_levels pooled_levels` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py paired_levels warm_levels pooled_levels` for the same mix of 100-draw groups.

### Does preparing six more programs fix the long frames at Endor?

**warm_levels** repeats [paired_levels](#can-earlier-model-detail-transitions-improve-endor). The original CubeXX started with 474 cached programs at 416×312. We checked all 468 previous entries and the six compiled on the first flight, along with the executable and controller sequence. The first three result columns cover the complete controlled flight. The last five include frames with at least 8,000 draws. Late intervals exceed 1/30 second.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| warm_levels | 30.78 | 19.33 | 2,612 / 6,069 | 212 / 213 | 45.90 | 35.59 | 6.43 | 24.13 |

**warm_levels** used over 33.33 ms of game thread CPU time in 179 of 213 fleet frames. The draw phase exceeded that time on 148. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,271,081 of 28,311,552 visibility checks through the last sample, including loading. The last complete report covered 2,097,152 distance tests. Of 1,954,368 automatic tests, 1,212,991 used a recognized detail sequence. The trial changed the distance used by 1,212,991 tests, including loading. Of these, 54,672 moved out of their draw range and 54,704 moved into range. The longest unbroken sequence of late frames lasted 16.81 seconds.

With six more programs available at startup, the repeat had 5 controlled intervals over 100 ms, down from 12. The game still compiled three programs. Two had appeared in other Endor flights. The longest interval took 911.79 ms at 6,894 draws, including 844.96 ms in graphics submission. The slowest five seconds improved from 18.18 to 19.33 fps. These measurements include every stall.

Fleet performance stayed close to the original. Across 11 shared groups of 100 draws with a total weight of 110 frames, **level_control** averaged 43.89 ms per frame, **paired_levels** averaged 44.31 ms and **warm_levels** averaged 43.98 ms. The changes in model detail remain experimental. Each flight can encounter different ships and effects even with the same controller inputs.

A separate diagnostic counted each screen transfer on the same route. All 226 fleet frames had a single display transfer. In 87 of them the game first copied the scene to a 640×480 texture, averaging 7,054 draws before that copy and 1,621 in the final group. The other 139 frames averaged 8,452 in the final group. We did not find a duplicated top and bottom scene render to combine during this fight.

In 135 sampled mission loops with at least 8,000 draws, two groups of object renders accounted for 5,862 draws and 9.02 ms of game-thread CPU time on average. Three update calls that issued no drawing commands took another 8.20 ms. The instrumented loops averaged 36.01 ms of game-thread CPU time, including the timer calls. These samples are excluded from the frame-rate results.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py level_control paired_levels warm_levels` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py level_control paired_levels warm_levels` for the same mix of 100-draw groups.

### Can earlier model detail transitions improve Endor?

A separate diagnostic sampled about one in 512 draw commands before visibility tests. One model submission path accounted for 80.3% of 4,638 fleet samples and 43.4% of 13,152 light samples. Fleet frames contain at least 8,000 draws. Light frames contain at most 3,500.

A second diagnostic grouped model display lists in batches of 512. For the 199 batches entirely inside fleet frames, 52.22% of lists were already using the last distance range. Another 27.56% had no distance range. Only 3.08% would leave their current range beyond its outer fade limit if the distance increased by half. These are list counts. One list can contain many draws. Neither diagnostic contributes to the scores below.

- **level_control** repeats **strips**. The first attempt to enable the new setting left the original model routine in place. The entire executable matched **strips** after excluding the 20-byte GNU build identifier. We kept this flight as a second control.
- **paired_levels** advances the game's own model transitions by treating distances as 1.5 times as far. The change applies only to automatic distance checks after a completed sequence of adjacent ranges with a final open-ended range was observed. The original blending logic remains in use. Distant detail may change earlier. It needs visual review before any player update.

An earlier diagnostic recognized 1,223,268 distance checks and changed none of them. A safety check rejected the game's upper limit before it considered the actual distance. **paired_levels** checks the measured distance separately and accepts any finite, positive upper limit representable in single precision. The earlier diagnostic is excluded from the table.

We checked 632 selection decisions and 768,000 synthetic distances on the host and again under ARM64 emulation. We verified the selection counter in the compiled module, the linked executable and the handheld log.

The CubeXX used the [timed control](#how-much-cpu-time-does-rogue-squadron-ii-use-at-endor) settings, 416×312 and 468 cached programs. Mean fps, the five-second low and late intervals cover controlled flight. The final five columns cover fleet frames with at least 8,000 draws. An interval over 1/30 second counts as late.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| level_control | 30.65 | 21.74 | 2,465 / 6,244 | 268 / 269 | 44.04 | 34.14 | 7.10 | 21.42 |
| paired_levels | 29.93 | 18.18 | 2,493 / 5,949 | 207 / 208 | 46.05 | 35.38 | 6.73 | 24.05 |

**level_control** used over 33.33 ms of game thread CPU time in 180 of 269 fleet frames. The draw phase exceeded that time on 118. Audio gaps totaled 4 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,777,819 of 30,146,560 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 18.89 seconds.

**paired_levels** used over 33.33 ms of game thread CPU time in 174 of 208 fleet frames. The draw phase exceeded that time on 142. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,191,291 of 28,049,408 visibility checks through the last sample, including loading. The last complete report covered 2,097,152 distance tests. Of 1,967,532 automatic tests, 1,240,031 used a recognized detail sequence. The trial changed the distance used by 1,240,031 tests, including loading. Of these, 50,881 moved out of their draw range and 49,227 moved into range. The longest unbroken sequence of late frames lasted 20.85 seconds.

Across these two flights, **475 of 477 fleet frames missed 30 fps**. The game thread used over 33.33 ms of CPU time on 354 frames. Drawing alone took that long on 260.

**Did the fleet get faster at similar draw counts?** No. Across the 11 shared groups in the comparison below, the combined weight was 106 frames. The two controls **strips** and **level_control** took 44.04 and 43.80 ms per fleet frame. **paired_levels** took 44.54 ms. Its graphics queue wait fell to 6.38 ms from 7.16 and 7.02 ms, while game thread CPU time rose to 35.17 ms from 33.99 and 34.10 ms.

**Why did the five-second low fall?** The longest interval took 1,322.13 ms at 4,737 draws, outside the fleet group. Graphics submission occupied 1,233.28 ms. The first program compilation report during this stall recorded 643.6 ms. The trial compiled six new programs in all, compared with one in **level_control**. Compilation accounts for only part of the delay. We kept the interval in the score and left the player build unchanged. Fleet encounters varied in length. Both are development builds.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py strips level_control paired_levels` to locate the longest stretches below 30 fps. Run `python docs/compare_endor.py strips level_control paired_levels` for the same mix of 100-draw groups.

### Can Endor run faster with less copying and smaller game code?

The first three tests each make one change to **strips**. The same device and flight script were used for each one.

- **retain_upload** lets the renderer keep the last completed buffer per stream for its next texture comparison. It exchanges buffers only after the packet and any direct reads finish. A missing buffer, a change in owner or a large texture update forces a full upload. The test kept the existing 384-row limit. On the host and again under ARM64 emulation, the resulting textures matched the expected bytes on 4,096 packets with 3,905 buffer transfers.
- **place_functions** groups functions according to where the game thread spent time and which functions it called during an earlier flight. Samples in fleet frames received five times the weight of other flight samples. The entry points of 352 functions occupied 140 pages of 4 KiB, down from 196. That count covers only the pages containing function entry points.
- **region_reads** extends the existing direct memory access checks to another 26 frequently used parts of the game. Special accesses retain the original handlers. We verified the same 2,092 entry points. Combined code size for these files fell from 4,870,824 to 3,287,604 bytes. Memory checks ran on the host and emulated ARM64. The port's custom audio and terrain routines are unchanged.

**extra_programs** repeats **triple_load** with the two programs compiled during its first run. All other inputs, including the executable and flight controls, matched the first run.

The CubeXX used the [timed control](#how-much-cpu-time-does-rogue-squadron-ii-use-at-endor) settings, 416×312 and 468 cached programs for the first three runs. The repeat started with 470. Mean fps, the five-second low and late intervals cover controlled flight. The final five columns cover fleet frames with at least 8,000 draws. An interval over 1/30 second counts as late.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| retain_upload | 29.97 | 20.72 | 2,824 / 5,998 | 335 / 336 | 43.80 | 34.49 | 6.52 | 23.03 |
| place_functions | 29.93 | 21.88 | 2,751 / 5,969 | 227 / 230 | 44.14 | 33.86 | 7.68 | 22.32 |
| region_reads | 30.59 | 20.43 | 2,580 / 6,102 | 284 / 287 | 45.64 | 35.75 | 6.16 | 22.91 |
| extra_programs | 29.53 | 20.54 | 2,819 / 5,936 | 242 / 243 | 44.61 | 34.40 | 7.37 | 22.91 |

**retain_upload** used over 33.33 ms of game thread CPU time in 242 of 336 fleet frames. The draw phase exceeded that time on 183. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,080,541 of 30,408,704 visibility checks through the last sample, including loading. The worker kept 8,242 of 8,704 upload buffers through the last full report. The changed rows in these packets covered 5,952.2 MiB. This includes loading. The longest unbroken sequence of late frames lasted 15.52 seconds.

**place_functions** used over 33.33 ms of game thread CPU time in 146 of 230 fleet frames. The draw phase exceeded that time on 94. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,752,622 of 29,884,416 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 17.31 seconds.

**region_reads** used over 33.33 ms of game thread CPU time in 238 of 287 fleet frames. The draw phase exceeded that time on 192. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,114,736 of 29,360,128 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 13.17 seconds.

**extra_programs** used over 33.33 ms of game thread CPU time in 173 of 243 fleet frames. The draw phase exceeded that time on 124. Audio gaps totaled 6 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,808,717 of 29,884,416 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 20.64 seconds.

Across these four flights, **1,088 of 1,096 fleet frames missed 30 fps**. The game thread used over 33.33 ms of CPU time on 799 frames. Drawing alone took that long on 593. The four tests still averaged 43.80 to 45.64 ms per fleet frame.

**What did the larger cache change?** The repeat compiled no new programs, compared with two in **triple_load**. Its longest frame took 223.15 ms, down from 624.19 ms. Six frames took longer than 100 ms, down from 15. The five-second low changed little, from 20.56 to 20.54 fps. The two flights differed in length and workload, so this comparison cannot isolate the effect of the cache.

**What if the draw counts are similar?** Across the six runs in the command below, 11 groups overlapped with a combined weight of 173. Average fleet intervals after weighting ranged from 43.54 to 44.70 ms. The game thread alone used 33.84 to 35.28 ms. No change met the 33.33 ms budget. Fleet encounters varied in length. All four are development builds.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py strips retain_upload place_functions region_reads extra_programs` to locate the longest stretches below 30 fps.

To compare similar fleet scenes, run `python docs/compare_endor.py strips retain_upload place_functions region_reads triple_load extra_programs`. The script groups frames by draw count in steps of 100. Each group present in all selected flights gets the weight of its smallest sample. All frames in that group contribute to its average. Draw counts do not capture differences in effects or enemy behavior. The table above includes every controlled interval.

### How much time do position loads and visibility tests take at Endor?

We tested three independent changes to **strips** on the original CubeXX. The first and third keep the same eight-pixel visibility limit. The game still decides which objects to draw.

- **terminal** checks the last group of positions for two conclusive results. If all positions lie beyond the same clipping plane, it can skip projection. If the entire projected box falls below the existing size threshold, it can skip the remaining face test.
- **inline_read** moves the common 32-bit read into the caller. Reads across page boundaries and special memory accesses still use the existing handlers.
- **triple_load** loads all three coordinates of aligned positions together. It handles both 16-bit integers and 32-bit floats. Unaligned positions follow the original path.

We compared the two visibility changes against the original on two suites of 1,018,000 cases each under ARM64 emulation. Decisions and fallbacks matched. The memory test covered 76,800 groups of three accesses, including writes and watch notifications, and a million range checks on the host and again under ARM64 emulation.

The CubeXX used the [timed control](#how-much-cpu-time-does-rogue-squadron-ii-use-at-endor) settings, 416×312 and 468 cached programs. Mean fps, the five-second low and late intervals cover controlled flight. The final five columns cover fleet frames with at least 8,000 draws. An interval over 1/30 second counts as late.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| terminal | 30.13 | 21.33 | 2,678 / 5,993 | 224 / 225 | 43.97 | 34.20 | 6.49 | 23.01 |
| inline_read | 29.90 | 22.54 | 2,677 / 6,009 | 268 / 269 | 44.09 | 34.76 | 5.94 | 21.76 |
| triple_load | 30.97 | 20.56 | 2,345 / 6,371 | 224 / 225 | 44.01 | 34.55 | 6.10 | 22.66 |

**terminal** used over 33.33 ms of game thread CPU time in 154 of 225 fleet frames. The draw phase exceeded that time on 103. Audio gaps totaled 4 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,359,605 of 29,622,272 visibility checks through the last sample, including loading. Of the first 29,622,271 checks, 9,468,375 ended after the plane test and 11,245,020 after the size test. The longest unbroken sequence of late frames lasted 13.27 seconds.

**inline_read** used over 33.33 ms of game thread CPU time in 195 of 269 fleet frames. The draw phase exceeded that time on 145. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,851,078 of 30,146,560 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 16.33 seconds.

**triple_load** used over 33.33 ms of game thread CPU time in 169 of 225 fleet frames. The draw phase exceeded that time on 120. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 20,025,505 of 28,311,552 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 11.33 seconds.

Across these three flights, **716 of 719 fleet frames missed 30 fps**. The game thread used over 33.33 ms of CPU time on 518 frames. Drawing alone took that long on 368. Mean fleet intervals ranged from 43.97 to 44.09 ms. Even the fastest overall run, **triple_load**, missed 224 of 225 fleet deadlines. It also compiled two additional graphics programs. We kept the 624.19 ms maximum and every other controlled flight interval in the results. We have yet to isolate the cost of compilation. Fleet encounters varied in length. All three are development builds.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py strips terminal inline_read triple_load` to locate the longest stretches below 30 fps.

### Can repeated graphics commands save game thread time at Endor?

**snapshots** lets the queue reference an immutable copy after a byte comparison. Only the consumer can release the last use of a slot. We tested record order and contents after overwriting the source buffer immediately after submission. The test covered 500,000 records with host sanitizers and 150,000 under ARM64 emulation.

**list_state** caches complete, uninterrupted display list scans. Every replay checks the input state and all command bytes. The renderer still receives all commands in order. The reference and candidate agreed across 386,048 test sequences on both the host and emulated ARM64, including 50,420 cache hits per suite. Lists containing synchronization points always use the original parser.

**combined_lists** shares the parser's immutable snapshot with the graphics worker. It also covers larger lists, up to 128 KiB. A busy slot cannot be overwritten. A different list can still use the ordinary queue.

These trials start from **strips**. The first two each reserve 8 MiB for cached bytes. The last reserves 16 MiB. Metadata adds to these amounts. The reuse figures include startup.

The CubeXX used the [timed control](#how-much-cpu-time-does-rogue-squadron-ii-use-at-endor) settings, 416×312 and 468 cached programs. Mean fps, the five-second low and late intervals cover controlled flight. The final five columns cover fleet frames with at least 8,000 draws. An interval over 1/30 second counts as late.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| snapshots | 28.88 | 20.71 | 2,986 / 5,745 | 311 / 312 | 44.98 | 35.86 | 6.02 | 22.33 |
| list_state | 29.91 | 21.57 | 2,846 / 5,900 | 250 / 252 | 44.16 | 35.35 | 5.99 | 22.12 |
| combined_lists | 30.82 | 21.40 | 2,525 / 6,150 | 325 / 327 | 44.78 | 35.72 | 6.50 | 21.74 |

**snapshots** used over 33.33 ms of game thread CPU time in 276 of 312 fleet frames. The draw phase exceeded that time on 227. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,275,807 of 30,408,704 visibility checks through the last sample, including loading. The queue reused 386,961 of 2,490,368 entries and 2,422,213,355 of 7,311,196,485 bytes. The ordinary copy handled 44,933 conflicts with slots still in use. The longest unbroken sequence of late frames lasted 15.68 seconds.

**list_state** used over 33.33 ms of game thread CPU time in 214 of 252 fleet frames. The draw phase exceeded that time on 172. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,593,033 of 29,884,416 visibility checks through the last sample, including loading. The parser reused 424,081 of 589,823 eligible lists, covering 1,854,932,192 of 2,614,152,480 bytes. The longest unbroken sequence of late frames lasted 9.41 seconds.

**combined_lists** used over 33.33 ms of game thread CPU time in 271 of 327 fleet frames. The draw phase exceeded that time on 221. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,276,211 of 29,622,272 visibility checks through the last sample, including loading. The parser reused 453,635 of 655,359 eligible lists, covering 4,963,187,200 of 6,588,034,944 bytes. Queue references covered 5,357,811,552 of 7,086,967,553 bytes. Lists over 32 KiB accounted for 3,715,433,088 of the referenced bytes. The longest unbroken sequence of late frames lasted 16.57 seconds.

Across these three flights, **886 of 891 fleet frames missed 30 fps**. The game thread used over 33.33 ms of CPU time on 761 frames. Drawing alone took that long on 620. The combined trial reused about three quarters of the queued bytes. Its fleet frames still took 44.78 ms on average. Cutting command copies alone did little for the busiest scene. Fleet encounters varied in length. All three are development builds.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py strips snapshots list_state combined_lists` to locate the longest stretches below 30 fps.

### Can faster command copies or fewer screen-size calculations improve Endor?

The two trials start from **strips**. Each changes a different part of frame preparation. The [previous run](#can-simpler-triangle-checks-or-a-smaller-command-queue-improve-endor) missed 226 of 227 fleet frame deadlines.

**cache_lines** aligns long queue writes to 64 bytes and requests upcoming cache lines while copying. The command order test checked 500,000 records with sanitizers on the host and 150,000 under ARM64 emulation. It includes unaligned sources, queue wraparound and waits for completion.

**extent** keeps the running screen bounds but checks the final width and height only when they can affect visibility. Two ARM64 test suites of 1,018,000 inputs each agreed with the original decisions, including which inputs needed the fallback.

The CubeXX used the [timed control](#how-much-cpu-time-does-rogue-squadron-ii-use-at-endor) settings, 416×312 and 468 cached programs. Mean fps, the five-second low and late intervals cover controlled flight. The final five columns cover fleet frames with at least 8,000 draws. An interval over 1/30 second counts as late.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| cache_lines | 28.69 | 21.53 | 3,125 / 5,672 | 273 / 276 | 45.03 | 36.35 | 6.06 | 23.06 |
| extent | 30.59 | 21.65 | 2,627 / 6,124 | 290 / 292 | 44.48 | 34.85 | 6.30 | 22.31 |

**cache_lines** used over 33.33 ms of game thread CPU time in 261 of 276 fleet frames. The draw phase exceeded that time on 245. Audio gaps totaled 5 and dropped blocks totaled 0 across complete reports. The strip loop handled 22,601,279 of 30,670,848 visibility checks through the last sample, including loading. The aligned copy handled 888,878 of 2,490,368 entries, moving 7,008,888,583 bytes through that path. The longest unbroken sequence of late frames lasted 17.44 seconds.

**extent** used over 33.33 ms of game thread CPU time in 231 of 292 fleet frames. The draw phase exceeded that time on 184. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. The strip loop handled 21,109,890 of 29,360,128 visibility checks through the last sample, including loading. The longest unbroken sequence of late frames lasted 23.97 seconds.

Across the two flights, **563 of 568 fleet frames missed 30 fps**. Across those 568 fleet frames the game thread used over 33.33 ms of CPU time on 492, including 429 where drawing alone took that long. The **extent** run averaged 30.59 fps over the flight but missed 290 of 292 fleet deadlines. Its mean fleet frame took 44.48 ms, close to the earlier 44.37 ms with **strips**. Fleet encounters varied in length. Both tests are development builds.

Run `python docs/check_renderer.py` to verify the [frame timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Use `python docs/check_pacing.py strips cache_lines extent` to locate the longest stretches below 30 fps.

## 2026-12-24

### Can simpler triangle checks or a smaller command queue improve Endor?

**strips** groups the visibility tests for qualifying triangle strips. On emulated ARM64 two synthetic suites of 1,018,000 cases each agreed with the original on which inputs to accept, reject or send to the fallback path.

**compact** uses the original visibility tests and cuts the command queue allocation from 16 MiB to 512 KiB. Commands above 128 KiB take the existing synchronous path. A stress test with a 1 KiB queue verified the order and contents of two million records with sanitizers on the host and 240,000 under ARM64 emulation.

The CubeXX used the [timed control](#how-much-cpu-time-does-rogue-squadron-ii-use-at-endor) settings, 416×312 and 468 cached programs. Mean fps, the five-second low and late intervals cover controlled flight. The final five columns cover fleet frames with at least 8,000 draws. An interval over 1/30 second counts as late.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| strips | 30.18 | 21.92 | 2,537 / 6,048 | 226 / 227 | 44.37 | 34.19 | 7.14 | 22.37 |
| compact | 28.91 | 19.57 | 3,090 / 5,806 | 283 / 283 | 45.88 | 36.01 | 6.23 | 23.01 |

**strips** used over 33.33 ms of game thread CPU time in 157 of 227 fleet frames. The draw phase exceeded that time on 115. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. The specialized loop handled 20,895,109 of 29,097,984 visibility tests through the last counter sample, including loading. The longest unbroken sequence of late frames lasted 24.68 seconds.

**compact** used over 33.33 ms of game thread CPU time in 252 of 283 fleet frames. The draw phase exceeded that time on 215. Audio gaps totaled 3 and dropped blocks totaled 0 across complete reports. Through the last complete report, 2,490,368 queue entries carried 7,331,686,058 bytes. The queue wrapped 14,631 times and the producer waited for space on 3,416 entries. These counters also include loading. The first oversized packet contained 156,000 bytes. The longest unbroken sequence of late frames lasted 21.96 seconds.

Across the two flights, **509 of 510 fleet frames missed 30 fps**. Across those 510 fleet frames the game thread used over 33.33 ms of CPU time on 409, including 330 where drawing alone took that long. Fleet encounters varied in duration. The smaller queue saved 15.5 MiB of allocated capacity but missed every fleet deadline. This measures the queue allocation only. The allocator and cache behavior make physical memory usage a separate question. The triangle test passed 30 fps on average and still fell to 21.92 fps over five seconds. We kept both trials separate from the player build.

Run `python docs/check_renderer.py` to verify the [timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Run `python docs/check_pacing.py strips compact` to locate the longest stretches below 30 fps.

### What do command copies and virtual memory reads cost at Endor?

The **inplace** and **counted** trials use the same reader. It reads a contiguous batch in place when all commands can go to the worker together. It keeps a private copy before a callback or synchronization point and preserves partial commands for the next batch. On both the host and emulated ARM64, each reader matched the reference on command data, ordering and register state in 190,464 synthetic traces.

The CubeXX used the [timed control](#how-much-cpu-time-does-rogue-squadron-ii-use-at-endor) settings, 416×312 and 468 cached programs. Mean fps, the five-second low and late intervals cover controlled flight. The final five columns cover fleet frames with at least 8,000 draws. An interval over 1/30 second counts as late.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| inplace | 31.16 | 21.26 | 2,255 / 6,413 | 448 / 450 | 45.21 | 37.07 | 5.50 | 20.45 |
| counted | 28.98 | 21.56 | 3,026 / 5,795 | 270 / 270 | 45.27 | 34.74 | 8.02 | 21.83 |
| mapped | 28.52 | 20.19 | 2,949 / 5,674 | 312 / 312 | 45.36 | 34.24 | 7.55 | 21.91 |

**inplace** used over 33.33 ms of game thread CPU time in 373 of 450 fleet frames. The draw phase exceeded that time on 328. Audio gaps totaled 1 and dropped blocks totaled 0 across complete reports. This run never reached the initial threshold of 65,536 eligible batches. The second run reports input totals every 8,192 reads. The longest unbroken sequence of late frames lasted 19.71 seconds.

**counted** used over 33.33 ms of game thread CPU time in 192 of 270 fleet frames. The draw phase exceeded that time on 147. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. Through the last complete input report, 302,706 of 357,904 incoming spans arrived with a partial command in the buffer. Only 1,656 spans went directly to the renderer, avoiding 1,920,800 of 655,422,048 staging bytes (0.29%). A separate counter recorded 983,041 display lists containing 6,332,731,200 bytes. These lists already bypass this staging buffer. Both counters include loading and stop at different sample boundaries. The longest unbroken sequence of late frames lasted 15.38 seconds.

**mapped** used over 33.33 ms of game thread CPU time in 206 of 312 fleet frames. The draw phase exceeded that time on 141. Audio gaps totaled 2 and dropped blocks totaled 0 across complete reports. One new graphics program took 642.5 ms to compile. The longest presentation interval was 834.72 ms, including 780.41 ms of submission. That interval had 4,488 draws and falls outside the fleet sample. This test used the original command reader. It inlined the existing virtual memory read helper in nine game modules. Their machine code grew from 1,182,524 to 1,750,404 bytes, an increase of 48%. The host and emulated ARM64 tests each matched 76,800 scalar sequences, 38,400 paired transfers and 1,000,000 address ranges. The longest unbroken sequence of late frames lasted 17.43 seconds.

Across the three flights, **1,030 of 1,032 fleet frames missed 30 fps**. Across those 1,032 fleet frames the game thread used over 33.33 ms of CPU time on 771, including 616 where drawing alone took that long. Fleet encounters varied in duration. Compare the fleet intervals alongside the whole-flight averages. The small fraction of copies saved and the slow five-second windows leave the player build unchanged.

Run `python docs/check_renderer.py` to verify the [timings](docs/renderer-gaps.csv) and [thread costs](docs/endor-threads.csv). Run `python docs/check_pacing.py inplace counted mapped` to locate the longest stretches below 30 fps.

### Does reading graphics commands in groups help Rogue Leader?

Two Endor flights tested separate changes to the [timed control](#how-much-cpu-time-does-rogue-squadron-ii-use-at-endor). All three used 416×312, 468 cached programs, the same controls and the same graphics settings. The first three measurements cover the full flight under control. The last five cover frames with at least 8,000 game draws. Late frames exceeded 1/30 second.

| Trial | Mean fps | Low 5 s | Late / total | Fleet late / total | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| scan | 28.56 | 21.23 | 3,040 / 5,721 | 238 / 239 | 45.04 | 34.26 | 7.63 | 21.42 |
| registers | 29.31 | 20.56 | 2,859 / 5,792 | 320 / 321 | 45.86 | 35.60 | 7.04 | 21.85 |

**scan** grouped 35,651,585 five-byte commands into 6,449,998 runs on the game thread. Of those runs, 5,286,105 contained more than one command. It stops at incomplete data, a different command size, a copy or a synchronization marker. Host and emulated ARM64 checks agreed with the scalar reader for 820,897 inputs each.

**registers** ran separately on the graphics worker. It forwarded 32,505,858 register writes in 5,777,092 runs, including 1,086,374 single writes. It preserved write order and updated the register mask and texture state for every write. Special commands took the existing path. Host and emulated ARM64 checks each matched 786,432 state transitions.

Command totals include loading and stop at the last complete sample. Across the two flights, **558 of 560 fleet frames missed the 30 fps deadline**. The game thread alone used more than 33.33 ms of CPU in 406 fleet frames. The drawing part alone exceeded that threshold in 304. These counts overlap. The game still waits for queued work before reusing memory. Run `python docs/check_renderer.py` to verify the [frame times](docs/renderer-gaps.csv) and [thread measurements](docs/endor-threads.csv).

#### How long do the frame drops last?

The longest continuous stretch of late frames lasted **19.916 s (456 frames)** in `scan` and **17.078 s (373 frames)** in `registers`. On the unchanged `player468` it lasted 16.551 s (390 frames). These stretches include every frame between the first and last missed deadline in a row. A single on-time frame or a break in player control ends the stretch.

Run `python docs/check_pacing.py player468 scan registers` to find the longest late and on-time stretches in each flight. The [checker](docs/check_pacing.py) uses integer nanoseconds for the deadline. It accepts `--fps 60` for the higher target. For Halo 2, download the [Cairo frame data](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/docs/renderer-gaps.csv) as `cairo-gaps.csv` and run `python docs/check_pacing.py --csv cairo-gaps.csv selector rgba overlap_idle overlap_idle_repeat`. Run `python docs/test_pacing.py` to verify the boundary cases and published totals.

### How much CPU time does Rogue Squadron II use at Endor?

We timed four more flights at 416×312 on the same CubeXX. Each started with 468 cached graphics programs and the same controller inputs. **All four still dip below 30 fps.** Mean fps, the five-second low and the late count cover the full flight under player control. The fleet columns cover individual frames with at least 8,000 game draw calls.

| Trial | Mean fps | Low 5 s | Late / total | Fleet frames | Interval ms | Game CPU ms | FIFO wait ms | Submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| timed | 29.49 | 21.24 | 2,883 / 5,924 | 294 | 45.01 | 34.63 | 7.20 | 21.25 |
| combined | 28.83 | 21.08 | 3,107 / 5,866 | 313 | 45.51 | 34.66 | 7.72 | 21.46 |
| planes | 29.93 | 21.39 | 2,659 / 6,113 | 264 | 45.72 | 35.07 | 7.68 | 20.50 |
| queue | 29.34 | 21.54 | 2,820 / 5,771 | 250 | 44.68 | 34.06 | 7.33 | 21.26 |

**timed** adds clocks to the current player. **combined** compiles 13 frequently sampled game modules together at a higher optimization level. **planes** starts from the timed build and defers perspective division while every vertex lies outside a common clipping plane. If the next group crosses the plane, it rechecks the whole draw. Across 28,573,696 checks through the last counter report, including menus, 6,980,732 avoided the extra work and 152,788 required a second pass. The visibility decisions and fallbacks matched the previous code on 2,036,000 synthetic inputs.

**queue** lets the game thread publish up to four graphics packets together. It publishes immediately after 512 bytes, before a wait for space and when the game needs the queue to drain. The last complete counter sample recorded 1,040,844 publications for 2,097,152 packets, including synchronization markers and time outside the flight. This cut updates to the shared queue position by 50.4%. The test preserved order across two million records in a small queue on the host and another 240,000 under emulated ARM64.

The game thread alone used more than the 33.33 ms frame budget on average in the fleet sample. Of 1,121 fleet intervals across the four flights, 1,118 exceeded the budget. We kept the current player build.

Game CPU measures the time the game thread ran between consecutive frame completions. FIFO wait measures elapsed time waiting for the graphics command queue. Submission runs on another thread. These numbers overlap and cannot be added. Flights can differ in draw count, shader compilation and timing, so small changes in one flight need another run.

Run `python docs/check_renderer.py` to recalculate the table and the slowest five seconds from the [thread measurements](docs/endor-threads.csv) and [frame intervals](docs/renderer-gaps.csv). The earlier [fleet comparison](#what-slows-down-the-endor-fleet-battle) groups frames by the average draw count of a whole report.

### Did seven more cached programs help Rogue Squadron II?

The unchanged player started an Endor flight with **475 cached graphics programs**. It averaged **29.35 fps** in 205.29 seconds under control. The slowest five seconds averaged **15.27 fps**. The busiest complete reports, each with at least 8,000 game draws per frame, measured 22.5, 22.8 fps.

The [frame intervals](docs/renderer-gaps.csv) and [load reports](docs/renderer-load.csv) label this test `player475`. It used the same settings, controls and executable as `player468`. Seven unique entries collected on this handheld increased the cache by 78,956 bytes. Late in the flight a new shader took 765.6 ms to compile. The adjacent graphics submission took 1,468.99 ms. These timings can overlap. The last printed counter reported one compile. The saved cache contained two additional programs. P95 was 46.84 ms, P99 was 60.00 ms and the longest interval was 1571.06 ms. 3,006 of 6,025 intervals exceeded 1/30 second.

The earlier queue trial recorded an 845.9 ms shader compilation and a 1,039.61 ms frame interval. The cache can only cover programs the device has seen before. Battle load and flight paths vary between trials. The 30 fps floor is still open.

### What slows down the Endor fleet battle?

The same **Rogue Squadron II** player with two extra cached shaders averaged **30.38 fps** over 205 seconds of Endor flight at 416×312. It compiled no new programs during this run. The slowest five seconds averaged **21.71 fps**. The two busiest fleet reports averaged **22.8 and 22.3 fps**. The player still drops below 30 fps in combat.

In **Rogue Squadron II** at 416×312, a worker prepared texture updates while the graphics thread submitted draws. Two Endor flights with the same build averaged **30.31 and 29.86 fps**. The slowest five seconds averaged **22.07 and 20.39 fps**. The busiest fleet sections still fall below 30 fps.

| Build | Seconds | Mean fps | Low 5 s | P95 ms | P99 ms | Max ms | Late at 30 fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| reference | 206.12 | 28.39 | 20.87 | 48.85 | 91.34 | 209.52 | 2782 / 5852 |
| larger_cache | 208.15 | 28.53 | 20.46 | 48.46 | 85.25 | 211.00 | 2881 / 5939 |
| worker | 205.19 | 28.70 | 16.16 | 48.97 | 86.72 | 931.13 | 2652 / 5889 |
| direct | 200.82 | 29.10 | 20.91 | 47.79 | 87.09 | 228.38 | 2754 / 5843 |
| exchange | 192.06 | 28.02 | 21.05 | 47.92 | 87.39 | 222.02 | 3007 / 5381 |
| pooled | 207.50 | 29.01 | 8.18 | 47.13 | 89.44 | 1991.55 | 2653 / 6020 |
| partial | 198.22 | 26.99 | 18.62 | 50.73 | 82.69 | 818.76 | 3190 / 5351 |
| distance | 197.82 | 27.79 | 20.11 | 49.23 | 86.14 | 218.38 | 2998 / 5498 |
| packed | 197.72 | 27.58 | 20.24 | 49.49 | 80.63 | 1250.37 | 3053 / 5454 |
| split | 204.64 | 28.87 | 20.18 | 48.32 | 81.41 | 224.66 | 2766 / 5908 |
| joined | 205.98 | 29.06 | 20.03 | 48.72 | 89.43 | 124.05 | 2774 / 5986 |
| expanded | 205.62 | 29.44 | 21.42 | 46.13 | 89.36 | 209.74 | 2832 / 6054 |
| triple | 201.36 | 28.14 | 18.70 | 48.15 | 54.92 | 455.84 | 3108 / 5666 |
| bounds | 194.49 | 29.68 | 22.56 | 44.87 | 61.94 | 879.76 | 2843 / 5772 |
| warmed | 209.34 | 29.38 | 20.59 | 47.58 | 54.02 | 75.98 | 3038 / 6150 |
| texture | 208.10 | 27.02 | 17.56 | 80.85 | 98.94 | 331.26 | 2939 / 5623 |
| player | 200.96 | 29.47 | 20.56 | 47.35 | 56.80 | 237.33 | 2827 / 5923 |
| short | 204.01 | 28.80 | 21.31 | 47.41 | 66.60 | 238.85 | 3137 / 5875 |
| parallel | 204.99 | 30.31 | 22.07 | 46.98 | 60.14 | 209.52 | 2706 / 6213 |
| repeat | 204.91 | 29.86 | 20.39 | 47.69 | 58.69 | 208.29 | 2597 / 6119 |
| third | 206.53 | 30.33 | 20.65 | 47.18 | 52.58 | 211.55 | 2568 / 6264 |
| stereo | 211.04 | 29.85 | 20.24 | 48.94 | 60.85 | 227.73 | 2789 / 6300 |
| packets | 211.47 | 30.10 | 21.65 | 47.36 | 58.49 | 237.72 | 2854 / 6366 |
| decode | 205.71 | 29.16 | 20.91 | 48.20 | 64.81 | 1074.97 | 2859 / 5999 |
| warm | 206.04 | 29.54 | 18.39 | 47.84 | 60.73 | 814.63 | 2803 / 6087 |
| player468 | 205.20 | 30.38 | 21.71 | 47.12 | 56.13 | 203.73 | 2614 / 6234 |

The reference flight also appears in the earlier resolution comparison. All flights used Knulli, audio and a cache of 774 pipelines. The first three used 458 stored graphics programs. The later runs used 460, including two encountered on the worker run.

- **larger_cache** tracks up to 384 rows of data per upload instead of 256. **worker** prepares row updates on another CPU core.
- **direct** uses the larger cache and sends matching triangle strips to the driver without expanding them. **exchange** also swaps the buffers used for row history.
- **pooled** adds bounded reuse of geometry buffers to exchange. One gap lasted 1.99 seconds, with 1.83 seconds in graphics submission. We excluded a separate larger trial after the memory guard stopped it during startup.
- **partial** uses direct submission and keeps the visible triangles of partially clipped strips and fans. **distance** also reduces detail in small projected groups of at least twelve vertices. This can change distant geometry.
- **packed** stores shorter triangle strips alongside the original data. Its longest pause was 1.25 seconds, including 1.19 seconds submitting graphics work.
- **split** skips an unchanged block between two texture updates. In the two heaviest reports, uploads averaged 5.80 ms per frame, close to the 5.89 ms in three comparable reports for direct submission.
- **joined** connects the shorter strips using repeated vertices to avoid graphics state changes. **expanded** separately checks whether a whole group of lines or points lies outside the camera view, allowing for their onscreen width.
- **triple** runs the same executable as **direct** with three sets of graphics buffers in rotation instead of two. The driver compiled three more programs during this run. One compilation report came 26 ms before the end of the longest pause. The logs cannot isolate how much of that pause came from compilation.
- **bounds** builds on **expanded** and tells the graphics driver the lowest and highest vertex indices used by each eligible large draw. In samples from reports with at least 8,000 draws per frame, submission time fell from 32.17 ms in **expanded** to 22.24 ms. Total time fell from 45.06 to 43.00 ms. The longest pause coincided with a new shader program.
- **warmed** repeats **triple** with 463 programs in the shader cache. The driver compiled no new programs. The longest interval fell from 455.84 to 75.98 ms and the reports recorded no audio gaps.
- **texture** sends selected integer textures directly through the graphics context to avoid one copy. This run averaged 27.02 fps and recorded 31 audio gaps and nine dropped blocks.
- **player** repeats **bounds** with 466 cached programs. The player build averaged 29.47 fps over 200.96 seconds of flight. Its slowest five seconds averaged 20.56 fps. Three dense fleet reports ranged from 22.6 to 23.7 fps.
- **short** also supplies index ranges for small triangle draws. The five-second low rose to 21.31 fps, while the mean fell to 28.80 fps. Each row covers one flight, so small differences need a repeat test.
- **parallel** uses the same visibility tests, draw calls and 466 cached programs as **player**. A worker compares the vertex and attribute textures while the render thread submits work. It only uploads changed rows and keeps the frame data until both tasks finish.
- **repeat** uses the same executable and settings. The two flights averaged 30.31 and 29.86 fps. The slowest five seconds averaged 22.07 and 20.39 fps. The busiest fleet reports still fell below 30 fps.
- **third** rotates three graphics buffers with the same worker. The mean reached 30.33 fps. The two busiest reports averaged 21.8 and 22.1 fps. The third buffer did not improve the fleet battle in this test.
- **stereo** converts existing stereo samples and tracks the peak in one pass. The PC and emulated ARM checks matched all 8,262,643 samples and peak readings. The flight averaged 29.85 fps with a five-second low of 20.24 fps.
- **packets** keeps the original audio path. The game thread copies short graphics commands directly into its queue. The ordering test passed two million records. The flight averaged 30.10 fps with a five-second low of 21.65 fps. Both experiments use the two-buffer **parallel** settings. Both keep the same resolution, effects and visibility tests.
- **decode** starts from **parallel** and combines the graphics command length check with its state update. The PC and emulated ARM tests each matched the original decoder on 190,464 input sequences, including truncated commands and synchronization events. The flight averaged 29.16 fps. Reports with at least 8,000 game draws per frame ranged from 22.5 to 23.1 fps. One new shader program took 872 ms to compile during the longest pause, 1,074.97 ms.
- **warm** repeats **decode** with the same executable, route and inputs. Its cache retains all 466 previous programs and adds the one compiled in that flight. This run averaged 29.54 fps with a five-second low of 18.39 fps and a longest interval of 814.63 ms. The driver compiled a different program in 528.5 ms. The resulting cache contained all 467 original entries and that new one. The extra entry from the previous flight did not prevent another pause.
- **player468** uses the same player executable and inputs as **player**, adding the two shader programs found in **decode** and **warm**. It started with 468 cached programs and recorded 0 new shader compilations. The flight averaged 30.38 fps, with a five-second low of 21.71 fps and a longest interval of 203.73 ms. Fleet density varies across flights.

In reports with at least 8,000 game draws per frame, the worker reduced average upload time from 6.10 ms in **player** to 5.07 and 5.02 ms. The gap between finishing the previous frame and reaching the end of recording the next frame grew from 11.73 ms to 12.55 and 14.16 ms. The full frame intervals averaged 43.35, 43.65 and 44.44 ms respectively. We excluded the first and last quarter second of each five-second report to align the clocks. These samples cover 308, 203 and 200 frame intervals. A third buffer gave 45.73 ms across 194 intervals using the same rule.

The game thread also needs attention. In one scheduler sample per flight with at least 99% of its duration inside the busy fleet reports, the game thread used 34.41 and 34.19 ms of CPU time per frame in **parallel** and **repeat**. The render thread used 29.62 and 28.76 ms. Those threads run concurrently, so their times overlap. The 30 fps budget is 33.33 ms.

#### Frame times in the fleet battle

The [stage timings](docs/renderer-stages.csv) split each interval in those busy reports into four consecutive parts. Before upload includes waiting for the next frame and the last preparation steps. Submission includes driver calls. Display ends when the presentation call returns. These are elapsed times, so they include waiting. Each row below gives means in milliseconds. The last column counts whole frames longer than 1/30 second.

| Build | Before upload | Upload | Submit | Display | Total | Late frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| player | 12.58 | 6.10 | 21.66 | 3.00 | 43.35 | 303/308 |
| parallel | 13.92 | 5.07 | 21.69 | 2.97 | 43.65 | 199/203 |
| repeat | 15.48 | 5.02 | 20.89 | 3.05 | 44.44 | 199/200 |
| third | 15.56 | 5.26 | 21.98 | 2.94 | 45.73 | 193/194 |
| stereo | 19.23 | 4.14 | 19.09 | 2.68 | 45.15 | 393/394 |
| packets | 16.46 | 4.50 | 20.96 | 2.87 | 44.79 | 296/299 |
| decode | 13.85 | 5.11 | 21.88 | 2.91 | 43.75 | 200/204 |
| warm | 15.05 | 5.18 | 20.88 | 3.13 | 44.23 | 200/201 |
| player468 | 13.59 | 6.10 | 21.85 | 2.82 | 44.36 | 198/201 |

The two runs of **parallel** missed the deadline on 398 of 403 busy frames. Both copy experiments still fall below 30 fps in combat. The next test should measure which work holds up the next frame before it can reach the graphics driver. Flight paths and scene density vary between runs.

Run `python docs/check_renderer.py` to match each row to the recorded frame, sum its four durations and check that each busy report has data.

#### How much time does each stage take in the slowest five seconds?

The two flights with the same player missed the 33.33 ms deadline on **every frame** in their slowest five seconds. With 468 programs cached, the gap before the game reached the end of recording the next frame averaged **19.68 ms**. The submission callback averaged **18.71 ms**. Those two parts alone total **38.39 ms**. This makes both the game thread and graphics submission worth profiling further.

| Player cache | Segment | Intervals | Late | Previous tail | Recording gap | Dispatch | Upload | Submit | Display | Total |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 466 programs | 3 | 123–225 | 103/103 | 0.07 | 18.45 | 1.07 | 4.15 | 21.92 | 2.98 | 48.64 |
| 468 programs | 3 | 1–109 | 109/109 | 0.08 | 19.68 | 0.96 | 3.50 | 18.71 | 3.14 | 46.06 |

Each row gives mean milliseconds per frame. The previous tail runs from the last display return to the end of that frame's presentation loop. The recording gap runs from there until the game calls `end_recording()`, or zero if the game reached it earlier. Dispatch covers the remaining time before upload begins. The last three columns of work use the same boundaries as the fleet table above. These elapsed times include waiting. The recording gap cannot tell us how much CPU time the game thread used.

The [individual frame timings](docs/renderer-lows.csv) cover the lowest rolling window of each flight, which can fall outside the busiest fleet reports. Run `python docs/check_renderer.py` to find those windows independently in the full interval series, check all 212 frames and sum the six durations. The two samples cover different parts of the flight, so they cannot establish a speedup from the extra shaders.

#### Fleet density and sound

These [complete game reports](docs/renderer-load.csv) usually cover five seconds. They exclude partial reports at the ends of control segments. One worker report covers six seconds. The five-second lows above use the individual frame intervals so they can include slowdowns that cross report boundaries.

| Build | Reports | Reports at 8,000+ draws per frame (fps) | Audio gaps | Dropped blocks |
| --- | ---: | --- | ---: | ---: |
| reference | 38 | 21.9, 21.4, 22.0 | 2 | 0 |
| larger_cache | 36 | 21.8, 21.1 | 1 | 0 |
| worker | 36 | 21.5, 20.9 | 3 | 0 |
| direct | 37 | 22.2, 21.6, 22.3 | 3 | 0 |
| exchange | 34 | 22.5, 21.7, 22.0 | 3 | 0 |
| pooled | 39 | 21.8, 22.1 | 5 | 0 |
| partial | 36 | 21.0, 20.5 | 3 | 0 |
| distance | 34 | 21.6, 20.9 | 1 | 0 |
| packed | 35 | 21.8, 21.3 | 5 | 0 |
| split | 36 | 21.5, 21.1 | 1 | 0 |
| joined | 36 | 21.9, 21.5 | 0 | 0 |
| expanded | 38 | 22.9, 21.6, 22.4 | 2 | 0 |
| triple | 36 | 21.8, 21.9 | 3 | 0 |
| bounds | 34 | 23.7, 22.7 | 4 | 0 |
| warmed | 37 | 21.8, 22.1 | 0 | 0 |
| texture | 38 | 22.6, 22.5 | 31 | 9 |
| player | 34 | 23.7, 22.6, 22.8 | 3 | 0 |
| short | 37 | 23.5, 22.5 | 4 | 1 |
| parallel | 36 | 23.3, 22.4 | 2 | 0 |
| repeat | 35 | 22.7, 22.3 | 2 | 0 |
| third | 35 | 21.8, 22.1 | 1 | 0 |
| stereo | 38 | 23.0, 22.2, 22.4, 20.8 | 3 | 0 |
| packets | 39 | 22.4, 22.4, 22.1 | 3 | 0 |
| decode | 36 | 23.1, 22.5 | 3 | 0 |
| warm | 37 | 22.7, 22.5 | 5 | 0 |
| player468 | 37 | 22.8, 22.3 | 1 | 0 |

We measured the time between returns from the main display call. A late interval exceeds 1/30 second. The five-second low uses each possible start and the first return at least five seconds later within the same control segment. P95 and P99 use nearest ranks. The results describe delivery to the display system. A camera would be needed to measure the panel directly.

The [summary](docs/renderer-results.csv) and [individual frame intervals](docs/renderer-gaps.csv) come with a [Python verifier](docs/check_renderer.py). Run `python docs/check_renderer.py` from the repository root to reproduce the table without a game build. Each configuration has one run on one RG CubeXX. Enemy activity, loading and time under control vary between runs.

### Rogue Squadron II

**Battle of Endor** is a heavier test than the Death Star Attack opening. We verified level 9, player control and the fleet battle on an RG CubeXX. Both flights used the same program, scripted controller inputs, reduced resolution and distant detail. The second flight reused the first flight's OpenGL program cache. No change to those graphics settings was needed.

| Starting cache | Control time | Mean fps | Lowest rolling 5 s | Longest frame gap | Gaps over 50 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Earlier missions | 177.3 s | 23.29 | 4.77 fps | 3,039 ms | 187 |
| Includes Endor | 198.2 s | 25.73 | 15.66 fps | 790 ms | 199 |

The [flight data](docs/endor.csv) contains 9,229 intervals between successful presentations, measured in nanoseconds. Flight 1 has three continuous segments and flight 2 has four. Keep each segment separate when calculating the lowest rolling rate.

Each flight had three complete reports with at least 8,000 game draw calls per frame. Those fleet scenes ran at **13.0–19.4 fps** on the first visit and **17.6–20.9 fps** on the repeat.

The game compiled 125 programs on the first visit and 15 on the return visit, including menus and cinematics. In complete performance reports during flight, audio had 33 gaps and 7 dropped blocks on the first visit, then 32 gaps and no dropped blocks. The worst stalls were shorter with the extra cache. Scene complexity varied and both flights fell short of sustained 30 fps.

The table uses time between completed frame presentations while the player had control. We exclude cutscenes and never count across a break in control. For each starting frame, we take the first ending frame at least five seconds later. The slowest such interval can fall between two of the game's regular reports. This matters when comparing the table with the earlier five-second reports below.

#### What helps during the Endor battle?

We repeated Endor with sound on and measured only intervals with flight control. The first two tests started with 420 cached graphics programs. The last three started with the same expanded cache of 452. All five used the same controller script. The flight paths and encounters varied, so treat small differences as provisional.

| Experiment | Internal size | Control time | Mean fps | Lowest rolling 5 s | Longest gap | Fleet reports at 8,000+ draws/frame |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Repeat from the table above | 416×312 | 198.17 s | 25.73 | 15.66 | 790 ms | 17.6–20.9 fps |
| Smaller frame | 320×240 | 195.19 s | 26.48 | 0.57 | 4,896 ms | 16.5–20.3 fps |
| Expanded cache | 416×312 | 206.91 s | 25.86 | 14.55 | 1,081 ms | 16.5–20.0 fps |
| Less peripheral detail under load | 416×312 | 200.79 s | 25.96 | 16.38 | 726 ms | 16.5–21.2 fps |
| Upload only changed row ranges | 416×312 | 194.40 s | 26.43 | 16.28 | 909 ms | 17.9–19.6 fps |

The row test compared both ends of each texture with its previous contents and sent the range between the first and last changed rows. Over complete counter intervals in flight it avoided sending 48% of vertex rows and 31% of attribute rows. The two streams use separate counters. Sampled texture updates averaged 3.68 ms per frame, down from 5.79 ms in the expanded-cache run. The comparison itself took CPU time. This result keeps the original image size and detail settings, and still falls short of steady 30 fps in fleet combat.

#### Can we reduce the long pauses in Endor?

A profiling run reported zero new OpenGL program compilations. Even so, 413 of 569 render-worker CPU samples during submissions lasting at least 150 ms landed in Tint, the shader translator. The engine keeps separate pipeline and shader databases. We tried preparing pipelines before flight, then reusing both databases from a completed battle.

| Starting state at 416×312 | Preparation | Control time | Mean fps | Lowest rolling 5 s | Longest gap | Fleet reports at 8,000+ draws/frame |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Earlier missions | 469 pipelines in 3.0 s | 202.79 s | 26.96 | 13.73 | 748 ms | 16.9–20.9 fps |
| Includes Endor | 774 pipelines in 5.0 s | 194.15 s | 29.79 | 21.46 | 219 ms | 21.4 fps |
| Includes Endor and six more OpenGL programs | 774 pipelines in 4.4 s | 206.12 s | 28.39 | 20.87 | 210 ms | 21.4–22.0 fps |

The first two flights used the same build with changed-row uploads, the same 452 OpenGL programs and the same detail settings. The second flight had one complete report above the fleet threshold, down from three. Its average came close to 30 fps, but 2,192 of 5,784 frames took longer than 33.33 ms.

The third run reused the second run's starting databases and added six verified OpenGL program records. The engine reported zero new OpenGL compilations and no draws skipped for missing programs. In the three busiest reports, submitting graphics work alone used **36.71 ms of CPU time per frame**. That exceeds the 33.33 ms budget for 30 fps before uploads or display. This sample covers 290 complete frame intervals in the central 4.5 seconds of each five-second report. Both runs with Endor data had two audio gaps and zero dropped blocks in complete reports.

#### Does reducing resolution help after the shaders are ready?

**Battle of Endor averaged 30.49 fps at 320×240, with a low of 20.86 fps over five seconds.** The lower resolution helped most during lighter flight. It did little for the slowest part of the fleet battle.

We repeated the last test above with the same executable, controller input, 774-pipeline databases, 458 OpenGL program records, sound and detail settings. Each run prepared pipelines in 4.4 seconds. Both reported zero new OpenGL compilations. We changed the internal size for the whole run. The encounters varied with game timing.

| Internal size | Control time | Mean fps | Lowest rolling 5 s | Longest gap | Frames over 50 ms | Reports at 8,000+ draws/frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 416×312 | 206.12 s | 28.39 | 20.87 | 210 ms | 237 of 5,852 | 21.9, 21.4, 22.0 fps |
| 320×240 | 203.89 s | 30.49 | 20.86 | 94 ms | 68 of 6,217 | 21.8, 22.0 fps |

In the smaller frame test, 2,578 intervals exceeded the 33.33 ms budget. All 37 complete flight reports recorded zero audio gaps and zero dropped blocks. During the two densest reports, graphics submission still used 36.25 ms of CPU time per frame across 195 intervals measured as above. Distant ships and the HUD looked softer. A fixed lower resolution remains a test option. The default is unchanged.

The [321 complete performance reports](docs/endor-load.csv) list draw counts, frame rates and audio interruptions in table order. We calculated the totals and rolling lows from [49,291 individual frame intervals](docs/endor-gaps.csv). To reproduce a run, divide the interval count by the sum of elapsed nanoseconds, then multiply by one billion. For each rolling measurement, stop at the first frame at least five seconds after the start. Never join two segments across a break in control.

#### Does the ordinary mission menu work?

The same texture change in a build without the Endor mission override opened Death Star Attack. Controlled flight averaged **31.27 fps** in 155.09 seconds. The slowest rolling five seconds averaged **22.94 fps**. All 24 complete performance reports showed zero audio gaps or dropped blocks. An earlier run with pipeline preparation averaged 32.37 fps in 125.35 seconds and had a five-second low of 27.08. The flights cover different encounters.

### Halo 2 on the RG CubeXX

The ARM build reached the Delta Halo landing on Normal. A packed animation field triggered an alignment fault. The revised animation code passed 65,536 isolated ARM checks and the handheld completed the landing test.

Four encounters facing troops on the Delta Halo shoreline averaged **15.37 fps** over 48.13 seconds. The slowest rolling five seconds averaged **13.76 fps**. We excluded the approach and checkpoint reloads. The opening stretch of the Metropolis bridge averaged **23.08 fps** on foot over 86.06 seconds. The Scorpion run averaged **17.25 fps** over 176.81 seconds. Driving to the barricade averaged **12.19 fps** and firing from there averaged **18.68 fps**. See the [Halo 2 measurements](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md) for the mission tests and the separate Cairo Station checkpoint series.

#### Faster pixel transfers on the bridge

During the tank approach, one CPU worker spent most of its sampled time calculating pixel addresses and moving rows. A new ARM NEON routine converts 4×4 pixel blocks. At 480×360 with sound, the same stretch rose from **11.40 fps to 14.88 and 16.79 fps** on two runs. The corresponding five-second lows improved from 10.44 to 13.19 and 15.56 fps. Including the longer fight at the barricade, the two full runs averaged 20.19 and 19.74 fps. Neither held 30 fps.

Reducing the internal resolution to 320×240 reached only 11.77 fps on that approach. A different experiment saved 10.5 MiB of vertex storage but turned road surfaces black, so we rejected it. See the [bridge comparisons](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md#does-lowering-resolution-help-on-the-bridge) and [standalone conversion test](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/TESTING.md#check-the-arm-pixel-conversion-without-game-files).

In a follow-up test the renderer kept a 512×256 surface on the GPU until the CPU needed its contents. In the first 3,072 uses the CPU never needed to read or change those pixels. That run reached **17.11 fps** on the approach and **21.41 fps** over the full tank fight. The five-second lows were 14.92 and 14.31 fps respectively.

Spreading scheduled texture checks across frames brought the approach to **17.87 fps**, with a five-second low of **15.18**. The [render thread's recurring spike](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md#what-caused-the-slowdown-every-32-frames) fell from 56.93 to 39.71 ms. The second tank got past the barricade, so the full drives cover different fighting. The second full drive averaged 20.42 fps, with a five-second low of 12.73. These changes are still experimental.

## 2026-12-23

### Death Star Attack

An earlier Star Wars Rogue Squadron II: Rogue Leader test averaged
**32.83 fps** over two minutes of controlled flight in Death Star Attack.
Twenty of 24 five-second intervals reached 30 fps. The low was **27.7 fps**.
The game clock ran at 99.4% over 80.07 seconds of timing data. One audio
gap occurred during flight. This build groups visibility checks for
triangle strips and fans. All 55,287 sampled checks agreed with the
reference. Reusing upload buffers as well gave 31.00 fps with no gaps
during controlled flight. Both tests used the 100 ms sound queue.

Death Star Attack averaged **31.56 fps** over 110 seconds of controlled
flight with the 100 ms audio queue. The slowest five seconds averaged
**28.5 fps**. That run recorded no audio gaps.

The first two runs used 65% resolution per axis, 30% terrain distance, an
eight-pixel detail threshold and an 80 ms audio queue. These settings reduce
distant detail and can add sound latency. The clock column uses the portions
with game time measurements.

| Run | Flight time | Mean fps | Five-second range | Windows at or above 30 fps | Clock speed | Audio gaps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Flight | 125 s | 30.30 | 26.6–33.1 | 16 of 25 | 95.9% | 0 |
| Flight with graphics timing | 95 s | 30.48 | 27.3–35.6 | 10 of 19 | 96.0% | 1 |
| Three buffer sets | 130 s | 29.10 | 24.3–36.8 | 8 of 26 | 92.6% | 1 |
| Framebuffer reuse | 90 s | 31.23 | 28.1–34.7 | 12 of 18 | 97.6% | 2 |
| Default scheduling, CPU sampling off | 125 s | 29.72 | 24.2–33.5 | 14 of 25 | 94.6% | 2 |
| Reuse within a draw group | 115 s | 30.31 | 26.5–33.3 | 12 of 23 | 96.5% | 3 |
| Reuse across groups in a pass | 110 s | 30.94 | 27.5–33.2 | 15 of 22 | 99.1% | 0 |
| Mapped texture uploads | 95 s | 30.31 | 27.2–33.9 | 9 of 19 | 94.9% | 0 |
| Framebuffer reuse with revised timers | 115 s | 30.44 | 23.8–33.4 | 15 of 23 | 96.9% | 3 |
| Paired arithmetic | 125 s | 30.19 | 23.9–35.6 | 10 of 25 | 95.1% | 0 |
| GX command sizing | 90 s | 31.08 | 27.7–36.6 | 11 of 18 | 97.9% | 1 |
| GX command sizing and 100 ms audio queue | 110 s | 31.56 | 28.5–35.6 | 15 of 22 | 99.4% | 0 |
| Combined graphics changes with 80 ms audio queue | 125 s | 30.19 | 26.1–34.8 | 16 of 25 | 96.3% | 0 |
| Combined graphics changes plus material reuse | 85 s | 30.35 | 27.4–36.3 | 8 of 17 | 95.8% | 2 |
| Skip unneeded resets after display copy | 115 s | 31.39 | 25.0–35.0 | 20 of 23 | 100.4% | 1 |
| Sparse projection and shared clipping tests | 120 s | 30.95 | 20.5–36.5 | 16 of 24 | 97.7% | 4 |
| Short copies in the graphics code | 105 s | 31.46 | 23.9–36.1 | 17 of 21 | 98.3% | 2 |
| 100 ms queue with CPU sampling off | 115 s | 30.64 | 25.5–33.6 | 14 of 23 | 97.0% | 0 |
| Mapped uploads with 100 ms queue | 130 s | 29.53 | 23.0–38.2 | 8 of 26 | 94.3% | 0 |
| Block audio decoding | 115 s | 30.43 | 23.2–34.7 | 12 of 23 | 96.1% | 0 |
| Block audio and four-wide projection | 100 s | 31.39 | 25.2–35.2 | 14 of 20 | 97.8% | 1 |
| Post-copy reset and block audio decoding | 110 s | 31.15 | 27.7–35.8 | 14 of 22 | 96.7% | 0 |
| Depth discard after the last use | 125 s | 30.61 | 25.5–35.9 | 10 of 25 | 95.9% | 0 |
| Depth discard with sparse projection | 110 s | 32.45 | 24.3–36.4 | 20 of 22 | 100.0% | 1 |
| Same projection with reusable upload buffers | 125 s | 31.60 | 28.1–35.8 | 20 of 25 | 100.2% | 1 |
| Grouped checks for triangle strips and fans | 120 s | 32.83 | 27.7–36.8 | 20 of 24 | 99.4% | 1 |
| Same checks with reusable upload buffers | 125 s | 31.00 | 25.1–36.0 | 17 of 25 | 98.6% | 0 |
| Paired audio decoding with four-wide projection | 135 s | 30.32 | 26.8–36.2 | 12 of 27 | 96.2% | 0 |
| Paired audio decoding with fewer resets | 85 s | 30.99 | 26.5–35.7 | 11 of 17 | 95.8% | 0 |
| Paired audio decoding with depth discard and sparse projection | 105 s | 31.36 | 28.1–35.1 | 15 of 21 | 98.7% | 2 |
| Repeat of depth discard with sparse projection | 120 s | 29.35 | 25.4–34.3 | 10 of 24 | 94.7% | 0 |
| Grouped triangle checks and paired audio decoding | 125 s | 28.76 | 25.3–36.2 | 6 of 25 | 92.4% | 0 |
| Wake the command processor on queue drain | 135 s | 29.22 | 22.7–34.5 | 7 of 27 | 92.9% | 0 |
| Cache vertex attribute layouts | 125 s | 28.73 | 25.5–34.6 | 7 of 25 | 93.4% | 0 |
| Queue drain wakeup and cached vertex layouts | 130 s | 28.70 | 23.4–34.9 | 7 of 26 | 92.4% | 3 |
| Frequently used functions grouped by flight profile | 135 s | 29.31 | 26.7–35.0 | 8 of 27 | 93.7% | 0 |
| Swapped graphics command worker cores | 125 s | 29.02 | 25.2–35.3 | 9 of 25 | 92.2% | 0 |
| Repeat of the 32.83 fps build with full texture checks | 140 s | 28.87 | 25.0–34.9 | 8 of 28 | 92.1% | 1 |
| Combined depth and stencil cleanup | 120 s | 29.06 | 25.1–34.8 | 8 of 24 | 92.1% | 0 |
| Reuse texture upload buffers | 120 s | 28.77 | 25.7–35.9 | 5 of 24 | 93.2% | 0 |
| Group graphics queue notifications | 135 s | 29.58 | 26.0–34.1 | 9 of 27 | 94.2% | 0 |
| Separate the draw decoder from its caller | 130 s | 29.33 | 23.5–34.7 | 9 of 26 | 93.7% | 0 |
| Share CPU time between graphics workers | 130 s | 29.25 | 26.0–35.1 | 9 of 26 | 93.4% | 0 |
| Separate draw decoding and scan vertex indices together | 140 s | 29.36 | 25.7–35.2 | 9 of 28 | 92.3% | 0 |
| Wait longer for large graphics command batches | 135 s | 29.49 | 25.9–35.0 | 10 of 27 | 94.4% | 0 |
| Report completed graphics work in batches | 125 s | 28.96 | 24.0–34.7 | 8 of 25 | 93.2% | 0 |
| Scan paired vertex index ranges with ARM NEON | 120 s | 29.87 | 26.6–35.5 | 11 of 24 | 94.5% | 0 |
| Delay detaching framebuffer textures | 105 s | 30.07 | 26.4–33.1 | 9 of 21 | 96.3% | 0 |
| Combine texture stage selection, register writes and visibility checks | 140 s | 29.35 | 25.7–35.2 | 9 of 28 | 94.0% | 0 |
| Record CPU activity during the full texture checks | 135 s | 29.35 | 26.0–34.3 | 8 of 27 | 93.2% | 0 |
| Repeat the visibility and register build with texture tracking | 115 s | 31.76 | 26.0–36.5 | 16 of 23 | 99.5% | 0 |
| Record CPU activity with tracking restored | 115 s | 31.53 | 27.7–35.8 | 16 of 23 | 99.4% | 0 |
| Reuse attribute layouts and scan vertex indices together | 130 s | 30.97 | 24.5–37.2 | 15 of 26 | 96.2% | 1 |
| Delay the projected size check until other visibility tests finish | 115 s | 31.95 | 26.2–35.5 | 19 of 23 | 99.6% | 0 |
| Use fixed lengths for common graphics commands | 120 s | 32.35 | 29.6–36.8 | 22 of 24 | 99.7% | 0 |
| Wake the command processor on queue drain with texture tracking | 90 s | 32.39 | 29.0–35.4 | 17 of 18 | 99.7% | 0 |
| Combine queue wakeups with changes to command delivery | 95 s | 31.97 | 27.9–35.3 | 16 of 19 | 97.4% | 0 |
| Combine faster command decoding and cached vertex layouts | 115 s | 33.55 | 28.8–36.3 | 22 of 23 | 101.7% | 0 |
| Combine vertex layout reuse and queue wakeups | 70 s | 31.84 | 28.4–35.6 | 9 of 14 | 99.8% | 1 |
| Read several drawing commands in one pass | 95 s | 32.57 | 28.4–36.0 | 17 of 19 | 101.8% | 0 |
| Limit the game clock adjustment during flight | 130 s | 30.84 | 26.9–35.9 | 17 of 26 | 97.5% | 0 |
| Track changed textures and recheck palettes | 120 s | 30.94 | 26.3–35.5 | 16 of 24 | 98.0% | 0 |
| Combine texture tracking with the new command parser | 110 s | 32.47 | 28.3–35.1 | 20 of 22 | 99.4% | 0 |

#### How often did individual frames take longer than 33.33 ms?

Skipping empty overlays avoided 7,732 of 9,984 overlay passes counted
across one test. Flight averaged 31.87 fps, with no audio gaps and a
five-second low of 29.1 fps. Even so, 891 of 4,195 intervals between
successful frame submissions took more than 1/30 second.

| Death Star Attack test | Timed flight | Mean fps | Low fps | At least 30 fps | Audio gaps | Game clock | Over 1/30 s | 99th percentile |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Reference with per-frame timing | 115 s | 32.14 | 23.4 | 19 of 23 | 1 | 97.51% over 90 s | 753 of 5,054 | 85.1 ms |
| Revised command parser | 115 s | 31.49 | 27.7 | 16 of 23 | 0 | 97.73% over 120 s | 1,053 of 4,984 | 89.6 ms |
| Skip empty overlays | 95 s | 31.87 | 29.1 | 15 of 19 | 0 | 100.80% over 60 s | 891 of 4,195 | 58.7 ms |
| Revised parser and skip empty overlays | 95 s | 32.07 | 29.1 | 17 of 19 | 1 | 99.29% over 70 s | 734 of 4,004 | 77.9 ms |
| Repeat with empty overlays skipped | 125 s | 31.80 | 26.0 | 20 of 25 | 2 | 98.04% over 90 s | 989 of 5,078 | 75.9 ms |
| Draw eligible overlays in the main pass | 80 s | 32.07 | 28.7 | 14 of 16 | 1 | 100.21% over 70 s | 703 of 3,973 | 79.5 ms |
| Update only changed rows in two textures | 115 s | 31.27 | 27.3 | 14 of 23 | 0 | 98.76% over 100 s | 1,367 of 4,856 | 64.2 ms |

The first five measurements use complete five-second stretches of
controlled flight. The clock column uses the available timing samples.
For the last two columns we record the time after each successful
buffer swap. We use consecutive swaps within the same stretch of
player control, including partial stretches, and exclude gaps across
cutscenes. This measures application timing. The screen can refresh
on a different schedule. Flight paths vary between runs.

#### Earlier flight tests

Delaying framebuffer detachment averaged 30.07 fps for 105 seconds.
Only nine of 21 intervals reached 30 fps, and the game clock advanced
at 96.3% of real time. The next flight issued 3,879 draws per frame
against 3,704 in that run and averaged 29.35 fps. Neither flight had
an audio gap during controlled play.

**What happened when texture tracking returned?** The same executable
averaged 29.35 fps with full texture checks and **31.76 fps** after
tracking returned. The game clock went from 94.0% to 99.5% of real time.
The median wait for the graphics worker fell from 4.51 to 1.37 ms per
frame. Tracking skipped 85.4% of the eligible texture bytes during
measured flight. All 19,548 sampled checks agreed with a full comparison.
The second run issued 3,817 draws per frame versus 3,879 in the first.
Seven of its 23 intervals still fell below 30 fps.

With CPU profiling on, the median graphics worker wait changed from
5.11 to 1.31 ms per frame when tracking returned.
The test launcher checks the archived validation log before it enables
tracking. A missing or changed copy keeps full checks active. The
separate player launcher already had tracking enabled.

**Did Rogue Leader hold 30 fps in Death Star Attack?** The two-minute
test with faster command decoding averaged **32.35 fps**. Its two
slowest five-second intervals averaged 29.6 and 29.8 fps. The other
22 reached at least 30 fps. No audio gaps were logged during controlled
flight. The simulation clock ran at 99.7% of real time during the
100 seconds with timing data. The build kept the same resolution and
detail settings. All 19,680 sampled texture checks passed.

The preceding test issued 3,754 draw calls per frame on average, compared
with 3,748 draw calls in this one. The two routes are close in draw
count, but each uses a separate flight. Neither held 30 fps throughout.

Combining faster command decoding with cached vertex layouts averaged
**33.55 fps over 115 seconds**. One of the 23 five-second intervals fell
below 30 fps. The game clock advanced 91.67 seconds during the 90.17
seconds with complete timing samples. That is 1.7% fast. The two-minute
run remains the reference while we check the clock and repeatability.

**Do the RG CubeXX controls work in Rogue Leader?** The development
build used for the two-minute run registered both tested face buttons
and the analog stick. Holding FN and pressing Start returned to the
handheld menu and restored the previous CPU settings. This was an
automated input check during startup. The flight measurements above
come from separate first-mission tests.

**Does Rogue Leader stay above 30 fps in flight?** The two-minute
reference reached 30 fps in 22 of 24 intervals and ran at 99.7% of
real time. Limiting the game clock adjustment kept the clock close
to real time in the faster sections but lost time during dips. Over
100 seconds of complete timing samples it advanced at 97.5% speed.
The slowest five seconds of that flight averaged 26.9 fps. The
two-minute build remains the reference for controls and timing.

**Correction on the repeat flights.** We archived an earlier validation
log to the PC to save space on the handheld. The test launcher still
looked for it on the device. Without that evidence, it checked texture
contents in full. This affected the repeats of both the 32.45 and
32.83 fps builds, along with the later tests through the 29.35 fps
texture and visibility run. The original flights used memory tracking
to skip checks for unchanged textures. Both the tracking setting and
the scene workload varied, so these pairs cannot isolate the cost of
texture checking.

The same executable averaged 32.45 and 29.35 fps in two controlled
flights. The second flight averaged about 3,801 draws per frame versus
3,727 in the first. Median wait for the GX graphics worker rose from
1.58 to 5.63 ms per frame. Both runs reported the same processor and
GPU clock rates. The faster run had one audio gap and the repeat had
none during the measured flight. The two runs illustrate why a single
average above 30 fps cannot establish a steady 30 fps.

The 32.83 fps build averaged **28.87 fps** over 140 seconds on a repeat.
That flight averaged 3,901 draws per frame, up from 3,584. The median wait
for the GX worker increased from 1.79 to 5.62 ms per frame. Both flights
used the same processor and GPU clock rates and recorded one audio gap.
The controlled portions differed in length and scene complexity.

Reusing upload buffers lowered the measured time spent on texture
transfers from 2.74 to 1.54 ms per frame across two builds. The second
flight still averaged 28.77 fps. Grouping graphics queue notifications
averaged 29.58 fps with no audio gaps, but game time advanced at 94.2%
of real time. The current builds still dip below 30 fps.

The 100 ms queue gave five-millisecond audio blocks four more chances
to catch up at normal speed. It can add latency. In the 31.56 fps run,
seven of 22 windows fell below 30 fps. The controller check confirmed
input during the intro and a clean return to the handheld menu.
The projection test reported zero differences in 48,119 checks. Its
one audio gap and six slower windows warrant another flight test.
The next run had no gaps in complete flight windows. Gaps still occurred
during loading and around transitions between flight and cutscenes.

The sparse projection run maintained the game clock over a 70.13 s sample.
In that run the slowest five seconds averaged
24.3 fps. The game issued 5,540 draws per frame during that interval,
up from 3,643 in the preceding one. The audio gap occurred earlier
during a 32.4 fps interval. A test reusing upload buffers had a higher
minimum over 125 s, with five intervals under 30 fps. The game clock
sample covered 100.17 s. Flight paths and loads vary between runs.

With the 80 ms queue and the reset change, three of 23 windows fell below
30 fps. The slowest averaged 4,947 game draw calls per frame. Across the
whole run, including menus, the last counter showed 9,726 of 9,728 resets
skipped. Flight conditions varied. The game clock figure covers 80.12
seconds with timing data, including small variations at window boundaries.

In the separate mapped upload test, texture image calls took 1.33 ms per
frame across 416 sampled frames. The earlier timed flight measured 2.62 ms
across 472 frames. The mapped run uploaded about 6% fewer pixels per frame.
Routes, profiling and command queues varied. Repeat tests are needed to
measure the change in whole-game performance.

The GX command test maintained the original test's picture settings and
finished with 45,047 sampled visibility checks in agreement. Seven of its
18 windows fell short of 30 fps. In the framebuffer timing run, the
23.8 fps window averaged 6,168 game draw calls per frame before grouping.
Flights vary in scene complexity and time under control. The mean alone
does not establish a 30 fps minimum.

### Halo 2

The [Halo 2 project](https://github.com/kirklandsig/halo-2-anbernic-h700) now
publishes [benchmark data and the test method](https://kirklandsig.github.io/halo-2-anbernic-h700/).
The opening campaign is playable in testing. From the same Cairo Station
save, r1635 averaged **24.07 fps** in the first fight. Preparing 66 materials
at launch gave 26.67 fps with one transform worker and 26.58 fps with
two. The scene workload varied. Combat still drops below 30 fps.

With 66 materials prepared, reusing graphics settings across command
lists on r1636 averaged **27.36 fps**. Four of twelve intervals reached
30 fps. Compiling 24 frequently used game files to Thumb-2 averaged
**27.38 fps** in a separate run that drew fewer triangles. The difference
is too small to pick a winner.

Game code from r1637 with the handheld renderer averaged **27.13 fps**
in the same test. The slowest interval averaged 17.29 fps. The simulation
clock ran at 99.03% of real time. With the visibility log off,
r1639 averaged **27.13 fps** and its slowest interval averaged 19.28 fps.
The same Cairo Station fight with visibility logging on averaged 26.35 fps on r1640 and 25.72 fps on r1641. See the [Cairo Station measurements](https://github.com/kirklandsig/halo-2-anbernic-h700/blob/main/BENCHMARKS.md).

Two Cairo Station runs with the optimized mixer and music decoder averaged
**34.01 and 33.18 fps** at 480×360. The first firefight averaged **26.76
and 25.22 fps**. These runs cover about 186 seconds of scripted control
each, stopping before the pause and save. The test includes shader compilation.
See [the mixer comparison](halo2/#restoring-the-optimized-mixer-on-a8b2ef73)
for scene complexity and simulation speed.

A third configuration averaged **32.53 fps** in scripted control and
**22.15 fps** during the fight. It submitted more triangles. Those runs
vary enough that we're testing checkpoint reloads to compare the same
encounter. The first attempt returned to the menu with a profile error.
It contributes no gameplay samples.

In a later run the whole control window averaged **34.72 fps**. The
fight averaged **26.59 fps** and four of 12 intervals reached 30 fps.
The ARM build now creates and reopens a named profile using the handheld
controller mapping. The game saved a new checkpoint on Cairo Station. A fresh launch loaded
that save and returned to gameplay. Repeated runs resumed the same tick
and position on Normal. See the [checkpoint comparisons](halo2/README.md#checkpoint-comparisons)
for combat timing, including shader compilation.

## 2026-12-22

### Current CubeXX measurements

Death Star Attack averaged **30.69 to 30.88 fps** over three more flights
of 120 to 125 seconds. The game clock advanced at about 97% of real time.
The slowest five-second stretch averaged **23.0 fps**. Halo 2 averaged **26.31 fps** under player
control on Cairo Station, including **21.85 fps** in the first firefight.
Neither game has sustained 30 fps throughout a test.
See the [Cairo Station comparison](halo2/#cairo-station-audio-timing-test)
for the combat range and the difference in scene complexity.

### First Halo 2 campaign test

On the CubeXX the experimental 32-bit build drew the council chamber in The Heretic. After two
physics fixes, another run reached the first-person tutorial in The Armory. We used scripted
input and a temporary profile with audio disabled. The [display helper and tests](halo2/#optional-cubexx-display)
are available for developers.

The software renderer finished 45 frames in 64.9 seconds in The Armory (0.69 fps).
The drawing thread spent 49.0 seconds of that sample on rasterization.
The prototype is too slow for play.

A later OpenGL ES test measured 7.5–7.6 fps facing the calibration station in The Armory.
The two builds used different profiling settings. Scripted stick input moved the view, and all
1,536 runtime comparisons of the optimized vertex code matched the original results.
Audio was off. We have yet to test combat.

At 640×480, direct display output and deferred visibility checks brought the average to
9.87 fps. Two GPU passes took roughly 41 and 33 ms. Using the GPU's depth test instead
of writing depth in the fragment shader brought those passes down to about 13 and 12 ms.
That run averaged 12.24 fps. We still need to check depth precision in other scenes.

With hardware clipping the same view averaged 13.26 fps. A follow-up using indexed
geometry averaged 13.85 fps over 60.6 seconds. Both tests used scripted input and disabled
audio. Reducing temporary work in the vertex programs brought the same view to
14.29 fps over 65.4 seconds. Including smaller draws in the threaded vertex path
raised it to 14.78 fps over 65.2 seconds. The game also reached 30 fps when scripted stick input
pointed the camera at the floor. That view submitted about 14,000 triangles per frame
compared with 44,000 facing the station. We track the full station view here.

We then queued the 64×64 surface conversions and limited texture lock waits to known
memory ranges. With stereo output active, the station view averaged 16.53 fps over
40.3 seconds. Grouping adjacent draws with matching rendering state cut graphics
submission time from about 33 ms to 27 ms. That run averaged 16.45 fps over 65.4
seconds. The comparison captures at 100 seconds were identical. Neither run tested combat.

With fewer wakeups on the graphics queue the station averaged 17.06 fps for 65.4
seconds. The following 130.7 seconds averaged 17.48 fps and included scripted movement,
time standing still and shader compilation. These tests stayed in The Armory.

The station benchmark reached 19.35 fps over 65.4 seconds at 640×480 with stereo
output. The game queues packed vertex data, a worker decodes and transforms it,
and the graphics thread submits the draws in order. The [Halo 2 notes](halo2/README.md)
include the comparisons with a simpler approach and a vertex cache trial.

A follow-up with a persistently mapped buffer averaged 18.45 fps over 60.3
seconds. In a longer run with the faster build the scripted controls stalled at
calibration. Later runs reached Cairo Station as described below.

Copying only the constants a shader can use gave 19.42 fps over 90.3 seconds.
A follow-up that also reduced queue locking averaged 19.49 fps over 105.4 seconds.
Both tests used the full calibration view with stereo output enabled. The small
difference between these samples needs repeat testing.

A change to how the graphics thread writes vertex data brought the station
average to 20.00 fps over 85.4 seconds. All 75,814 sampled vertices matched
the reference. A separate test with an indexed material lookup averaged
19.63 fps over 85.5 seconds. Both used 640×480 and stereo sound.

The full campaign test on the handheld now reads the prompts for the four
look directions and moves the test controller until the game acknowledges
each one. The game recorded all four normal responses. The player then
walked off the calibration platform. The next milestone is a repeatable
route to a combat encounter. The 30 fps goal remains open.

The controller has since completed shield calibration, ridden the lift
and taken the tram to Cairo Station. The trip averaged **21.76 fps**
over 135.6 seconds, including shader compilation. The first run crashed in the
next level's opening. The patched build reached the first firefight in
Cairo Station and ran through the remainder of the test.

In that run the first 226.4 seconds of full timing windows under player
control in Cairo averaged **21.11 fps**. The opening walk and waits averaged
26.65 fps, but the first 70.6 seconds sampled during the firefight averaged
14.79 fps. See the [test conditions](halo2/README.md#first-cairo-station-encounter).
A second run averaged **24.22 fps** overall and **18.46 fps** in the
firefight. With the revised stereo mixer the next run averaged **25.16 fps**
overall and **19.59 fps** in the firefight. The next graphics build
averaged **23.76 fps** over 231.3 seconds, including **17.60 fps**
during the firefight. Its gains in the [fixed Armory view](halo2/README.md#framebuffer-reuse-and-the-cairo-repeat)
didn't carry over to this run. Enemy positions and visible geometry
varied between runs. Sustained 30 fps in action is still the
first milestone for Halo 2 and Rogue Squadron II. The goal is 60 fps.

### Rogue Squadron II flight test

In Death Star Attack we counted full five-second intervals with player control, excluding
cutscenes. The first build averaged 6.33 fps over 150 seconds. We then tested tighter
visibility checks and grouped consecutive draws while retaining their original order.

| Change | Seconds in flight | Mean fps | Five-second range | Audio gaps |
| --- | ---: | ---: | ---: | ---: |
| Visibility checks | 135 | 7.14 | 3.6–10.1 | 423 |
| Groups of up to four | 135 | 10.89 | 6.2–13.8 | 112 |
| Groups of up to eight | 125 | 11.21 | 6.5–14.2 | 69 |
| Additional triangle lists and larger uniform blocks | 125 | 12.21 | 8.1–14.9 | 23 |
| Warm cache and additional blending states | 130 | 13.15 | 8.5–15.9 | 24 |
| Grouped line and point instances | 120 | 15.37 | 8.9–18.0 | 14 |
| Larger groups for small uniform blocks | 110 | 15.44 | 8.7–18.5 | 22 |
| Skip unused vertex and attribute buffer uploads | 135 | 15.83 | 11.6–18.9 | 17 |
| Pack grouped shader parameters once | 140 | 15.75 | 11.3–19.5 | 12 |
| Compact line and point transforms | 105 | 15.69 | 10.0–19.7 | 19 |
| Group across gaps between projected objects | 135 | 16.16 | 12.3–19.5 | 20 |

The last trial allowed a draw to move ahead of another when their projected
bounds had a clear gap. We saw few such moves in many frames. In a separate
trial with a new light layout and a cold cache, we saw long stalls as scenes changed.
That build averaged 10.62 fps including the stalls over 159 seconds of control,
with 81 audio gaps. Several measurement intervals lasted longer than five seconds.

Collision and respawn timing varied, so each run covered a different mix of views.
The last column counts the gaps reported by the audio system during the same intervals.

Both prototypes are still below our first goal of 30 rendered frames per second in gameplay.
The longer-term target is 60 fps.

We also tested the compact line and point build with each internal render
dimension at 75%. At the same display size we measured 17.33 fps in 125 seconds
of flight, ranging from 13.6 to 21.2 with 12 audio gaps. The gain was too small
to justify changing the default. A separate full-size trial with larger groups
and a cold shader cache averaged 12.83 fps over 137 seconds with 70 audio gaps.
The game advances slowly at these frame rates. In a 10-second stretch at
roughly 16.6 fps it advanced about 5.5 seconds.

Two more runs at full internal resolution averaged 14.95 fps over 120 seconds
and 14.94 fps over 150 seconds of player control. The latter reused the shader
cache and recorded 46 audio gaps. During 120.33 seconds of complete timing
intervals the simulation advanced 57.97 seconds. We observed lower CPU and
GPU clocks near 70 °C. An experiment with immediate OpenGL execution failed
at startup with EGL_BAD_ACCESS. Subsequent builds use deferred execution.

Reading several vertex components together at full resolution measured
16.38 fps over 115 seconds of controlled flight. A second run used a warm
shader cache and let the graphics worker sleep during longer waits.
It averaged 16.48 fps over 140 seconds of control, with five-second samples
from 10.8 to 20.8 fps and 35 audio gaps. The flight path varies between runs.
Over 110.33 seconds of complete timing intervals the game advanced 58.65
seconds. Graphics submission took a median 40.4 ms. The first target of
30 fps allows 33.3 ms for a whole frame.

The next full-resolution tests used the same scripted mission. Only
five-second windows fully inside player control count toward these averages.

| Change under test | Controlled seconds | Mean fps | Five-second range | Audio gaps |
| --- | ---: | ---: | ---: | ---: |
| Reuse identical vertex data within a draw | 135 | 16.79 | 10.8–20.4 | 22 |
| Also widen selected mesh indices | 125 | 15.74 | 9.2–19.6 | 25 |
| Also cache default controller bindings | 115 | 15.28 | 10.8–19.9 | 27 |

The first run advanced the simulation by 66.80 seconds in 120.36 seconds
of complete timing intervals. Median graphics submission took 39.7 ms.
The route and time spent near the surface varied between flights. The
last two runs give no evidence of a speedup.

Two follow-up flights measured the impact of pixel load and the way the
vertex shader looks up objects in a group. The 65% test used the previous
binary and scaled each internal dimension. The new lookup used full size.

| Trial | Controlled seconds | Mean fps | Five-second range | Audio gaps | Game time / wall time |
| --- | ---: | ---: | ---: | ---: | ---: |
| 65% resolution | 125 | 18.14 | 15.2–21.8 | 3 | 59.66 / 100.27 s |
| Full size with object lookup table | 90 | 16.82 | 13.9–19.1 | 7 | 44.47 / 80.24 s |
| Earlier terrain detail transition | 95 | 16.82 | 11.0–21.8 | 24 | 48.05 / 90.32 s |
| Full size with vector reads of 16-bit attributes | 100 | 17.09 | 14.0–20.2 | 3 | 44.97 / 80.11 s |

The time ratio uses only complete simulation timing intervals. With the
vector reads, the game clock advanced at 56.1% of real time. Graphics
submission alone took a median 39.4 ms, above the 33.3 ms budget for a
whole frame at 30 fps. The 65% resolution and earlier terrain detail
transition remain diagnostic settings.

Two full-size tests shared material data across draws. The first averaged
14.17 fps over 123 seconds of control. A second run reused shader
descriptions and changed the audio command code. It averaged 16.34 fps
over 105 seconds with 26 audio gaps. The driver still compiled shaders.
Median submission took 41.1 ms, and the simulation ran at 55.3% of
real time. The earlier vector read test averaged 17.09 fps.

Two runs of the same executable tested the driver's compiled shader cache.
The first reached the menu in 68.5 seconds and the repeat in 10.4.
In the last cache report the repeat loaded 306 programs and compiled
three. The cache reported zero skipped draws in both runs.

| Mission 1 at full size | Seconds in control | Mean fps | Five-second range | Audio gaps | Simulation speed |
| --- | ---: | ---: | ---: | ---: | ---: |
| First run | 115 | 15.58 | 10.7–19.8 | 39 | 51.2% |
| Cached repeat | 165 | 17.05 | 13.0–21.6 | 33 | 55.8% |

Median submission time fell from 41.1 to 39.0 ms. The repeat reached
flight sooner, so the two runs cover different stretches of the mission.
Timing windows exclude the menu, opening crawl and respawns. Simulation
speed compares game time with wall time over complete ten-second samples.
The cache helped startup. Flight still runs too slowly for regular play.

Further tests kept the full internal resolution. In the first row we
changed the audio delay loop. The second also tested texture reuse and
clipping. In the third we assigned the four busiest threads to separate
cores for the duration of that run. The final test used the delay loop
and a different way to upload vertex data.

| Mission 1 | Seconds in control | Mean fps | Five-second range | Audio gaps | Simulation speed |
| --- | ---: | ---: | ---: | ---: | ---: |
| Audio delay loop | 170 | 16.66 | 10.7–22.0 | 42 | 54.0% |
| Texture reuse and clipping | 156 | 15.20 | 11.8–18.0 | 9 | 48.3% |
| Same settings with thread placement | 160 | 15.22 | 12.0–17.4 | 6 | 47.8% |
| Vertex data in texture buffers | 110 | 16.96 | 13.2–21.3 | 22 | 55.3% |

The two runs with fewer audio gaps also advanced game time more slowly.
Thread placement made little difference to frame rate. These are private
tests and leave the installed settings unchanged.

#### Terrain and scene detail on the RG CubeXX

In Death Star Attack an earlier test averaged **24.23 fps**
over 120 seconds. It ran the game clock at 75% of real time. This still
falls short of the first target of 30 fps. The 60 fps target is further away.

| Test | Seconds in control | Mean fps | Five-second range | Audio gaps | Simulation speed |
| --- | ---: | ---: | ---: | ---: | ---: |
| Group some pairs of texture sets, warm cache | 175 | 14.68 | 8.3–20.0 | 86 | 48.3% |
| Skip repeated internal uniform writes | 125 | 15.65 | 10.7–19.4 | 41 | 50.5% |
| Also reduce resolution and scene detail | 120 | 24.23 | 21.2–28.8 | 0 | 75.0% |

The last test used 75% of each internal dimension, switched to simpler
terrain at half the usual distance and omitted eligible geometry under
eight pixels. The image looked softer. The settings changed together,
so this comparison cannot tell us what each change contributed.
Median submission time fell from 40.3 ms to 24.1 ms. We left the installed
settings unchanged.

We checked each of the three rows against captures showing the radar and
ship indicators in the same periods of control. Counting only complete
windows starting six seconds after the last logged event at the first
such capture in each period gave 23.75 fps over 55 seconds for the last
test. The full result above uses the same control flag as earlier runs.
Respawn scenes are excluded. Different passes through the mission can
include different scenery and effects.

#### Follow-up flight tests

We used the same control flag and checked a capture with the flight
instruments visible in each period. We excluded respawns and cutscenes.

| Test | Seconds in control | Mean fps | Five-second range | Audio gaps | Simulation speed |
| --- | ---: | ---: | ---: | ---: | ---: |
| Full resolution with repeated texture settings filtered out | 120 | 17.12 | 14.1–20.1 | 25 | 55.9% |
| Reduced resolution and earlier terrain transition | 140 | 25.47 | 18.2–31.3 | 1 | 80.6% |
| Same view settings with revised audio processing | 145 | 25.92 | 21.9–30.7 | 1 | 81.7% |
| Also remove more peripheral detail | 160 | 25.30 | 20.0–30.2 | 3 | 79.8% |

The reduced settings used 65% of each internal dimension and changed
terrain detail at 30% of the original distance. The picture was softer
and the transition on the ground was visible. With the revised audio processing, the
game clock advanced 90.01 seconds in 110.20 seconds of matched intervals.
Brief readings over 30 fps did not translate to full-speed play.
Removing more peripheral detail gave no measurable advantage in this run.
All four tests used private builds and left installed settings unchanged.

#### Texture reuse in flight

The test build tracks writes to texture memory. When the game changes
tracked memory, the renderer resumes checking the texture contents.
The first run rechecked all 168,229 matches. Later runs tracked textures
from the start of flight and sampled the matches. All sampled checks agreed.

| Death Star Attack test | Seconds in control | Mean fps | Five-second range | Audio gaps | Simulation speed |
| --- | ---: | ---: | ---: | ---: | ---: |
| Recheck every match | 75 | 25.78 | 22.5–32.4 | 0 | 80.8% |
| Start tracking in flight | 115 | 26.78 | 18.7–34.6 | 14 | 84.3% |
| Reuse compiled shaders and send smaller groups of draws | 140 | 27.26 | 22.5–33.0 | 0 | 86.9% |
| Reduce resolution and change terrain detail earlier | 125 | 27.56 | 23.9–36.3 | 0 | 88.4% |

We counted complete five-second intervals with player control. The first
three runs used 65% internal dimensions and 30% terrain distance. The last
used 55% and 25% with the original draw group size. Restricting the last two
runs to control periods with a matching flight instrument capture gave
27.59 and 27.20 fps over 120 seconds each. The softer picture brought no
clear advantage. The game clock advanced 79.74 seconds in 90.20 seconds
of matched intervals in the last run.

#### Flight with ARM vector instructions

The first change evaluates the three coordinates of a position together.
The second tests four positions at a time to decide whether the whole draw
can be skipped. In the two latest flights, all 42,999 and 45,047 sampled
decisions agreed with the original visibility test.

| Projection method | Internal dimensions | Seconds in control | Mean fps | Five-second range | Audio gaps | Simulation speed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| One position | 65% | 75 | 27.76 | 24.6–33.8 | 1 | 89.5% |
| One position | 55% | 125 | 28.46 | 24.1–37.0 | 0 | 91.1% |
| Four positions | 65% | 105 | 29.05 | 25.7–34.3 | 3 | 93.4% |
| Four positions | 55% | 105 | 29.42 | 24.4–34.4 | 1 | 93.6% |

The 65% tests used 30% terrain distance and the 55% tests used 25%.
The first test sent draws in groups of 16 and the others used eight.
Flight paths varied. The second pair still had intervals below 26 fps.
The simulation percentages use complete ten-second intervals during
player control. In the last run, 65.61 seconds of game time elapsed
over 70.09 seconds of real time.

#### Flight timing and audio

The game clock and display rate can differ. The frame rates below cover
complete five-second windows with flight controls active. Clock percentages
use complete ten-second game timing samples inside those windows. Audio
gaps are counts from the game's log.

| Death Star Attack test | Flight seconds | Mean fps | Range | Clock speed | Audio gaps |
| --- | ---: | ---: | ---: | ---: | ---: |
| Thread placement, 55% | 130 | 29.27 | 22.7–35.4 | 93.6% | 3 |
| Faster reverb path, 65% | 125 | 28.24 | 24.1–33.4 | 92.4% | 4 |
| Faster reverb path, 55% | 115 | 30.26 | 26.3–35.3 | 96.4% | 3 |
| Faster reverb and thread placement, 65% | 105 | 29.95 | 26.5–34.3 | 93.6% | 6 |

Resolution percentages apply to both axes. The 55% tests used a 25%
terrain distance setting and the 65% tests used 30%. Both used an
eight-pixel threshold for small details. The flight paths diverged,
so the table cannot isolate the effect of any one change.

In the fastest flight, 2,695 updates advanced the game by 86.86 seconds
in 90.15 real seconds. All 52,215 sampled visibility decisions and
22,906 texture checks agreed with the reference calculations.

#### Controlled flight with a longer audio buffer

All three flights below used the same thread placement and detail
threshold as the preceding 65% run. The two smaller renders used 25%
terrain distance and the larger one used 30%.

| Internal scale per axis | Audio target | Mean fps | Five-second range | Windows at or above 30 fps | Clock speed | Audio gaps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 55% | 50 ms | 30.88 | 25.6–36.8 | 15 of 24 | 97.0% | 10 |
| 65% | 50 ms | 30.69 | 26.9–34.1 | 16 of 24 | 96.8% | 10 |
| 55% | 80 ms | 30.85 | 23.0–37.6 | 16 of 25 | 96.9% | 2 |

The last flight also separated the command queue counters in memory.
Its audio log showed no dropped or skipped blocks. More queued audio can
add latency. The routes differed, so these results alone cannot say how
much each change helped. The next goal is to keep the slow sections
above 30 fps while the game clock keeps up.

### Galaxy lighting

The Observatory restores parts of its scenery as the story advances. In a separate test build we
changed only the scenery check to show the first restored state. The dark platforms lit up with
the worker enabled. The scene averaged 49.9 displayed pictures per second over 18 seconds.
This checks rendering of the restored scene. We still need a naturally progressed save to test
the transition. The regular build and saves are unchanged.

## 2026-12-21

### What you can play

The [stable packages](https://github.com/kirklandsig/h700-ports/releases/tag/v0.1.1) cover Brawl and New Super Mario Bros. Wii. See [Mario Kart 7](mk7/), [Super Mario 3D Land](3dland/) and [Super Mario Galaxy](galaxy/) for the other playable ports. All require your own game files.

### Wii packages in v0.1.1

Both packages use translator 1065 with the reviewed Starlet renderer. The programs in v0.1.1 match the downloads tested on the handheld in v0.1.1-rc.1. Both read their disc, created a translation cache, reused it on a second run, drew the startup screen and exited normally under QEMU with software graphics.

New Super Mario Bros. Wii adds experimental sideways tilt. Use the right stick or hold Select and press left or right on the D-pad. The controller tests covered neutral, both directions and return to level. We still need to check the direction on a moving platform.

### On-screen checks on the RG CubeXX

These checks used the stock CPU limit and separate saves. These are short gameplay samples. We have
yet to test a full campaign, a whole cup or four human players.

| Game | What we checked | What we measured |
| --- | --- | --- |
| [Brawl](brawl/) | Mario and three CPU fighters on Halberd with Kirby, Fox and Samus. | The release build averaged 28.9 and 29.2 displayed pictures per second in two 18-second samples. The lowest three-second sample was 22.0. |
| [New Super Mario Bros. Wii](nsmbw/) | World 1-1 with running, jumps and 12 coins collected. | The release build averaged 59.6 displayed pictures per second in both 18-second samples. |
| [Mario Kart 7](mk7/) | Eight karts, steering, pause and resume on Pocket Native 0.6.6 with the cap set to 60. | The top screen showed 2,089 pictures in 35 seconds of racing, about 59.7 per second. Game speed ranged from 98% to 100%. |
| [Galaxy](galaxy/) | Comet Observatory with zero stars. The platforms looked equally dark with the worker enabled and disabled. | The separate run with the worker disabled averaged 51.6 pictures per second over 18 seconds. The run with it enabled averaged 50.0. |

The older Brawl build on the same handheld averaged 24.8 and 27.9 pictures per second on Halberd with the same roster. An earlier development build averaged 29.3 and 31.4. The fighters took different actions each time. The CPU comparison below used separate runs with the display disabled.

### Changes proposed for Starlet

We sent two patches upstream. [Starlet #1](https://github.com/Producdevity/starlet/pull/1) keeps the current framebuffer bound during eligible draws. [Starlet #2](https://github.com/Producdevity/starlet/pull/2) skips redundant texture unit selections. Both leave the CPU governor and graphics settings alone.

We tested each patch separately with five four-frame Galaxy captures on the CubeXX and on a PC with software rendering. All 20 pictures matched the corresponding unmodified build byte for byte on each driver. Framebuffer switches fell from 142 to 137 with the first change. Calls to glActiveTexture fell from 803 to 472 with the second. These counts describe the captures. We have no gameplay speed measurement for either patch alone.

### Halo CE

[Halo CE v2026.12.21.1](https://github.com/kirklandsig/halo-ce-anbernic-rg35xx/releases/tag/v2026.12.21.1) includes [PR #10](https://github.com/kirklandsig/halo-ce-anbernic-rg35xx/pull/10) for gamepad settings. The Knulli release averaged 51.4 fps over the last 30 seconds of a warm-cache campaign run on the CubeXX. All 1,720 host tests passed. We checked upgrades of the Knulli, PortMaster and Batocera PC packages with existing settings and saves.

The preceding build passed four two-player checks against the November release, joined a local version 44 dedicated server and voted. One of six games with OpenCE 46 stalled before play. A control run between two copies of OpenCE 46 also stalled.

### Early ports

An experimental ARM64 build of [Red Two](https://github.com/gminustwo/red_two)
reached the Rogue Squadron II profile screen, the X-wing hangar and flight in Death
Star Attack. The HUD and laser fire were visible. Two 30-second flight samples averaged
5.0 fps with inline rendering and 6.7 fps with threaded rendering. The second run used
a warmer shader cache and different input timing. Both had audio gaps. A test at 60% internal width and height averaged 4.1 to 5.3 fps in three flight samples. The full-size comparison reached 5.8 fps. The action differed between runs. We kept the original resolution. Flight is too slow for regular play.

The [Halo 2 controller tools](halo2/) cover the built-in CubeXX pad on Knulli. All 16 buttons
and eight stick directions reached the game's controller update, compiled for the H700.
All 1,828 game source files compiled for ARM. A separate 32-bit build links with 66 platform files and the ARM helpers. It uses the handheld kernel's support for 32-bit applications. The [math and timer tests](halo2/#arm-math-and-timer-tests) ran under Cortex-A53 emulation.

The 32-bit executable reached the Halo 2 title screen and profile keyboard on the CubeXX. We verified both screens by reading the displayed framebuffer. Scripted input also reached Campaign Options. The software renderer drew fewer than one frame per second in the animated menus. See the December 22 update above for the campaign test.

### Testing the square screen

The [3D Land patch and controls](3dland/square/) are available for developers using Pocket Native 0.6.6. On the CubeXX the camera shows more of the course vertically. Select brings up the touch panel on the map and uses the stored item during a course. The standard installer still builds the two-screen version.

The patch passed 280 tests across the core, graphics and frontend crates with three ignored. A clean ARM64 build reached World 1-1 through the usual menus. In the final 40 seconds it reported 100% game speed and drew 1,194 top-screen pictures, about 30 per second. The frontend itself updates about 60 times per second.

### Measurements on the RG CubeXX

**Super Mario Galaxy** now shares drawing and animation work with a helper thread. On the RG CubeXX
at stock speed, the new build of [Producdevity's port](https://github.com/Producdevity/galaxy-linux-arm-port)
gave the following results. Each figure is the average number of pictures shown per second in a sampled
part of the level. The game continues to run 60 simulation steps per second.

| Location | Before the split | Earlier test | Current test | Lowest sample in the current test |
| --- | ---: | ---: | ---: | ---: |
| Honey Hive | 41.9 | 48.3 | 48.4 | 47.6 |
| Comet Observatory | 47.8 | 51.0 | 50.0 | 49.3 |

The three columns come from separate runs. The change helps most in Honey Hive. We still want 60 in both
places. The dark Observatory also appears with the worker disabled at zero stars. The game
changes the platform lighting as domes open. We still need to check a later save with lit domes.

The game state and audio matched the reference for 6,200 steps in each of nine PC runs across Honey Hive,
the Observatory and Freezeflame. Both standard runs of each level also matched the reference pictures.
Under ThreadSanitizer some pictures differed in Honey Hive and the Observatory. The tool reported the
same five known thread conflicts and no new ones. Set `GALAXY_SPLIT=0` before launching to disable the
helper thread for comparisons.

**Super Mario 3D Land** reached full speed in a side-by-side test of the square view on
[whovian64's Pocket Native](https://github.com/whovian64/pocket-native). The camera and touch-screen
layout follow [gminustwo's 3DNewLand](https://github.com/gminustwo/3DNewLand). We checked the title,
map, pause screen and World 1-1 on the CubeXX. The title now shows one logo. Across comparable 35-second
sections, the square build drew 1,047 top-screen pictures and the installed build drew 1,044. Both showed
100% game speed. Both also reported the same 8 MiB buffer mapping warning and switched to regular GL
writes. The square view is still a test build. The installer here uses the original two-screen kit.

**Super Smash Bros. Brawl** now uses an updated version of Producdevity's gekko-recomp
translator. The game thread used **5.8% fewer CPU cycles** for a comparable mix of simulation and
drawing work across two four-fighter matches on the CubeXX. The matches ran in real time with
screen rendering disabled. The visible Halberd test above used the updated translator.

We switched between translator versions during each match. The two matches gave reductions of
6.2% and 5.7% across 73 complete rounds of 64 pictures. We checked the roster before counting
a match and excluded runs with only three fighters. In a separate fixed-clock comparison, all
4,555 steps, 3,500 pictures and 6,190 actor records matched the original run.

The translator cache version changes from 1060 to 1065. Games using that cache need to translate
their code again on the first launch with the new build.

**Halo 3** has its own repository: see the [Halo 3 devlog](https://github.com/kirklandsig/halo-3-anbernic-h700/blob/main/docs/DEVLOG.md).
