Changelog
=========

Unreleased
----------
- Settings menu and renderer shared by PC and Android, on OpenGL
- Level select: Up and Down pick a level on the password screen, no codes to remember
- More effects: Wall marks (bullet holes, scorch from fire, lighter scorch from plasma) and Shell casings. Off by Default
- Widescreen: the weapon name and health bar get the same drop shadow as the rest of the status line
- Lava glow colours the enemies a little less
- Effects pages regrouped: Bloom, Heat shimmer and Ambient occlusion moved there from Picture; marks and small extras on More effects. Shots no longer shake the screen
- Android: Touch fire setting. Aim stick turns the Fire button into a stick that aims and fires while you move
- HUD setting: Minimal, like gotandroid. Health on top (with Electric crackle), then weapon and ammo, lives and bombs, the power-up, small in the top left; the score in the top right
- Controls: Left and Right stick sensitivity
- About page in the settings. Version 0.3.0 (Android reads its version from src/sys/version.h)
- Fixed Wall marks and Shell casings leaving no marks unless Scorch and blood or Tread marks was on too
- Settings: Back returns to the row you came from. The settings file is saved safely, so it can't be left half written
- Android: Share log, in the settings, on the app icon's long-press menu, and offered after a crash. The log has the phone's model, its graphics driver, the settings, how fast the game runs and the game's messages
- Android: the game no longer restarts when the screen's size or density changes (DeX, foldables), and asks TVs for their game mode
- Cheats page: God mode, Unlimited ammo, Unlimited bombs, Always power weapons, Always triple, Always shield, Always killer
- Android: Screen rate setting, for phones with 90 or 120 Hz screens
- Faster on weak phones: the effects' pixels are drawn in batches instead of one at a time
- Android: fixes for more phones and gamepads. Picks a plain screen format (some Mali and Samsung phones showed black or wrong colours), effects shader math that holds up on Mali GPUs (heat shimmer, moving shadows), right stick and triggers found on gamepads that use other axes, more Start and A buttons, fingerprint readers and such no longer count as a gamepad (that hid the touch controls), buttons let go when a gamepad disconnects
- The mega bomb leaves a crater and throws debris. Each of the scatter bomb's bombs throws debris too
- Wall marks: fire and plasma scorch the walls more clearly
- Gamepad: fixed getting stuck on the pause screen. When the game asks to quit, A is Yes and B or Start is No
- Hit flash: the round cannons set into the walls no longer flash the wall
- Effects: muzzle flash, sparks, explosions (smoke, shockwave rings and glow), screen shake, damage flash and rumble. All off by Default
- Skip waits: any key, button or tap skips the logos, the intro and screen waits, one screen at a time
- Picture settings: screen filters (LCD, CRT, CRT curved, Scanlines, Smooth), bloom, color looks including one for each sector, brightness
- Accessibility: Reduce flashing and Reduce motion
- Widescreen: the rooms fill a 16:9 or wider screen, with the status line on top
- Electric crackle on plasma shots and the health bar
- More effects page: Score popups, Tread marks, Lava bubbles, Sparkles on pickups (ideas from Hyper Princess Pitch). Electric crackle moved there
- Reverb is a little gentler, and gets no low end or sub, so booms stay tight
- Effects: Moving shadows, Lava glow, Surface relief
- Sound variety: small pitch changes, and distance shaping the level, tone and reverb
- Picture: Heat shimmer and Ambient occlusion (from Descent-GX, made for a 2D game)
- Hit flash turns only the enemy that was hit white, not the walls or spawn tunnels around it, and not explosions or shots
- Softer, steadier glow and light around the cannon's shots and muzzle; plasma shots sparkle instead of arcing; the super beam's arcs are shorter
- Flesh enemies throw more blood about when hit
- The mega bomb's second shockwave starts a moment later but is faster, catching up with the first
- Machines leave more debris, and big ones throw bigger bits farther, past their crater. The bits stay on the floor as scrap
- Effects Intensity: Normal or Carnage (more of everything, a hit stop on big kills)
- Gamepad: A, B and Start resume from the pause screen. Fixed Select opening the settings and closing them straight away
- Gamepad in menus: A and Start always confirm, B always goes back, in the game's menus and the settings
- Gamepad: Select opens the settings, Start is Esc (the game's own menus) and can be remapped, Pause moved to the left stick click. Fixed the settings flickering open and shut when closed with the same button
- Controls page: twin-stick aim with the right stick (8 or 16 directions), swap sticks, stick dead zone, mouse aim on PC. Remap Gamepad moved there
- Effects: Scorch and blood, Shadows, Lighting (On or Dark), Hit flash, Gore and debris
- Heavy impacts: a wet thud on flesh, a clank on metal, and a boom when an enemy dies
- Blood, gibs, debris, sparks and the marks they leave are drawn in the game's own pixels, with a fine mist of blood, dust and embers
- Only big explosions and tough enemies (150 points or more) shake the screen
- The mega bomb gets a blast of its own: shockwaves across the room, smoke, sparks, light, a long rumbling shake and a deep boom. The scatter bomb shakes and booms a little less
- Sound settings: Music, Sound effects and Voices levels, More channels, Stereo, Reverb, Bass boost, Heavy impacts (On or Carnage). Volume moved to the Sound page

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
