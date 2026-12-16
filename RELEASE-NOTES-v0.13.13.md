# OpenDMR 0.13.13 — pre-release draft

This experimental build combines the official 0.12.8 improvements with the NXDN work from the mvisions experimental
line. It is intended for review and testing before a final release.

## Changes

- NXDN: correct the receive-only EHR scrambler alignment by positioning the 15-bit LFSR stream from the SACCH
  superframe and checking the received cipher and key ID.
- Encryption status: show the key icon for encrypted DMR, P25, NXDN and M17 reception when the firmware can identify
  it. NXDN also shows it when its channel scrambler is configured. D-STAR's framing scrambler is not voice encryption.
- P25 Dual Watch: show control-channel NAC / hold state, the received talk group and RSSI on the control channel.
- Scanning: add a channel priority flag and periodic priority checks in zone and VFO scans.
- Talk-group selection: show “None” when a receive group list has no selected group and refuse PTT until a group is
  selected; the existing transmit fallback is no longer used in that case.

## Pre-release status

- The firmware has not yet been compiled or tested on a radio.
- The Windows C-SKY compiler, `make`, and the `p25-core` submodule are not present in the current work copy.
- The OpenDMR CPS source and external language-pack repository are not present in the current work copy; priority CPS
  editing and translations must be reviewed before calling this package complete.
- NXDN and M17 encryption remain receive-side features in this build; no encrypted transmission is claimed.
