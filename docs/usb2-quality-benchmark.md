# USB 2.0 quality experiment Q1 — verification

## Measurements

The original Xenoblade Chronicles 2 report from 16 December 2026 showed 29.9 FPS delivered with 0 skipped frames in a 1,200-frame window. Average console age was 34.75 ms, including 25.81 ms waiting for the GPU and 0.10 ms waiting for the previous USB transfer. High was set to I/P QP 20/22. Those measurements predate Q1.

Archived 720p Run I encoder results for a single source picture illustrate the cost of lower QP. QP 20 produced 64,906 bytes and 46.4 dB luma PSNR. QP 16 produced 88,790 bytes and 49.1 dB. This is a keyframe example from logs/m83-runI/check.txt. It cannot predict Xenoblade motion quality or QP 14 performance.

The Windows OpenGL 4.6 test ran the real shader on an RTX 5060 with generated 1280×720 input and 1.5× FSR output. Measurements cover the combined conversion and cleanup pass only, averaged over 30 samples after six warm-up frames. Timing excludes decoding, upload, upscaling and display.

| Cleanup | Colour pass | Remaining synthetic block step at native size |
| --- | ---: | ---: |
| Off | 0.010 ms | Approximately 10 RGB levels expected from limited-range conversion |
| Light | 0.049 ms | 8 |
| Balanced | 0.049 ms | 6 |
| Strong | 0.049 ms | 5 |

The step input was 8 luma levels. The test also checked a high-contrast line, a gradient, isolated noise, non-neutral I420/NV12 agreement, crop handling and returning to identical FSR and NIS output after toggling the filter off. CPU tests covered moderate and sustained congestion, recovery, frame-size limits, manual QP precedence and connection modes.

## Build and regression results

Windows viewer, manager NRO and Switch NSP built locally. The host suite ran in an isolated Windows build directory with a test-only preference path for simulated controller input. 25 of 29 checks passed. The generated header check differed only by CRLF. The Unix viewer, VAAPI and recording build checks lacked their expected native dependencies. The Windows build and MP4 checks were run separately.

The packaged Windows executable decoded 40/40 frames with legacy headers and 40/40 with quality metadata. Each fixture deliberately skipped one sequence number. The MP4 checker decoded all 10 video frames and 9 AAC frames with zero errors in each of two samples, one silent and one with a 440 Hz tone.

## Xenoblade Chronicles 2 on Switch Lite, 16 December 2026

The Ultra and Maximum trials used different gameplay sequences. The table shows one logged 1,200-frame window per preset. Peak rates use 15-frame batches. The Ultra run included filter changes. No matched visual comparison was recorded.

| Quality | Filter | FPS | Peak Mbps | Fallback | Motion detail and artifacts |
| --- | --- | --- | --- | --- | --- |
| Ultra | Mixed | 29.9 | 46 | None | No controlled rating |
| Maximum | Balanced | 29.8 | 62 | None | Tester rated the picture very good |

The full Maximum gameplay segment sent 5,119 frames in 171.874 seconds, averaging 29.7 FPS against 29.8 presented, 32 Mbps and 47.1 ms console age. Five game presentations were skipped and the encoder reported zero errors. In-place buffer pinning failed once, so the session used the copy path. The viewer reported no fallback in 185 Maximum samples. Maximum with Balanced cleanup is the preferred combination for this setup.

A 20-minute stability run, forced congestion recovery on hardware, audio continuity, reconnect and matched-scene comparisons remain unverified.

## In-place capture retry experiment

The Maximum report jumps from 469.888 to 628.808 seconds. It retains the game session's failure count but omits the failing call. ID 1 failures belong to the synthetic HOME surface. The two game slots used ID 5688 at offsets 0x10000 and 0x3e0000. Do not infer the game's driver error from HOME.

The first frame still uses a copy. Subsequent import or mapping failures now copy the current frame and skip 3, 15, then 60 opportunities for the affected slot before retrying. Four consecutive failures disable that slot until reattachment. A success resets its backoff. Pin setup now counts toward read time, previously VIC time.

For a hardware check, use Maximum with Balanced cleanup and smooth pacing off. Repeat the same camera movement at a fixed clock, visit HOME, resume, then close and relaunch the game. Check for stale frames and compare game sessions in the saved report. Look for an increasing count of in-place frames, read+flush and total console latency, and the last pin failure stage, slot, ID and error codes. A persistent failure can still require copying.
