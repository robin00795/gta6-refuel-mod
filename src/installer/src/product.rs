//! What is specific to the fuel flaps of the Refuel mod; the rest of the installer is the one of Real Car Logos.
#[cfg(not(feature = "logos"))]
pub const NAME: &str = "Refuel - opening fuel flaps";
#[cfg(feature = "logos")]
pub const NAME: &str = "Refuel Mod - fuel flaps for Real Car Logos 2.3";
pub const PAK: &str = "flaps.pak";
#[cfg(not(feature = "logos"))]
pub const SAVE: &str = "flaps-backup";
#[cfg(feature = "logos")]
pub const SAVE: &str = "flaps-for-logos-backup";
pub const TEMP: &str = "flaps-building";
pub const THINGS: &str = "cars";
pub const NEEDS: &str = "a few minutes, 3 GB free needed";
pub const NO_ROOM: &str = "cannot write (3 GB free needed)";
/// Patches of other mods that change the same car files: both cannot be there together.
pub const CLASH: [&str; 2] = ["marques_", "addons_modele"];
#[cfg(not(feature = "logos"))]
pub const UNDO: &str = "Uninstall-flaps.bat";
#[cfg(feature = "logos")]
pub const UNDO: &str = "Uninstall-flaps-for-logos.bat";
