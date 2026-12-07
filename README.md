# Stereo Split AirPlay (native OpenWrt)

shairport-sync x2 (A = left, B = right) -> `stereosplit-mixer` -> `cliairplay` -> AirPlay 2

One package builds everything: shairport-sync (AirPlay 2) with its own minimal static FFmpeg (AAC/ALAC decoding only), nqptp, the mixer, and the sender
([music-assistant/airplay-cli](https://github.com/music-assistant/airplay-cli), built static for ARMv7 in CI).
All binaries have private names (`stereosplit-*`), so it can sit next to the stock `shairport-sync` / `nqptp` packages
(just don't run stock shairport-sync at the same time: it uses ports 5000/5001 too).

The speaker is addressed by IP directly, so it does not need to be discoverable (no mDNS, no AirPlay list).

## Install

```
apk add --allow-untrusted ./stereosplit-*.apk
uci set stereosplit.main.left_name='Room A' # the left speaker's room
uci set stereosplit.main.right_name='Room B' # the right speaker's room
uci set stereosplit.main.airplay_speaker='192.168.1.50' # the speaker's IP
uci commit stereosplit
/etc/init.d/stereosplit enable; /etc/init.d/stereosplit start
```

`latency_ms` (default 725, minimum 250; 725 is the lowest that ran cleanly on my Denon AVR, so tune it per speaker: lower values gave problems) is the delay between shairport-sync and the speaker. By default it also sets the
shairport-sync offset to `-latency_ms`, so the two cancel and the total lag equals the phone's own AirPlay latency. Lowering `latency_ms` therefore does not reduce the lag. To cut lag for music only, set
`shairport_offset_ms` more negative than `-latency_ms` (sound then plays ahead of video by the difference).

If the rooms aren't discovered reliably, or avahi logs a name collision: `/etc/init.d/umdns disable; /etc/init.d/umdns stop`.

## Credits

- [shairport-sync](https://github.com/mikebrady/shairport-sync) and [nqptp](https://github.com/mikebrady/nqptp) by Mike Brady: the AirPlay 2 receivers and their timing daemon
- [FFmpeg](https://ffmpeg.org): AAC/ALAC decoding
- [airplay-cli](https://github.com/music-assistant/airplay-cli) by the Music Assistant project, built on [OwnTone](https://github.com/owntone/owntone-server)'s AirPlay code and philippe44's [libraop](https://github.com/philippe44/libraop): the AirPlay 2 sender
