# Switch Frame Tap 0.7.26-usb2-q1

An experimental update for an existing 0.7.26 installation. Windows cleanup and Switch encoding can be compared independently. For Xenoblade Chronicles 2 on Switch Lite, try **Maximum** with **Balanced** cleanup. Ultra uses less bandwidth. The update preserves High and leaves cleanup off by default.

## Try the viewer first

1. Close the previous viewer. Extract the Windows zip into its own folder, keep the DLLs beside the executable and run SwitchFrameTap.exe. Both builds use the same viewer.ini, so note your original preferences first.
2. Open Settings → Display → Compression cleanup. F8 cycles Off, Light, Balanced and Strong when keyboard input is available to the viewer. F9 changes sharpening. Use F3 to reach the full statistics panel.
3. Cleanup runs on the current frame at source resolution before FSR or NIS. It also works without upscaling. RTX VSR, a non-OpenGL renderer and custom pan/zoom/stretch can bypass it. Check the Cleanup line. The Colour pass time includes conversion and cleanup. Direct recordings keep the source H.264.

## Install the Switch update

This is a two-file update for a Switch with Switch Frame Tap already working. It uses the same Atmosphere 1.12.2 build headers as the previous 0.7.26 module. Ultra and Maximum were tried on HOS 23.5.0 with UltraNX and Atmosphere 1.12.3. See the benchmark notes for limitations.

1. Save your game, shut down fully and back up the following SD files to the PC.
   - atmosphere/contents/0100000000000C20/exefs.nsp
   - switch/switch-frame-tap/switch-frame-tap.nro
   - config/switch-frame-tap/config.ini if present
2. Extract the Switch zip to the SD root, merging its atmosphere and switch folders. Keep the existing launcher, overlay, boot flags and settings. Boot Atmosphere.
3. Open Switch Frame Tap Manager → Picture → Quality. Select Ultra and use the USB viewer connection. Restart the stream and confirm a target of 16 on the full HUD or in the report. If the old session persists, reboot. Maximum targets 14.
4. Save a report after at least two minutes of gameplay via Settings → Help → Report a problem → Save report. Look for USB quality and USB stage lines. A stage window covers 1,200 frames, around 40 seconds at 30 FPS.

### Rollback

For an immediate comparison choose High and turn cleanup Off. To restore the original build, shut down, restore the two backed-up binaries and the original config, then reboot and reopen the previous viewer. If startup fails, hold Volume Up during Atmosphere startup to skip content sysmodules before restoring the backup. No changes to USB drivers or system settings are required.

## Encoder controls

| Quality | Keyframe QP | Predicted QP |
| --- | ---: | ---: |
| Low | 28 | 30 |
| Medium | 24 | 26 |
| High | 20 | 22 |
| Ultra | 16 | 17 |
| Maximum | 14 | 14 |

Ultra and Maximum use the existing temporal motion search. Network and webcam modes use High when either experimental quality is selected. Manual qp values from 10 through 40 take precedence and keep the original +2 prediction offset. Choosing a preset in the manager clears the override.

Two consecutive 15-frame windows above 120 Mbps or with at least three previous-transfer waits of 2 ms or longer per window increase keyframe QP by two, bounded at 20. The controller restores one step after two seconds below 90 Mbps without those waits. This is a soft budget. Invalid encoder output triggers recovery at High and a fresh keyframe. The original keyframe interval, synchronization, pacing and audio scheduling remain intact.

The full HUD shows the last displayed picture QP and, on uncropped frames, the requested keyframe QP and current fallback increase. GPU fence measures time spent waiting for rendering and is part of the Switch delay. The console log reports averages, upper estimates of the 95th percentile and maxima in microseconds. Acquisition residual includes time already elapsed before capture. Encoder-to-collect includes overlap in pipelined sessions. Stages can overlap, especially when collecting a previous frame during another frame's GPU wait.

For protocol maintainers, H.264 flag bit 9 marks quality metadata and bits 10–15 carry configured picture QP. With no crop, block_h_log2 carries GPU fence microseconds in bits 0–19, target keyframe QP in 20–25 and fallback depth in 26–31. Cropped frames retain their original dimensions. The packet size, video payload and protocol version stay unchanged.

## Gameplay comparison

Keep camera location, route, time of day, clocks, output size and sharpening constant. Rotate through foliage and then stop in front of fine text. Compare High, Ultra and Maximum with cleanup Off first. Then compare Balanced on Ultra and Maximum, followed by Strong on Maximum. Use the same scene and capture viewer screenshots for the filter comparisons. The recorded bitstream alone cannot show cleanup.

Check moving grass, character outlines, smearing, fine text and the first stationary frames after turning. Prefer the least filtering that reduces visible blocks. If the same softness appears on the console, increasing bitrate cannot recover details lost by the game. Aim for zero new decode errors or packet loss and a sustained rate within 1 FPS of High. Run the preferred combination for 20 minutes, including a USB reconnect. Check fallback recovery, sound continuity and the final diagnostic report.
