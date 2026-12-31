# Backlog

Ideas and work that is planned but not started (31 December 2026). The order is not a promise; what the owner wants next goes first.

## Controls of 3D games (Android)

Based on the record of touches of a play of Kota 236 (7 minutes) and on the owner's notes.

* Done: stick walks and turns, Fire drags to aim (0.5.18), only Fire, Run and Esc on the screen, the controls only over a 3D picture (0.5.20).
* Run latch: a short tap on Run locks it, holding keeps it held only while held (the right thumb could not shoot or look while running: 43 s in 7 min).
* The stick reacts slowly (median 0.28 s from the touch to the first step): a smaller dead zone, a base that follows the thumb when it goes beyond the radius.
* The sideways push of the stick is ignored while a look finger is down (38 % of that time): add the two instead.
* A larger hit area of Fire, mostly upward (2.4 % of the taps missed).
* Look sensitivity (1.3 now; the swipes are repeated in the same direction): about 1.8, or an acceleration for a fast swipe.
* Tap on a monster turns the ant towards it (and optionally fires): measure pixels of the mouse per degree and the field of view of the game; best when standing.
* **Settings for the controls and profiles per game:** which buttons, their size and place, the sensitivity, the Run latch, Fire drag on/off; defaults in the settings and an override for a program from the menu of the player.
* Not wanted: autofire, a second knob for the camera (the right thumb would still have to fire).

## Modern 3D (optional, later)

A ladder, each step an experiment with a demo program in Peter and a chapter "How 3D works" of the guide (and a lesson): hardware GLES renderer (planned) ->
better textures (mipmaps, anisotropic filter, MSAA, a texture pack that overrides the embedded textures by name) -> per pixel light, shadow maps, fog, post effects ->
material properties (normal maps, specular; the objects of Peter must learn them) -> import of glTF/OBJ models into the editor, later skeletal animation ->
particles, sky, terrain with levels of detail. The modern look is chosen per program; the original look stays the default.
New HD models and textures for an existing game such as Kota would be a new game (a remake), not a mod of the old one.

## Interface and apps

* **Next (agreed 31 Dec, to start Monday 4 Jan after the weekly limit resets):** UI redesign stage 2 (adaptive layout for phones and tablets, portrait and rotation, soft keyboard, visible Import button, open-with for EXE). It comes before the hardware renderer, because Kota is playable now. Test first on a Nexus 7 (the lessons and the editor on 32-bit ARM included).
* UI redesign stage 3 (dialogs, 0.6.0): waiting for the owner's go-ahead.
* Lessons in the desktop editor (they are Android-only now): one portable lesson module in the editor.
* Hybrid native dialogs (system dialogs instead of the dialogs of the program): undecided.
* Scaling of a small program: the stretched mode was taken out (it flashed and looked bad); find out why it flashed if it is wanted again.
* The "Ants" launcher label after an export with 0.5.11+ (to report).

## Later, only when asked

* Google Play, UTF-8 (brainstorm only), the `universal` branch (brainstorm only, after everything else), Vulkan (last).
* Tests on real devices: Windows (native and the cross-built exe), macOS, more Android versions and tablets; CI for the scripted tests.
