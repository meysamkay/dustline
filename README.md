# Dustline

An offline first-person shooter for Linux. Lead a one-person raid on a desert relay station, face escalating waves, or join a five-person squad. You control one operator. All other players are local AI. The game needs no network connection or account.

**[Download for Linux x86-64](https://github.com/meysamkay/dustline/releases/latest/download/Dustline-Linux-x86_64.tar.gz)** · [Gameplay video (32 seconds)](https://github.com/meysamkay/dustline/releases/latest/download/Dustline.mp4) · [Releases and checksums](https://github.com/meysamkay/dustline/releases)

![Dustline in the Motor Pool](screenshots/motor-pool.webp)

## Play

Extract the Linux download and open a terminal in the extracted `Dustline` folder. If you cloned the repository or downloaded the source code, [build it first](#build-and-verify).

```sh
./Dustline
```

The release executable embeds the game art and fonts. It requires a Linux graphical session with OpenGL 3.3, SDL2, libwebp.so.7, libstdc++ and glibc 2.34 or newer. It runs on Wayland or X11. Rebuild from the included source if your distribution uses different library versions or CPU architecture.

On first launch, press **Enter** to start Operation Glass Sky. Use **F1** for controls, **Esc** to pause and release the mouse, and **F11** to toggle fullscreen. Select **Difficulty** on the title screen and use the arrows to change between Recruit, Regular, and Veteran. A saved checkpoint remembers its original difficulty.

For a desktop shortcut, run `./launcher.sh`. This copies the executable and icon to the current user's data directory and creates an application menu entry. Run it again after rebuilding to update the copy. Use `./launcher.sh --remove` to remove the installed copy and launcher while keeping your progress.

## Modes

- **Campaign · Operation Glass Sky** — Clear the Motor Pool, activate the gate terminal, then disable both relays in either order. Take the stairs to the west array. Start the upload and stay inside the yellow circle for 32 seconds. Reach the helicopter pad and wait for extraction. The three checkpoint saves let you resume at the Signal Yard, Flight Deck, or extraction.
- **Team Deathmatch** — You and four blue teammates compete against five red opponents. The first squad to 30 eliminations wins. If the five-minute clock expires, the higher score wins.
- **Zone Control** — Hold the marked zone for one point per second. Scoring stops while both squads are inside. The zone moves every 40 seconds. Reach 75 points or finish ahead after five minutes.
- **Survival** — Hold off increasingly difficult waves. Clearing each wave restores health, grenades, and reserve ammo. Try to beat your best score and wave.

All three non-campaign modes offer the Motor Pool in a sandstorm, the Signal Yard in late afternoon, and the Flight Deck at night. Hover or move the selection to preview each map.

**Blue supply cases** restore health, reserve ammo, and grenades automatically when you approach. Their blue plus signs disappear from the map while they recharge. Five consecutive eliminations in one life activate a 16-second radar reveal. Squad matches show a brief replay before respawn. Toggle **Elimination replay** in Settings.

![A team match in a sandstorm](screenshots/sandstorm.webp)

## Controls

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Navigate, select, back | Arrows, Enter, Esc or mouse | D-pad, A, B |
| Move and look | WASD and mouse | Left and right sticks |
| Fire and aim | Left and right mouse buttons | RT and LT |
| Reload | R | X |
| Change weapon | 1, 2, 3 or mouse wheel | Y or D-pad left, up, right |
| Use terminal | E | RB |
| Pulse grenade | G or middle mouse | LB |
| Sprint | Hold Shift while moving forward | Click left stick while moving forward |
| Crouch or slide while sprinting | C or Ctrl | B |
| Jump or climb low cover | Space | A |
| Objectives, map, or scoreboard | Hold Tab | Hold View or Back |
| Pause or resume | Esc or P | Start |
| Controls | F1 | Y at the title or pause menu |
| Mute | M | Master volume in Settings |
| Fullscreen | F11 or Alt+Enter | Fullscreen in Settings |

The game switches prompts when you use a recognized SDL gamepad. Mouse and stick sensitivities are separate. For the three fictional weapons, 1 selects Kestrel, 2 selects Ember, and 3 selects Vantage.

## Files and options

Campaign progress, settings, and personal records are stored in `$XDG_DATA_HOME/Outpost/Dustline/profile.txt`, normally `~/.local/share/Outpost/Dustline/profile.txt`. Starting a new mission replaces a previous checkpoint. Completing the mission clears the checkpoint.

```sh
./Dustline --fullscreen
./Dustline --windowed --size 1280x720
./Dustline --no-audio
./Dustline --licenses
```

For slower graphics hardware, try **Settings → Graphics → Low** and a smaller window. If your compositor has mouse capture issues, try `SDL_VIDEODRIVER=x11 ./Dustline` in a session with XWayland.

## Build and verify

The build uses a C++17 compiler, GNU Make, pkg-config, SDL2, libwebp, OpenGL development headers, and the GNU assembler. On Arch or Omarchy, the relevant packages include `base-devel`, `sdl2-compat`, `libwebp`, and `libglvnd`. On Debian or Ubuntu they include `build-essential`, `pkg-config`, `libsdl2-dev`, `libwebp-dev`, and `libgl-dev`.

```sh
make -j
make check
./Dustline --test --captures /tmp/dustline-frames
```

The tests use SDL's offscreen video and dummy audio drivers by default. A working OpenGL context is still required. Use `SDL_VIDEODRIVER=wayland make check` or `SDL_VIDEODRIVER=x11 make check` if the offscreen driver is unavailable. Tests use isolated settings. The scripted campaign player uses the same movement and gameplay simulation as the real player. Checks cover all three difficulty levels, both relay orders, checkpoint resumes, squad matches, survival, and profile recovery.

`make movie` generates a short scripted gameplay video with game audio at `screenshots/Dustline.mp4`. It requires FFmpeg with libx264 and AAC. The video is optional and omitted from the compact game archive.

## Credits

The 3D environment, characters, animations, interface, sound effects and music were built for Dustline. The [title illustration and its generation prompt](assets/ART.md) are documented with the assets. The embedded glyph atlas uses [Open Sans](assets/OpenSans-OFL.txt) and [Liberation Mono](assets/Liberation-LICENSE.txt). Font notices are also available with `./Dustline --licenses`.
