APP_ID := dev.mystically.sipcolon3

.PHONY: build run clean flatpak flatpak-install flatpak-bundle flatpak-clean

build:
	cmake -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build -j$(nproc)

run: build
	./build/sipcolon3

clean:
	rm -rf build

flatpak:
	flatpak-builder --user --force-clean --repo=repo flatpak-build $(APP_ID).yml

flatpak-install:
	flatpak-builder --user --force-clean --install flatpak-build $(APP_ID).yml

flatpak-bundle: flatpak
	flatpak build-bundle --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo repo $(APP_ID).flatpak $(APP_ID)

flatpak-clean:
	rm -rf .flatpak-builder flatpak-build repo $(APP_ID).flatpak
