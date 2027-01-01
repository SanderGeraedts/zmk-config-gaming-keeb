# ZMK config for the Gaming Keeb

32 keys, nice!nano v2, nice!view. Keymap: `config/gaming_keeb.keymap`.

**Build:** push to GitHub, open the Actions run and download the `firmware` artifact.

**Flash:** plug in USB, briefly connect RST to GND twice within half a second, then copy
`gaming_keeb.uf2` to the `NICENANO` drive that appears. Afterwards layer key + `/` + `Esc` does the same.

| Hold | Keys |
|---|---|
| Layer key (outermost thumb) | `1`-`5` F1-F5, `Q W E R T` F6-F10, `0` F11, `M` F12, `Z` volume down, `X` mute, `C` volume up, `V` play/pause |
| Layer key, then also `/` | `1`-`5` Bluetooth profile, `0` forget the current profile, `M` switch USB/Bluetooth, `Esc` bootloader, `Tab` unlock ZMK Studio |

**Screen:** battery and connection at the top, the layer name in the middle (key hints while you hold the
layer key), session time (h:mm) and actions per minute at the bottom. The hints follow the keymap, also
after changes in ZMK Studio. The timer starts at the first key press and restarts after 15 idle minutes.

![Screen preview](docs/screen.png)

For the standard ZMK screen, use `nice_view` instead of `gaming_keeb_view` in `build.yaml`.
If the picture is upside down, add `CONFIG_GAMING_KEEB_VIEW_FLIP=y` to `config/gaming_keeb.conf`.

**ZMK Studio:** connect by USB, open <https://zmk.studio> in Chrome or Edge and press layer key + `/` + `Tab` to unlock.
After saving changes in Studio, edits to the `.keymap` file are ignored until you choose "Restore Stock Settings" there.
