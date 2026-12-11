Changelog
=========

0.3.3
-----
- About page has credits for the original game and the screen filters, and a link to github.com/wootbeer
- The PC zips and the APK include the xBR-lv2 license
- Minimal HUD moves down out from under the touch buttons on Android
- A game played with a cheat on doesn't go in the high scores
- Reduce flashing also softens the Hit flash
- The Android project opens in the current Android Studio (AGP 9.3.2, Gradle 9.5)

0.3.2
-----
- Turrets and spawn tunnels set into the walls get no ambient occlusion or shadows, so they blend into the wall
- The key or button press that skips a screen (Skip waits) no longer goes on to the game
- Fixed a click at the start of every sound: each sound file starts with a few bytes of padding that were played as sound. With the Sound settings on, sounds also fade in over 1 ms
- Bloom no longer washes over enemies on top of lava

0.3.1
-----
- Gamepad: the A that picks Resume in the settings no longer also goes to the game (it could answer Yes to the quit question)
- Sound: Gunfire and Explosions levels of their own. Sound effects covers the rest. The Heavy impacts booms follow them too (the kick under shots with Gunfire, the booms under explosions and bombs with Explosions)

0.3.0
-----
New settings menu (F10, Select on a gamepad, MENU on touch). Every effect is off by Default, so the game plays and looks like the original until you turn things on.

Effects
- Screen shake, rumble, damage flash, hit flash (only the enemy that was hit flashes)
- Muzzle flash, sparks, explosions with smoke and shockwaves, gore and debris drawn in the game's own pixels
- Lighting (On or Dark), shadows, moving shadows, ambient occlusion, surface relief, bloom, lava glow, heat shimmer
- More effects: scorch and blood, wall marks (bullet holes and scorch), shell casings, tread marks, score popups, electric crackle, lava bubbles, sparkles on pickups
- The mega bomb gets a blast of its own and leaves a crater. Scatter bombs throw debris
- Intensity: Normal or Carnage (more of everything, a hit stop on big kills)

Picture
- Widescreen (16:9 or Full) with the status line over the playfield
- HUD: Default or Minimal (small in the corners, like gotandroid)
- Screen filters (LCD, CRT, CRT curved, Scanlines, Smooth), color looks including one for each sector, brightness

Sound
- Music, Sound effects and Voices levels, More channels, Stereo, Reverb, Bass boost, Sound variety, Heavy impacts

Controls
- Twin-stick aim with the right stick, on by Default (8 or 16 directions), swap sticks, dead zone, left and right stick sensitivity, mouse aim on PC
- Remap Gamepad. Select opens the settings, Start is Esc, Pause is the left stick click
- In the game's menus A and Start confirm and B goes back. Fixed getting stuck on the pause screen with a gamepad

Other
- Level select: Up and Down on the password screen pick a level, no codes to remember
- Cheats: God mode, Unlimited ammo, Unlimited bombs, Always power weapons, Always triple, Always shield, Always killer
- Skip waits: any key, button or tap skips the logos and screen waits
- Accessibility: Reduce flashing and Reduce motion
- About page

Android
- Touch fire: Default, or Aim stick (aim and fire while you move)
- Screen rate, for phones with 90 or 120 Hz screens
- Share log, in the settings, on the app icon's long-press menu, and offered after a crash
- Fixes for more phones and gamepads: Mali and Samsung screens, gamepads that use other axes for the right stick and triggers, more Start and A buttons, fingerprint readers no longer hide the touch controls
- Faster on weak phones
- No restart when the screen changes size (DeX, foldables)

0.2.0
-----
- Android version. Same game code as the PC version
- Touch controls, shown when you touch the screen and hidden when you use a gamepad or keyboard
- Gamepad and keyboard support on Android
- On-screen keyboard for the password and high score name
- Settings menu on Android: display, volume, touch controls, touch size and opacity, remap gamepad
- Game and sound pause when the app is in the background

0.1.0
-----
- Decomp finished. All 179 functions and the data match the original exe byte for byte
- First PC build on SDL2
- Sound and music through a 4 voice mixer standing in for the DiamondWare Sound ToolKit
- Gamepad support. A and B also answer the Yes/No questions, Back pauses
- Full screen toggle with F11 or Alt+Enter
- Windows and Linux builds with SDL2 built in, no runtimes needed
- Steam Deck support. Starts full screen and hides the mouse
- Finds the game files on its own (command line, CARNAGE_DATA, current folder, next to the exe, or an OpCarna folder)
