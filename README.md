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

* **Faction Wars:** Independent cell populations with distinct color palettes conquer rival territories and battle for dominance in real time.
* **Spontaneous Mutations:** The engine generates random mutations, spawning new species with unique hues — no two simulations are ever the same.
* **Shader Graphics:** Hardware-accelerated visual effects including inertial glow, chromatic aberration, vignette, dynamic light rays, gravitational shockwaves, and digital noise when cells die.
* **Interactive Spawning:** Influence the balance of power — click anywhere on your desktop to spawn new colonies, trigger shockwaves, and help your chosen faction.
* **Particle Physics:** Cell birth and death emit clouds of microparticles that scatter from shockwaves and drift smoothly with air drag.
* **Adaptive Background & Custom Backdrops:** The background dynamically shifts to match the leading faction's color, or you can load any custom image (including pasting directly from the clipboard via `Ctrl+V`) and adjust its opacity.
* **Smooth Parallax:** The scene shifts gently with subtle inertia following your cursor, adding depth to your desktop.
* **Tray Controls & «Keep Awake» Mode:** Adjust simulation speed, aggression, cell size, and effect intensity on the fly from the system tray. You can also prevent your PC from sleeping or turning off the display (indefinitely or on a timer).

## Optimization & Performance

* **Multi-Monitor Support:** Works seamlessly across multi-display setups and ultrawide monitors.
* **Clean & Fast Stack:** Built from scratch in C++20 and SFML 3 without heavy game engines. All graphics are rendered using optimized GLSL shaders and vertex buffer objects (VBO).
* **Minimal Resource Usage:** A compact, lightweight executable that runs smoothly even on low-end laptops without bogging down background processes.
* **Smart Auto-Pause:** The simulation automatically pauses and stops consuming resources when you launch games, watch fullscreen videos, lock your screen, or put your PC to sleep.
* **World State Persistence:** Your cell map is saved automatically on exit, reboot, or sleep — resuming from the exact same state when you return.
* **100% Offline:** Runs completely locally and requires no internet connection.

## Minimum Requirements

* **OS:** Windows 10/11 or Linux (64-bit, X11 / Wayland).
* **CPU:** Processor with **SSE4.2** support (1st-gen Intel Core i3/i5/i7, AMD FX / Ryzen, or newer).
* **Graphics:** Any dedicated or integrated GPU supporting **OpenGL 3.0+** (Intel HD Graphics 2000+, NVIDIA GeForce 8000+, AMD Radeon HD 2000+, or newer).
* **Memory:** ~200 MB free RAM and ~15 MB of disk space.

---

> *The app runs in demo mode with nearly full functionality. An activation key is granted as a thank-you for any support — more details in the app's "Activation / Info" window.*

> *If you found a bug or have an idea, please write to the **[Issues](https://github.com/pic-00/Syntropy/issues)** section. If possible, attach the log file (`log.txt`). You can find it here:*
> * **Windows:** `%localappdata%/Syntropy/log.txt`
> * **Linux:** `~/.config/Syntropy/log.txt`

<br>
<div align="center"><sub>Syntropy © 2026 pic</sub></div>
