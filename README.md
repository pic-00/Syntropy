> [!TIP]
> <sub> [Releases / Info:](https://github.com/pic-00/Syntropy/releases) [21.12.26] - Windows & Linux v1.6<br>
> *✨ New effects, smoother graphics, custom backdrops,*<br>
> *Keep Awake mode, and LXQt support!*</sub>

<div align="center">

**English** &nbsp;|&nbsp; [Русский](README.ru.md)

# 🧬SYNTROPY

**Interactive live wallpaper that turns your desktop into a digital ecosystem. It is an evolutionary simulation based on Conway's Game of Life: different cellular factions spawn, mutate, and fight for survival right under your icons.**

<table>
  <tr>
    <td align="center" valign="top" width="360">

[**🪟 Download for Windows 📥**](https://github.com/pic-00/Syntropy/releases/download/v1.6/Syntropy.exe)<br>
<sub>**Windows 10**<br>**Windows 11**</sub>

[![VirusTotal](https://img.shields.io/badge/VirusTotal-0%2F69%20Clean-brightgreen?logo=virustotal&style=for-the-badge)](https://www.virustotal.com/gui/file/d95329faff31e20b6ad08744cbd71ab2f1cffce6bef77116c88fc4c253440406)

</td>
    <td align="center" valign="top" width="360">

[**🐧 Download for Linux 📥**](https://github.com/pic-00/Syntropy/releases/download/v1.6/Syntropy)<br>
<sub>**Wayland:** KDE Plasma 6 / GNOME 45+<br>**X11:** KDE / GNOME / Cinnamon / LMDE / MATE / LXQt / Xfce</sub>

[![VirusTotal](https://img.shields.io/badge/VirusTotal-0%2F64%20Clean-brightgreen?logo=virustotal&style=for-the-badge)](https://www.virustotal.com/gui/file/83e2835bd4c7e32ecb7671cccc2c74d5078c935ec8853127b437abfe5ab95f20)

</td>
  </tr>
</table>

<sub>*Portable version. Requires no installation or administrator privileges.*</sub>

</div>

https://github.com/user-attachments/assets/1e7a28b4-d90f-4d1f-bde8-95b4c583ea32
<p align="right">
  <sub>▶️ <a href="https://youtu.be/uPJjjA5cdW4?si=nlLp804qTitOmlVS">HD on YouTube ↗</a></sub>
</p>

## Key Features

* **Faction Wars:** Cells split into independent teams with their own colors. They capture rival territories and fight for dominance on your screen in real time.
* **Random Mutations:** The engine calculates spontaneous mutation chances, spawning new species with unique color palettes. Every simulation is one of a kind, and patterns never repeat.
* **Shader Effects:** Hardware-accelerated graphics featuring smooth inertial bloom, edge chromatic aberration, vignetting, dynamic light rays, gravitational shockwave lenses, and digital glitch effects when cells die.
* **Interactive Spawning:** Influence the balance of power — click anywhere on your desktop to spawn new cell clusters, trigger shockwaves, and support your chosen faction.
* **Particle Physics:** Spawning and dying cells emit microparticles that scatter outward from shockwaves and drift smoothly across the screen with air drag.
* **Adaptive Background & Custom Backdrops:** The background color smoothly shifts to match the hue of the leading faction, or you can load your own custom background image with adjustable opacity.
* **Smooth Parallax Effect:** The scene gently shifts with your mouse cursor using a spring-damper physics model, creating a sense of depth.
* **System Tray Controls & Caffeine Mode ("Keep Awake"):** From the tray icon near the clock, you can tweak evolution speed, aggression, cell size, and effect intensity on the fly, as well as prevent the system from sleeping or turning off the display (indefinitely or on a timer).

## Optimization & Performance

* **Multi-Monitor & VSync Support:** Works seamlessly across multi-display and ultrawide setups, spanning across screen borders with vertical synchronization support.
* **Lightweight Stack:** Built from scratch in C++20 and SFML 3 without heavy third-party engines. All visual effects run on optimized GLSL shaders using GPU vertex buffers (VBO).
* **Low Resource Usage:** A compact application that runs smoothly even on low-end laptops without bogging down your system.
* **Smart Auto-Pause & Power Management:** The simulation pauses completely (dropping CPU/GPU load to 0%) when you launch games, watch fullscreen videos, lock your screen, or put your PC to sleep.
* **State Persistence:** Your cell map is automatically saved when closing the app, entering sleep mode, or rebooting your PC — the simulation picks up right where it left off.
* **100% Offline:** Runs completely locally and requires no internet connection.

---

> *The app runs in demo mode with nearly full functionality. An activation key is granted as a thank-you for any support — more details in the app's "Activation / Info" window.*

> *If you found a bug or have an idea, please write to the **[Issues](https://github.com/pic-00/Syntropy/issues)** section. If possible, attach the log file (`log.txt`). You can find it here:*
> * **Windows:** `%localappdata%/Syntropy/log.txt`
> * **Linux:** `~/.config/Syntropy/log.txt`

<br>
<div align="center"><sub>Syntropy © 2026 pic</sub></div>
