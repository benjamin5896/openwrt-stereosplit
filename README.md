# Stereo Split AirPlay (native OpenWrt)

shairport-sync x2 (A = left, B = right) -> `stereosplit-mixer` -> `cliairplay` -> AirPlay 2 speaker at a fixed IP.

The speaker is addressed by IP directly, so it does not need to be discoverable (no mDNS, no AirPlay list).
Sender: [music-assistant/airplay-cli](https://github.com/music-assistant/airplay-cli), built static for ARMv7 in CI.

Build: push to GitHub, download the `stereosplit` artifact (`.apk` files).
Set `OPENWRT_VERSION`/`TARGET` in `.github/workflows/build.yml` (see `/etc/openwrt_release`).

Install:

    apk add --allow-untrusted ./*.apk
    uci set stereosplit.main.left_name='Living Room L'
    uci set stereosplit.main.right_name='Living Room R'
    uci set stereosplit.main.airplay_speaker='192.168.1.50'   # the speaker's IP
    uci commit stereosplit
    /etc/init.d/stereosplit enable; /etc/init.d/stereosplit start

`latency_ms` (default 500, minimum 300) is the delay between shairport-sync and the speaker. By default it also sets the
shairport-sync offset to `-latency_ms`, so the two cancel and the total lag equals the phone's own AirPlay latency (what the
Home Assistant add-on gave). Lowering `latency_ms` therefore does not reduce the lag. To cut lag for music only, set
`shairport_offset_ms` more negative than `-latency_ms` (sound then plays ahead of video by the difference). The sender logs the real start time
(`[STATUS] started requested_unix_ms=... at_unix_ms=...`, see `logread`): if the speaker had to push it later than
you asked, raise `latency_ms` to match.

If the rooms aren't discovered reliably, or avahi logs a name collision: `/etc/init.d/umdns disable; /etc/init.d/umdns stop`.
