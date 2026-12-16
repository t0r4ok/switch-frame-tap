# Live connection switching — experimental update

Target for this test package is an existing Switch Frame Tap 0.7.26 installation on Switch firmware 23.5.0 with Atmosphère 1.12.2. The package has been cross-compiled and checked on the host. **No hardware validation yet.** Keep independent access to your SD card. Avoid testing with unsaved game progress.

## Install and recover

1. Stop recordings, close the viewer and fully power down. Save a copy of the following files and `config/switch-frame-tap/` off the SD card. Keep the known-working release available.
2. Extract the update to the SD root, preserving paths. Replace only these three files.

   - `atmosphere/contents/0100000000000C20/exefs.nsp`
   - `switch/switch-frame-tap/switch-frame-tap.nro`
   - `switch/.overlays/switch-frame-tap.ovl` (optional for Tesla or Ultrahand)

3. Leave the existing C21 launcher, boot flags, patches, viewer and settings alone. The NSP is an Atmosphère module file. Do not install it as a title. Keep SysDVR disabled to avoid USB contention. Start the console once so the new module loads. An upstream update can replace these experimental files.
4. To roll back, power off and restore the backed-up files and configuration. If startup fails, use a PC with the console off to temporarily move the C21 launcher’s `flags/boot2.flag` off the SD card before restoring the original installation. Restore the original flag with the working version.

## USB quality when changing connections

The manager keeps Ultra and Maximum in config.ini when switching away from USB viewer. Network and webcam modes use their existing defaults for these two presets. Returning to USB viewer restores adaptive quality. A manual qp setting still takes precedence. See [USB quality controls](usb2-quality.md).

## Controls

In the manager select **Stream → Connection**, choose a mode and select **Apply connection**. In the overlay highlight **Connection**, press Left or Right to select, then A to commit. The overlay checks for module support. An older sysmodule requires a restart. A development `applet-mitm.armed` file takes precedence over config.ini.

Switching ends the current session. Stop recording before a switch. For USB viewer or Network, match the PC viewer with **Tab**. Use only a trusted LAN. Network automatically uses the available Wi-Fi or wired connection. For either video-only webcam mode, close the previous camera source and open the new device after it enumerates. Switching off streaming releases the transport and leaves the saved selection for next activation.

**Switching** means the old session is still ending or its worker is releasing resources. **Applied** identifies the selected mode. It does not confirm a cable, IP address, listening socket or connected viewer. If initialization fails, release any conflicting USB application and retry Apply. Allow for outstanding transfers and network polling. Persistent failures or a wedged encoder are reasons to stop and restore the baseline. This change does not recover an already wedged encoder.

## Implementation and limits

- Existing `sftap` command 2 reloads config.ini and requests a session end. Transport changes run on the VIC worker between sessions. A pending mode mismatch survives the ordinary session restart flag being cleared during game or HOME setup.
- The worker asks the USB OUT reader, camera control thread or network listener to park. It waits for acknowledgement before releasing hardware or starting another transport. Network shutdown drops the client, closes the TCP and beacon sockets, and releases BSD and NIFM. USB switches recreate the descriptors. The camera sender must finish its outstanding buffer. Input, recording locks, report requests and viewer capabilities are cleared at the boundary.
- Threads start lazily and use their existing static stacks. Parked workers remain allocated. Repeated changes reuse them. Runtime kernel objects and service memory still need measurement on-device. No new system permissions, new streaming protocol or additional boot service.
- GetStatus remains 64 bytes. Existing connection bits in `reserved3` are preserved. Bits 7, 8 and 9 advertise live switching, transition in progress and initialization failure. A setup failure does not repeatedly attempt to acquire a resource.
- Built against Atmosphère `1.12.2` (`4e3f37038`) and libnx `b156b477` per the release script, using devkitA64 GCC 16.1.0. The original live-mode baseline and update (before USB quality integration) were built in an isolated tree with the project's libstratosphere patch. The C21 launcher's page-rounded NSO calculation gave 2,076 KiB before and 2,072 KiB after. Both PFS0 archives contained main and identical main.npdm. This measures the local startup image only.

## Verification

The host suite in tools/run_pc_tests.sh includes the connection and USB quality integration checks. To run the standalone test, start from `tier4/applet-mitm/test` with the command in `live_connection_test.cpp`. It covers the four config values, 16 source/destination combinations, pending reversal, disabled streaming, retry policy and 10,000 worker handoffs. The existing armfile, stream volume and viewer message tests also passed. A temporary host harness exercised the connection controller with mocked transports over 1,000 cycles. These checks do not simulate Horizon, real USB descriptors or host camera drivers.

For the first device trial, stop on a crash, stuck transition, unreleased port, stale controller input, lost sound after recovery or significant memory pressure.

1. With the viewer closed, select USB and verify a normal game stream. Then switch USB → Network → USB via the overlay without closing the game. Match each mode on the viewer. Check picture, sound, controller release and that the old connection disappears.
2. Repeat via the manager with no game, then with HOME capture if already enabled. Turn Stream off, change the selection, verify no listener or USB device is opened until re-enabled. Check persistence after a normal restart.
3. Exercise network offline, reconnection, sleep/wake, cable removal, docking and quick reversal during a change. Verify the old viewer receives no later frames. Test webcam modes last, including a return to the USB viewer and a fresh camera negotiation.
4. Compare `config/switch-frame-tap/log.txt`, `last.txt` and `launcher.txt` if present. Record the mode sequence, any failure, firmware and module set. Keep diagnostics private.
