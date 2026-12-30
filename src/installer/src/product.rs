//! What is specific to the fuel flaps of the Refuel mod; the rest of the installer is the one of Real Car Logos.
pub const NAME: &str = "Refuel - opening fuel flaps";
pub const PAK: &str = "flaps.pak";
pub const SAVE: &str = "flaps-backup";
pub const TEMP: &str = "flaps-building";
pub const THINGS: &str = "cars";
pub const NEEDS: &str = "a few minutes, 3 GB free needed";
pub const NO_ROOM: &str = "cannot write (3 GB free needed)";
/// Patches of other mods that change the same car files: both cannot be there together.
pub const CLASH: [&str; 2] = ["marques_", "addons_modele"];
