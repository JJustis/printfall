# Printfall Development Plan

## Game concept

Printfall is a 2D OpenGL platformer about a miniature gymnast character escaping through a level printed by a giant 3D printer head above them.

The printer creates platforms, enemies, hazards, and scenery as the player progresses. Completing each level exposes the boss's weak point for a short attack phase. After taking damage, the boss reloads the printer and begins the next level.

## Technology

- C++
- OpenGL
- Native X11/GLX windowing on Linux
- Native Win32/WGL windowing on Windows
- No SDL, GLFW, SFML, raylib, or game engine
- Linux build with `g++`
- Windows cross-compile with `x86_64-w64-mingw32-g++`

## Project architecture

Shared code:

- Game loop
- Player physics
- Collision
- Level chunks
- Enemies
- Bullets
- Upgrades
- Boss logic
- OpenGL rendering

Platform-specific code:

- Window creation
- OpenGL context creation
- Keyboard input
- Buffer swapping
- Application shutdown

Linux platform:

- X11
- GLX

Windows platform:

- Win32
- WGL

## MVP target

The first complete version should contain:

- One miniature player character
- Running and jumping
- Wall sliding
- Wall-kick jumps
- One air movement ability
- Shooting
- Four bullet upgrades
- Three enemy types
- One printed level
- One boss weak-point phase
- One printer reload transition
- Basic sound and visual effects
- Linux build
- Windows cross-compilation target

## Session 1: Window and game loop

Goal:

- Create a native OpenGL window
- Clear the screen
- Start the main loop
- Handle closing the window
- Add a simple frame timer

Success criteria:

- A window opens
- The screen clears to a solid color
- The window closes correctly

## Session 2: Basic OpenGL renderer

Goal:

- Set up a 2D orthographic projection
- Draw colored rectangles
- Create helper functions for drawing rectangles and simple shapes

Success criteria:

- A rectangle appears on screen
- The rectangle can be positioned using pixel coordinates

## Session 3: Input

Goal:

- Add keyboard input
- Support A/D and arrow keys
- Support Space, W, and Up for jumping
- Create a shared input structure

Success criteria:

- Key presses are detected
- Input works through the platform abstraction

## Session 4: Basic player movement

Goal:

- Add the miniature player character
- Add horizontal movement
- Add gravity
- Add jumping
- Add simple platform collision

Success criteria:

- The player can run and jump
- The player lands on platforms
- The player cannot fall through platforms

## Session 5: Responsive platforming

Goal:

- Add acceleration and friction
- Add variable jump height
- Add jump buffering
- Add coyote time
- Add camera movement

Success criteria:

- The player feels responsive
- Jumping feels consistent
- The camera follows the player

## Session 6: Gymnast movement

Goal:

- Add wall sliding
- Add wall-kick jumps
- Add air control
- Add one optional air dash or flip

Success criteria:

- The player can climb between walls
- Wall kicks feel reliable
- Movement supports vertical platforming challenges

## Session 7: Shooting

Goal:

- Add aiming
- Add bullets
- Add bullet speed and lifetime
- Add enemy hit detection
- Add player firing cooldown

Success criteria:

- The player can shoot in multiple directions
- Bullets collide with targets
- Shooting feels responsive

## Session 8: First enemy

Goal:

- Add one simple enemy
- Add enemy movement
- Add enemy health
- Add enemy death
- Add basic damage effects

Success criteria:

- The enemy can hurt the player
- The player can defeat the enemy
- The enemy behaves predictably

## Session 9: Additional enemies

Goal:

Add two more enemy types:

- A flying enemy
- A stationary turret or printer drone

Success criteria:

- Each enemy creates a different gameplay problem
- All enemies share a simple damage system
- Enemy behavior remains manageable

## Session 10: Bullet upgrades

Add four bullet types:

- Spread shot
- Piercing shot
- Bouncing shot
- Explosive shot

Optional shape identity:

- Round bullets bounce
- Triangle bullets pierce
- Square bullets create impact damage
- Zigzag bullets chain between enemies

Success criteria:

- The player can collect or select upgrades
- Each upgrade changes gameplay
- Upgrades are visually distinct

## Session 11: Printer system

Goal:

- Add the printer head above the player
- Add printer movement
- Add printing particles
- Add a printing sound
- Reveal level sections as the player advances

The first version should use hand-designed level chunks rather than fully procedural generation.

Success criteria:

- The printer visibly creates terrain
- New level sections appear ahead of the player
- The player can clearly understand what is being printed

## Session 12: Printed materials and hazards

Add several printer-themed objects:

- Normal printed platforms
- Bouncy platforms
- Breakable platforms
- Ink hazards
- Moving printer parts
- Unfinished or disappearing platforms

Success criteria:

- Printed materials affect movement
- Hazards are easy to identify
- The printer feels connected to the gameplay

## Session 13: Level completion

Goal:

- Add a level finish trigger
- Stop normal level spawning
- Move the player into a boss exposure area
- Display a clear boss weak point

Success criteria:

- Reaching the end of a level reliably starts the boss phase
- The player knows when the level is complete

## Session 14: Boss damage phase

Goal:

- Expose the boss weak point
- Give the player a limited attack window
- Allow bullets to damage the boss
- Add boss health
- Add hit effects and visible damage

Success criteria:

- The player can damage the boss
- The boss reacts to hits
- The phase ends after a timer or damage limit

## Session 15: Boss reload transition

Goal:

- Hide or repair the weak point
- Show the boss loading the printer again
- Add a short transition
- Begin the next level

Success criteria:

- The complete loop works:

  Level → Boss exposed → Boss damaged → Boss reloads printer → Next level

## Session 16: Progression

Goal:

- Add a small upgrade choice after each level
- Increase enemy difficulty
- Change printed terrain
- Add visible boss damage between levels

Success criteria:

- Each level feels different
- The player becomes stronger
- The boss becomes more damaged over time

## Session 17: Interface and feedback

Add:

- Health display
- Boss health display
- Current bullet upgrade display
- Level number
- Printer progress indicator
- Simple pause or restart option

## Session 18: Art and animation

Replace important placeholders:

- Player idle and running animation
- Wall-kick animation
- Bullet effects
- Enemy animations
- Printer movement
- Boss damage effects

Keep the art simple and prioritize readable gameplay.

## Session 19: Audio and polish

Add:

- Jump sound
- Wall-kick sound
- Shooting sound
- Enemy hit sound
- Printer sound
- Boss damage sound
- Basic music or background ambience

## Session 20: Testing and builds

Test:

- Linux build with `g++`
- Windows build with MinGW-w64
- Keyboard input
- Window resizing
- Player collision
- Level completion
- Boss damage
- Printer reload transition
- Restarting the game

## Scope rules

Do not add these until the MVP works:

- Multiplayer
- Procedural level generation
- Large inventory systems
- Complex dialogue
- More than one boss
- More than four bullet upgrades
- Advanced 3D rendering
- Complex animation systems

The first important milestone is Session 10: a playable platformer with movement, shooting, enemies, and upgrades.

The second important milestone is Session 15: the complete printer-to-boss gameplay loop.
