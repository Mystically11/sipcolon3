# sip:3 (sipcolon3)

A SIP (:3) client

### Why make this?
because I hate how every other client looks and behaves

## Install

Download the `.flatpak` from the latest release in the [releases](https://github.com/Mystically11/sipcolon3/releases) page, then run the following command in the folder you downloaded it to:

```bash
flatpak install ./dev.mystically.sipcolon3.flatpak
```

After that, open the app via an application launcher or by running:
```bash
flatpak run dev.mystically.sipcolon3
```

---


## Building from source

### Install dependencies (Red Hat)

```bash
sudo dnf install qt6-qtbase-devel pjproject-devel qtkeychain-qt6-devel qt6-qtmultimedia-devel kf6-knotifications-devel cmake gcc-c++ pkg-config
```
> [!NOTE]
> If you get `PJMEDIA_EAUD_NODEFDEV` (no audio device found) when making calls,
> the Fedora package lacks ALSA support. Rebuild pjproject from source:

```bash
sudo dnf install alsa-lib-devel
git clone --depth 1 https://github.com/pjsip/pjproject.git
cd pjproject
./configure --enable-shared --prefix=/usr
make -j$(nproc)
sudo make install
sudo ldconfig
```

### Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

### Run

```bash
./build/sipcolon3
```

## TODO

- [x] DTMF keypad
- [x] Keyring integration so passwords dont have to be stored in plain text
- [x] Multiple account support
- [x] System tray and desktop notifications for incoming calls
- [x] Call history panel
- [ ] Add catches for call failing
- [ ] Contact list / speed dial
- [ ] Audio device selector (through AudDevManager)
- [ ] SRTP/ZRTP encryption toggle (maybe)
- [ ] Call waiting

## License

GPL-3.0
