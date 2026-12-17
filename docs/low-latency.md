# Switch Frame Tap latency trial 1

## Start with the Windows viewer

Extract SwitchFrameTap-Audio1-Windows-x64.zip to a new folder. Run SwitchFrameTap.exe with its DLLs beside it. Keep the current Switch installation. Open Settings → Sound → Audio buffering. Selection applies immediately and briefly re-primes playback. The app saves audio_buffer in viewer.ini. To undo, select Legacy or close the viewer and start the previous executable.

| Mode | INI | Initial target | Target range |
| --- | --- | --- | --- |
| Low latency | 0 | 30 ms | 20–60 ms |
| Balanced (default) | 1 | 50 ms | 40–100 ms |
| Stable | 2 | 80 ms | 60–180 ms |
| Legacy | 3 | 40 ms | 40–160 ms |

Low latency can crackle on irregular links. Stable gives delayed packets more time. The first three modes estimate packet timing over two seconds, increase the target on underruns and reduce it after five stable seconds, then every two seconds. Excess audio drains by shortening playback packets up to 1% with stereo interpolation. Pitch can rise slightly during correction. Legacy keeps the original slow buffer adjustment without speed correction. All modes reset on reconnect, sequence restart, a gap of at least 500 ms or mute changes. Playback changes leave recording samples untouched.

F3 shows queued audio, target, jitter (mean absolute difference between packet interval and PCM duration), requested correction, underruns, resets and recoveries. Queue readings can exceed the target by a packet or more. They exclude driver and speaker delay. Use Settings → Help → Report a problem while connected to save the timings.

## Optional Switch update

For the existing live-switching build, back up atmosphere/contents/0100000000000C20/exefs.nsp, fully power down, and extract SwitchFrameTap-Capture1-Switch.zip at the SD root. It replaces only that module. Power on again. Restore the backup with the console off to roll back. No manager or overlay update is needed.

The legacy capture path can skip a copy on a fresh, consistent present with completed fences. Late screenshot requests wait for a copied frame. After leaving a game, look for 'copy attempts' in the console log. Counts include retries and startup. A game already using in-place capture may see little change.

## Compare

At fixed GPU clocks, Maximum, Balanced cleanup and pacing off, run the same Xenoblade 2 camera movement for two minutes per preset. Compare the final minute with Legacy. Aim for 40–60 ms queued on Balanced and 20–40 ms on Low latency with no recurring audible gaps. Repeat with a 60 FPS game, mute/unmute, HOME, USB reconnect and USB ↔ Network switching. Repeat with the Switch update, take screenshots during motion and check for stale images, frame loss and pin failures. Compare read time against the previous 0.45 ms Xenoblade result. These are targets pending hardware tests.

## VLC on Windows

Close other camera apps. In the manager select USB – webcam (any app) and apply the connection. Wait for Windows to enumerate Switch Frame Tap Camera. Follow the [VLC DirectShow capture menu](https://docs.videolan.me/vlc-user/desktop/3.0/en/basic/recording/audio.html). Open Media → Open Capture Device (Ctrl+C), select DirectShow, choose Switch Frame Tap Camera for video, disable audio and click Play.

On USB 2.0 try NV12 at 1280×720 and 25 FPS, or 768×432 and 60 FPS. If it is missing, verify desktop camera access in Windows privacy settings, close OBS or Camera, reconnect USB and reopen VLC. Test in Windows Camera to isolate format negotiation. The H.264 webcam mode is intended for OBS. Both webcam modes are video-only. For sound, return to USB viewer or Network in Switch Frame Tap. Its Network protocol cannot be opened directly as a VLC network URL. VLC capture has not been tested on this setup.
