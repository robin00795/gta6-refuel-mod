![Refuel Mod](docs/banner.jpg)

# Refuel Mod for GTA VI (PC)

Take the nozzle at a gas pump, pull the hose, open the fuel flap and fill up your car.

![Filling up, with the fuel flap open](docs/refuelling.jpg)
![Driving away with the nozzle still in the car](docs/torn-hose.jpg)

*Screenshots taken with [Real Car Logos](https://github.com/robin00795/gta6-real-car-logos) and other mods installed.*

## Features
- Works at the game's gas pumps: walk up, take the nozzle, go to the car.
- Real rope hose between the pump and the nozzle, held with the game's own refuelling grip and gestures.
- Small gauge in litres while you fill up; the car's real fuel level goes up.
- **Opening fuel flaps on 94 vehicles** (optional part). The other vehicles can be filled up too, without a moving flap.
- Aim and fire with the nozzle in hand to spray the game's own flammable fuel: the spray and the puddle land where you aim, up to about 4 m.
- Drive away with the nozzle still in the car and the hose tears off: you drag it along and the pump leaks for 20 seconds.
- Mouse, Xbox pad and PlayStation pad (USB or Bluetooth).
- Prompts in English, or in French on a French Windows.

## Requirements
1. GTA VI on PC, version 1.0.2.1.
2. A launcher with the **VISE** mod loader (`vise_core.dll`).

Played with VIctory Suspect (native, VISE 1.2.1). On CNF the mod loads and finds the gas pumps in game; a whole fill-up there has not been tested yet. CNF needs VISE in its `bin` folder, and [cnf-loader](https://github.com/scarlettdoppler/cnf-loader) for the opening flaps. LMB, Tequila, Hustler, BEER and other launchers with VISE have not been tested.

## Install
1. Download the zip from [Releases](../../releases), close the game and its launcher, unzip the whole folder.
2. Run `Install.bat` and drop your launcher folder in the window.
3. Optional, for the opening flaps: run `Install-flaps.bat`, then give the game folder and the mods folder of your launcher.

To remove: `Uninstall.bat`, and `Uninstall-flaps.bat` if you added the flaps.

### About the opening flaps
- They are built on your PC from your own game files. The package holds only the differences, no game model, and your game files are never written.
- They need a launcher that loads the `.dll` files of its `mods` folder. Offline only: the loader turns the archive signature check off in memory.
- **With [Real Car Logos](https://github.com/robin00795/gta6-real-car-logos) 2.4, do not use `Install-flaps.bat`**: both change the same cars, so it stops and changes nothing. Take the optional file `Refuel-Mod-Flaps-for-Real-Car-Logos-2.4.zip` in the [Releases](../../releases) of this mod instead: same flaps, with the logos. Install it after Real Car Logos 2.4. It only fits 2.4: if you had the file for 2.3, run its `Uninstall-flaps-for-logos.bat` before updating the logos.
- [Welcome to Miami](https://github.com/robin00795/gta6-welcome-to-miami) works with both: it does not change the cars.
- Another mod that replaces the same cars cannot be used together with the flaps. The refuel mod itself works with it.
- The public flap package was checked outside the game: every rebuilt file was read back the way the game reads it.

## Settings
`plugins\plein_essence.ini`, read again in game one second after you save it: language, volume, filling time, hose length and colour, spray strength, gauge, leak duration...

## Something wrong?
Open an issue with your launcher, its version and the file `plugins\plein_essence.log`.

## Source
- `src/module`: the VISE plugin (C++). Set `VISE_SDK` to the include folder of the [VISE](https://github.com/letilav0/VISE) SDK and run `build.cmd`.
- `src/installer`, `src/vicerpf-core`: the flap installer (Rust). `src/loader`: the loader (C).

## Credits
Free fan-made mod, not affiliated with Rockstar Games or Take-Two. Sounds made with ElevenLabs. Uses the [VISE](https://github.com/letilav0/VISE) SDK (MIT) and a modified [vicerpf](https://github.com/0x000NULL/vicerpf) (MIT).

## Français
Prends le pistolet à la pompe, tire le tuyau, ouvre la trappe et fais le plein. 94 véhicules ont une trappe qui s'ouvre vraiment (partie en option). Vise puis tire pour envoyer de l'essence par terre. Si tu démarres avec le pistolet dans la voiture, le tuyau s'arrache et la pompe fuit.

Installation : ferme le jeu et son lanceur, dézippe, lance `Install.bat` et glisse le dossier de ton lanceur dans la fenêtre. Pour les trappes : `Install-flaps.bat`. Avec les Vrais logos de voitures 2.4, n'utilise pas `Install-flaps.bat` : prends à la place le fichier en option `Refuel-Mod-Flaps-for-Real-Car-Logos-2.4.zip`, dans les [Releases](../../releases) de ce mod. Le détail est dans `README.txt`.
