
> [!TIP]
> <sub> [Releases / Info:](https://github.com/pic-00/Syntropy/releases) - Linux v1.5 [25.11.26]<br>
> *🎉 Ta-da! GNOME and KDE Plasma on Wayland!*</sub>

<div align="center">

**English** &nbsp;|&nbsp; [Русский](README.ru.md)

# 🧬SYNTROPY

**Interactive live wallpaper that turns your desktop into a digital ecosystem. It is an evolutionary simulation based on Conway's Game of Life: different cellular factions spawn, mutate, and fight for survival right under your icons.**

<table>
  <tr>
    <td align="center" valign="top" width="320">

[**📥 Download for Windows**](https://github.com/pic-00/Syntropy/releases/download/v1.5/Syntropy.exe)<br>
<sub>**Windows 10**<br>**Windows 11**</sub>

[![VirusTotal](https://img.shields.io/badge/VirusTotal-0%2F71%20Clean-brightgreen?logo=virustotal&style=for-the-badge)](https://www.virustotal.com/gui/file/e66356f3c8f8d3a4ca45012377f17558cd4361bc0a0ab54b79754060fb5a6979)

</td>
    <td align="center" valign="top" width="330">

[**📥 Download for Linux**](https://github.com/pic-00/Syntropy/releases/download/v1.5/Syntropy)<br>
<sub>**Wayland:** KDE Plasma 6 / GNOME 45+<br>**X11:** KDE / GNOME / Cinnamon / LMDE / MATE / Xfce</sub>

[![VirusTotal](https://img.shields.io/badge/VirusTotal-0%2F63%20Clean-brightgreen?logo=virustotal&style=for-the-badge)](https://www.virustotal.com/gui/file/5993409002e391c89f92c69624e6fcae0bcc728e3d6593ef4277b01fc9f51740)

</td>
  </tr>
</table>

<sub>*Portable version. Requires no installation or administrator privileges.*</sub>

</div>

https://github.com/user-attachments/assets/1e7a28b4-d90f-4d1f-bde8-95b4c583ea32
<p align="right">
  <sub>▶️ <a href="https://youtu.be/WU6KwD5nSwY?si=145tZlsEptM37Ume">HD on YouTube ↗</a></sub>
</p>

## Key Features

* **Faction Wars:** Cells divide into independent, color-coded teams. They capture rival territories and fight for dominance in real time.
* **Procedural Mutations:** The engine calculates random mutation chances, generating new species with unique color palettes. No two runs are the same, and patterns never repeat.
* **Shader Effects:** Hardware-accelerated graphics featuring soft bloom, chromatic aberration at the screen edges, vignette, and dynamic light rays.
* **Interactive Spawning:** You can influence the balance of power—click on the desktop to spawn new clusters of glider cells and support your chosen faction.
* **Physics-based Particles:** Cell deaths generate microparticles that smoothly drift across the screen based on the laws of physics.
* **Adaptive Background:** The background color subtly shifts to match the tint of the currently dominant faction.
* **Parallax Effect:** The camera shifts slightly with your cursor movements, creating a subtle 3D depth effect.
* **Tray Control Panel:** Through the system tray icon (next to the clock), you can adjust evolution speed, AI aggression, cell size, grid gaps, effect intensity, etc.

## Optimization & Performance

* **Multi-Monitor Support:** Works seamlessly across multiple displays and ultra-wide screens, wrapping correctly around the screen edges.
* **Lightweight Stack:** Written from scratch in C++20 and SFML 3 without any heavy third-party engines. All visual effects run on custom GLSL shaders.
* **Zero Resource Impact:** Runs smoothly even on low-end laptops without impacting overall system performance.
* **Smart Auto-Pause:** The simulation pauses completely (reducing CPU/GPU load to 0%) whenever you launch games, watch videos, or open full-screen applications.
* **Persistent World:** The app automatically saves the current cell map on exit. The simulation resumes exactly where it left off after a system reboot.
* **100% Offline:** Runs entirely local and requires no internet connection.

---

> *The application runs in demo mode with nearly full functionality. If you enjoy the project and want to support its development, you can get an activation key on **[Boosty](https://boosty.to/pic0)**.*

> *If you found a bug or have an idea, please write to the **[Issues](https://github.com/pic-00/Syntropy/issues)** section. If possible, attach the log file (`log.txt`). You can find it here:*
> * **Windows:** `%localappdata%/Syntropy/log.txt`
> * **Linux:** `~/.config/Syntropy/log.txt`

<br>
<div align="center"><sub>Syntropy © 2026 pic</sub></div>
