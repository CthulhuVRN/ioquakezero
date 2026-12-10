<p align="center">
  <img src="misc/ioquakezero-banner.gif" width="100%" alt="ioquakezero">
</p>

<p align="center">
  <b>Español</b> · <a href="#english">English</a>
</p>

<p align="center">
  <a href="https://github.com/foressssst/ioquakezero/releases/latest"><img src="https://img.shields.io/github/v/release/foressssst/ioquakezero?label=versi%C3%B3n&color=4073FF" alt="Última versión"></a>
  <a href="https://github.com/foressssst/ioquakezero/releases"><img src="https://img.shields.io/github/v/release/foressssst/ioquakezero?include_prereleases&label=preview&color=F5A623" alt="Última preview"></a>
  <a href="https://github.com/foressssst/ioquakezero/releases"><img src="https://img.shields.io/github/downloads/foressssst/ioquakezero/total?label=descargas&color=4073FF" alt="Descargas"></a>
  <a href="https://github.com/foressssst/ioquakezero/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/foressssst/ioquakezero/build.yml?branch=main&label=build" alt="Build"></a>
  <a href="COPYING.txt"><img src="https://img.shields.io/badge/licencia-GPL--2.0-4073FF" alt="Licencia GPL-2.0"></a>
  <a href="https://discord.gg/JKDWykm2Jy"><img src="https://img.shields.io/badge/discord-Quake%20Club-5865F2?logo=discord&logoColor=white" alt="Discord"></a>
</p>

<p align="center">
  <a href="https://github.com/foressssst/ioquakezero/releases/latest"><b>Descargar</b></a>
  &nbsp;·&nbsp;
  <a href="https://discord.gg/JKDWykm2Jy"><b>Discord</b></a>
  &nbsp;·&nbsp;
  <a href="https://quakeclub.com"><b>Quake Club</b></a>
</p>

ioquakezero es una implementación de código abierto de Quake Live, desarrollada por el equipo de [Quake Club](https://quakeclub.com). Reproduce la última versión original del juego (build 1069) sobre el motor [ioquake3](https://ioquake3.org/), incorporando mejoras propias sin perder compatibilidad con el juego original.

El proyecto toma como punto de partida el trabajo de [Thomas Jones](https://github.com/tjone270/ioquakelive), cuya implementación sirvió de base e inspiración para continuar su desarrollo.

## Requisitos

**Necesitas tener [Quake Live](https://store.steampowered.com/app/282440/Quake_Live/) comprado en Steam.** ioquakezero no incluye ni distribuye ningún archivo de Quake Live: funciona únicamente con el archivo `pak00.pk3` de tu propia copia legítima del juego, y sin él no puede iniciarse. Quake Live y todos sus archivos son propiedad de id Software.

## Cómo jugar

1. Descarga el instalador correspondiente a tu sistema operativo. Todos los enlaces apuntan directamente a la última versión estable.

   | Sistema | Instalador |
   | --- | --- |
   | Windows (x64) | [`ioquakezero-setup-windows-x64.exe`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-windows-x64.exe) |
   | Windows (ARM64) | [`ioquakezero-setup-windows-arm64.exe`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-windows-arm64.exe) |
   | Linux (x86_64) | [`ioquakezero-setup-linux-x86_64.tar.gz`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-linux-x86_64.tar.gz) |
   | Linux (ARM64) | [`ioquakezero-setup-linux-arm64.tar.gz`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-linux-arm64.tar.gz) |
   | macOS (Apple Silicon) | [`ioquakezero-setup-macos.zip`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-macos.zip) |
   | macOS (Intel) | [`ioquakezero-setup-macos-x86_64.zip`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-macos-x86_64.zip) |

2. Abre el instalador, selecciona la carpeta donde quieres instalar el juego y pulsa Instalar.
3. Sigue los pasos de instalación. El launcher buscará automáticamente tu instalación de Quake Live y te dará la opción de importar tu configuración, HUD y demos. También podrás crear un acceso directo en el escritorio.

Una vez instalado, abre siempre el juego desde el launcher, ya que este se encarga de mantenerlo actualizado.

En Windows y Linux, el launcher iniciará el juego con Vulkan si tu equipo es compatible. De lo contrario, utilizará OpenGL. En macOS se utilizará OpenGL.

Si el launcher no encuentra tu instalación de Quake Live, puedes seleccionar manualmente el archivo `pak00.pk3`.

Si tienes dudas o algún problema, en el [Discord de Quake Club](https://discord.gg/JKDWykm2Jy) encontrarás una guía de instalación paso a paso y un canal dedicado al soporte de ioquakezero.

## Si el antivirus lo bloquea

ioquakezero es un proyecto relativamente nuevo y sus ejecutables aún no cuentan con una firma digital, por lo que el navegador o Microsoft Defender pueden marcar algunas versiones como sospechosas.

El código fuente es público y cada versión se compila directamente en GitHub desde este repositorio. Por ello, recomendamos descargar ioquakezero únicamente desde nuestra sección de [Releases](https://github.com/foressssst/ioquakezero/releases).

Antes de continuar ante una advertencia de seguridad, comprueba la procedencia del instalador siguiendo las instrucciones de la sección «Cómo se publica cada versión».

Si Microsoft Defender detecta algún archivo como una amenaza, revisa el detalle de la detección en el historial de protección de Windows. Ante cualquier duda, puedes consultarnos en nuestro canal de soporte de Discord.

## Características

- Compatibilidad con OpenGL, OpenGL 2 y Vulkan.
- Soporte para NVIDIA Reflex y AMD Anti-Lag 2 en Vulkan.
- Carga de recursos en varios hilos y FPS desbloqueados.
- Mejoras en el reproductor de demos.
- Launcher propio que facilita la instalación y mantiene el juego actualizado en Windows, Linux y macOS.
- Integración con Quake Club.

## Cómo se publica cada versión

- Todas las versiones de ioquakezero se compilan mediante [GitHub Actions](https://github.com/foressssst/ioquakezero/actions), directamente desde el código fuente de este repositorio y en entornos de compilación limpios. Cada push a `main` y cada pull request contra `main` compila Linux (x86_64 y arm64), Windows (x64 y ARM64) y macOS (arm64 y x86_64).
- Una ejecución manual permite elegir qué sistemas compilar con las opciones `linux`, `windows`, `macos` y `publish`, todas activadas por defecto, y exige seleccionar al menos uno de los tres sistemas. Si `publish` está activo, la ejecución publica en `v${PRODUCT_VERSION}` todo lo que se haya compilado; basta con que se produzca al menos un motor.
- Si una plataforma falla, no bloquea a las demás: se publican los artefactos que sí se compilaron. Los punteros `launcher/release-latest.json` y `launcher/release-beta.json` solo avanzan cuando el `files.txt` versionado de la versión contiene los seis zips de motor, es decir, cuando la versión está completa; una versión parcial publica sus instaladores y sus archivos versionados en R2, pero mantiene los punteros anteriores, de modo que las instalaciones existentes no pasan a una versión que no incluye su plataforma.
- Una publicación posterior de la misma versión añade las plataformas nuevas sin eliminar las que ya estaban listadas, siempre que la etiqueta `v${PRODUCT_VERSION}` apunte al mismo commit; si la etiqueta apunta a otro commit, la publicación falla.
- Los enlaces `releases/latest/download/...` de la sección «Cómo jugar» apuntan siempre a la última versión estable publicada. Si una versión estable se publica incompleta, esos enlaces pueden devolver 404 hasta que la versión esté completa.
- macOS se publica como dos aplicaciones independientes, `ioquakelive-macos-arm64.zip` e `ioquakelive-macos-x86_64.zip`, cada una con SDL3 y MoltenVK incluidos.
- Los instaladores cuentan con una certificación de procedencia de GitHub que permite verificar de qué compilación provienen. Puedes comprobarlo utilizando [GitHub CLI](https://cli.github.com/):

  ```bash
  gh attestation verify ioquakezero-setup-windows-x64.exe -R foressssst/ioquakezero
  ```

- El launcher verifica la integridad de cada archivo del juego que descarga mediante SHA-256 antes de instalarlo.
- ioquakezero no distribuye los archivos originales de Quake Live. Utiliza el archivo `pak00.pk3` de tu instalación de Steam, sin modificarla.
- El juego y el launcher se conectan a GitHub y Cloudflare para consultar y descargar nuevas versiones, y a [quakeclub.com](https://quakeclub.com) para mostrar servidores, partidas, perfiles, demos y noticias.

## Compilar desde el código fuente

El repositorio utiliza submódulos de Git para SDL3, curl, libogg, libvorbis, opus, opusfile y FFmpeg. Para clonar el repositorio junto con sus dependencias, ejecuta:

```bash
git clone --recursive https://github.com/foressssst/ioquakezero.git
```

Si ya tienes el repositorio clonado, puedes descargar o actualizar los submódulos con:

```bash
git submodule update --init --recursive
```

Para ejecutar el juego una vez compilado necesitarás el archivo `pak00.pk3` de tu instalación de Quake Live. Si el juego no lo encuentra automáticamente en Steam, cópialo a la carpeta `baseq3` junto al ejecutable.

### Windows

Necesitas Visual Studio 2026 o sus Build Tools, con la carga de trabajo «Desarrollo para el escritorio con C++».

La instalación de [NASM](https://www.nasm.us/) es opcional. Si se encuentra instalado en su carpeta por defecto, se optimizará la carga de imágenes JPEG.

Los videos del Training Center se reproducen mediante FFmpeg. Para compilarlo necesitas MSYS2 con los paquetes `make` y `diffutils` instalados. Antes de compilar el juego, ejecuta `powershell -ExecutionPolicy Bypass -File code\tools\Build-FFmpeg.ps1` (agrega `-Platform ARM64` si estás compilando para ARM64).

Este paso es opcional. Si decides omitirlo, podrás compilar y ejecutar el juego con normalidad, pero los videos del Training Center no estarán disponibles.

Desde la Developer PowerShell de Visual Studio, ejecuta:

```powershell
msbuild misc\msvc\ioquakelive.sln /p:Configuration=Release /p:Platform=x64 /m
```

Los binarios se generan en `build\Release\x64\`.

Para compilar en ARM64 también necesitas el componente de MSVC para ARM64, disponible desde el instalador de Visual Studio. En este caso, primero debes compilar SDL3 y luego la solución del juego:

```powershell
powershell -ExecutionPolicy Bypass -File code\tools\Build-SDL3.ps1
msbuild misc\msvc\ioquakelive.sln /p:Configuration=Release /p:Platform=ARM64 /m
```

Los binarios se generan en `build\Release\arm64\`.

### Linux

Instala las dependencias que utilizamos en nuestro entorno de compilación de Ubuntu 22.04:

```bash
sudo apt-get install -y build-essential git zip pkg-config cmake ninja-build nasm \
  libfreetype-dev libogg-dev libvorbis-dev \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev \
  libxss-dev libxtst-dev libxkbcommon-dev libwayland-dev libdecor-0-dev \
  libegl1-mesa-dev libgl1-mesa-dev libgles2-mesa-dev libdrm-dev libgbm-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev libibus-1.0-dev
```

Antes de compilar el juego, compila FFmpeg para habilitar la reproducción de los videos del Training Center:

```bash
sh code/tools/build-ffmpeg.sh code/libs/ffmpeg/linux-x86_64 --enable-pic
```

Si estás compilando para ARM64, reemplaza `linux-x86_64` por `linux-arm64`.

Primero compila SDL3 desde su submódulo y luego el juego:

```bash
cmake -S code/SDL3 -B build/SDL3 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$PWD/sdl3-local" -DCMAKE_INSTALL_LIBDIR=lib \
  -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF
cmake --build build/SDL3
cmake --install build/SDL3

PKG_CONFIG_PATH="$PWD/sdl3-local/lib/pkgconfig" make release -j"$(nproc)"
cp -L sdl3-local/lib/libSDL3.so.0 build/release-linux-x86_64/
```

Los binarios se generan en `build/release-linux-x86_64/`.

En ARM64, la carpeta de salida es `build/release-linux-arm64/`. Recuerda utilizar esta misma ruta en el comando `cp`.

### macOS

Necesitas las herramientas de línea de comandos de Xcode y [Homebrew](https://brew.sh/).

Antes de compilar el juego, compila FFmpeg para habilitar la reproducción de los videos del Training Center:

```bash
sh code/tools/build-ffmpeg.sh code/libs/ffmpeg/darwin-arm64 --extra-cflags=-mmacosx-version-min=11.0 --extra-ldflags=-mmacosx-version-min=11.0
```

Para equipos con Apple Silicon:

```bash
brew install cmake pkgconf freetype libogg libvorbis

cmake -S code/SDL3 -B build/SDL3 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DCMAKE_INSTALL_PREFIX="$PWD/sdl3-local" \
  -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF
cmake --build build/SDL3 -j"$(sysctl -n hw.logicalcpu)"
cmake --install build/SDL3

PKG_CONFIG_PATH="$PWD/sdl3-local/lib/pkgconfig" make release USE_LOCAL_HEADERS=0 ARCH=arm64 -j"$(sysctl -n hw.logicalcpu)"
```

Para equipos Mac con procesador Intel, reemplaza `arm64` por `x86_64` en todos los comandos y agrega `MACOSX_VERSION_MIN=11.0` al comando `make`.

Los binarios se generan en `build/release-darwin-arm64/` o `build/release-darwin-x86_64/`, dependiendo de la arquitectura.

El pipeline genera dos aplicaciones `.app` independientes, una por arquitectura, cada una con SDL3 y MoltenVK incluidos. Los artefactos publicados son `ioquakelive-macos-arm64.zip` e `ioquakelive-macos-x86_64.zip`.

Los comandos de compilación y empaquetado de cada plataforma están en [`build.yml`](.github/workflows/build.yml). El workflow [`macos-intel.yml`](.github/workflows/macos-intel.yml) es solo una herramienta manual de recuperación para reparar o añadir el asset Intel de una versión ya publicada; el camino normal de publicación es `build.yml`.

El launcher se desarrolla en un repositorio privado independiente y se distribuye junto con las versiones oficiales de ioquakezero. El código fuente del juego sigue siendo público.

### Estructura del repositorio

| Carpeta | Contenido |
| --- | --- |
| `code/client`, `code/server`, `code/qcommon` | Código del motor |
| `code/cgame`, `code/game`, `code/ui` | Módulos del juego |
| `code/renderergl1`, `code/renderergl2`, `code/renderervk` | Renderers OpenGL, OpenGL 2 y Vulkan |
| `content/pak01` | Archivos propios de ioquakezero incluidos en `pak01.pk3` |
| `misc/msvc` | Solución de Visual Studio |
| `.github/workflows` | Procesos de compilación y publicación de nuevas versiones |

## Reportar errores

Si encuentras algún error, puedes reportarlo desde la sección de [Issues](https://github.com/foressssst/ioquakezero/issues) de este repositorio o en nuestro canal de soporte en el [Discord de Quake Club](https://discord.gg/JKDWykm2Jy).

En lo posible, indica qué versión de ioquakezero estás utilizando, tu sistema operativo, el renderer y los pasos para reproducir el error.

¿Quieres contribuir al proyecto? Consulta nuestra [guía para colaborar](.github/CONTRIBUTING.md).

## Colaboradores

<table>
  <tr>
    <td align="center"><a href="https://github.com/scryd1ke"><img src="https://github.com/scryd1ke.png?size=128" width="64" alt=""><br><sub><b>scryd1ke</b></sub></a></td>
    <td align="center"><a href="https://github.com/Splicho"><img src="https://github.com/Splicho.png?size=128" width="64" alt=""><br><sub><b>Splicho</b></sub></a></td>
    <td align="center"><a href="https://github.com/mmranni"><img src="https://github.com/mmranni.png?size=128" width="64" alt=""><br><sub><b>mmranni</b></sub></a></td>
    <td align="center"><a href="https://github.com/bvillarroelr"><img src="https://github.com/bvillarroelr.png?size=128" width="64" alt=""><br><sub><b>bvillarroelr</b></sub></a></td>
    <td align="center"><a href="https://github.com/pabtorreso"><img src="https://github.com/pabtorreso.png?size=128" width="64" alt=""><br><sub><b>pabtorreso</b></sub></a></td>
    <td align="center"><a href="https://github.com/firebotQL"><img src="https://github.com/firebotQL.png?size=128" width="64" alt=""><br><sub><b>firebotQL</b></sub></a></td>
    <td align="center"><a href="https://github.com/d1zulya"><img src="https://github.com/d1zulya.png?size=128" width="64" alt=""><br><sub><b>d1zulya</b></sub></a></td>
    <td align="center"><a href="https://github.com/mstshambler"><img src="https://github.com/mstshambler.png?size=128" width="64" alt=""><br><sub><b>mstshambler</b></sub></a></td>
    <td align="center"><a href="https://github.com/maddvillain03"><img src="https://github.com/maddvillain03.png?size=128" width="64" alt=""><br><sub><b>maddvillain03</b></sub></a></td>
    <td align="center"><a href="https://github.com/sesencheg"><img src="https://github.com/sesencheg.png?size=128" width="64" alt=""><br><sub><b>sesencheg</b></sub></a></td>
  </tr>
</table>

## Créditos y licencia

Este proyecto también se basa en el trabajo de otros desarrolladores y proyectos de código abierto:

- [ioquakelive de Thomas Jones](https://github.com/tjone270/ioquakelive)
- [ioquake3](https://github.com/ioquake/ioq3)
- [Quake3e](https://github.com/ec-/Quake3e)
- [CPMA](https://playmorepromode.com/)

Quake Live y sus recursos pertenecen a id Software. El código fuente de ioquakezero se distribuye bajo la licencia GPL v2.

<a id="english"></a>

<details>
<summary><b>English</b></summary>

ioquakezero is an open-source implementation of Quake Live, developed by the [Quake Club](https://quakeclub.com) team. It reproduces the last original version of the game (build 1069) on the [ioquake3](https://ioquake3.org/) engine, adding its own improvements without losing compatibility with the original game.

The project builds on the work of [Thomas Jones](https://github.com/tjone270/ioquakelive), whose implementation served as the foundation and inspiration for its continued development.

## Requirements

**You need to own [Quake Live](https://store.steampowered.com/app/282440/Quake_Live/) on Steam.** ioquakezero does not include or distribute any Quake Live files: it only works with the `pak00.pk3` file from your own legitimate copy of the game, and it cannot start without it. Quake Live and all of its files are the property of id Software.

## How to play

1. Download the installer for your operating system. All links point directly to the latest stable version.

   | System | Installer |
   | --- | --- |
   | Windows (x64) | [`ioquakezero-setup-windows-x64.exe`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-windows-x64.exe) |
   | Windows (ARM64) | [`ioquakezero-setup-windows-arm64.exe`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-windows-arm64.exe) |
   | Linux (x86_64) | [`ioquakezero-setup-linux-x86_64.tar.gz`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-linux-x86_64.tar.gz) |
   | Linux (ARM64) | [`ioquakezero-setup-linux-arm64.tar.gz`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-linux-arm64.tar.gz) |
   | macOS (Apple Silicon) | [`ioquakezero-setup-macos.zip`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-macos.zip) |
   | macOS (Intel) | [`ioquakezero-setup-macos-x86_64.zip`](https://github.com/foressssst/ioquakezero/releases/latest/download/ioquakezero-setup-macos-x86_64.zip) |

2. Open the installer, choose the folder where you want to install the game and press Install.
3. Follow the setup steps. The launcher will automatically look for your Quake Live installation and offer to import your config, HUD and demos. You can also create a desktop shortcut.

Once installed, always start the game from the launcher, since it keeps the game up to date.

On Windows and Linux, the launcher starts the game with Vulkan if your computer supports it, and with OpenGL otherwise. On macOS it uses OpenGL.

If the launcher can't find your Quake Live installation, you can select the `pak00.pk3` file manually.

If you have questions or run into a problem, the [Quake Club Discord](https://discord.gg/JKDWykm2Jy) has a step-by-step installation guide and a support channel for ioquakezero.

## If your antivirus blocks it

ioquakezero is a fairly new project and its executables are not digitally signed yet, so your browser or Microsoft Defender may flag some versions as suspicious.

The source code is public and every version is built on GitHub straight from this repository. That's why we recommend downloading ioquakezero only from our [Releases](https://github.com/foressssst/ioquakezero/releases) page.

Before going past a security warning, check where the installer comes from by following the steps in "How each version is published".

If Microsoft Defender flags a file as a threat, check the details of the detection in the Windows protection history. If in doubt, ask us in our support channel on Discord.

## Features

- OpenGL, OpenGL 2 and Vulkan support.
- NVIDIA Reflex and AMD Anti-Lag 2 support on Vulkan.
- Multithreaded asset loading and unlocked FPS.
- Demo player improvements.
- Its own launcher that makes installing easy and keeps the game up to date on Windows, Linux and macOS.
- Quake Club integration.

## How each version is published

- Every version of ioquakezero is built with [GitHub Actions](https://github.com/foressssst/ioquakezero/actions), straight from the source code in this repository and in clean build environments. Every push to `main` and every pull request against `main` builds Linux (x86_64 and arm64), Windows (x64 and ARM64), and macOS (arm64 and x86_64).
- A manual run lets you choose which systems to build with the `linux`, `windows`, `macos`, and `publish` options, all enabled by default, and requires at least one of the three systems. When `publish` is enabled, the run publishes everything it built at `v${PRODUCT_VERSION}`; one engine is enough.
- A failed platform does not block the others: the artifacts that did build are published. The `launcher/release-latest.json` and `launcher/release-beta.json` pointers advance only when the version's `files.txt` lists all six engine zips — that is, when the release is complete. A partial release publishes its installers and its versioned R2 files, but keeps the previous pointers, so existing installs are not moved to a version that lacks their platform.
- A later publish for the same version adds the new platforms without removing the ones already listed, provided the `v${PRODUCT_VERSION}` tag points at the same commit; if the tag points at another commit, the publish fails.
- The `releases/latest/download/...` links in "How to play" always target the latest stable release. If a stable release is published incomplete, those links can return 404 until the version is complete.
- macOS is published as two separate apps, `ioquakelive-macos-arm64.zip` and `ioquakelive-macos-x86_64.zip`, each with SDL3 and MoltenVK embedded.
- The installers come with a GitHub provenance attestation that lets you verify which build they come from. You can check it with [GitHub CLI](https://cli.github.com/):

  ```bash
  gh attestation verify ioquakezero-setup-windows-x64.exe -R foressssst/ioquakezero
  ```

- The launcher verifies every game file it downloads with SHA-256 before installing it.
- ioquakezero does not distribute the original Quake Live files. It uses the `pak00.pk3` file from your Steam installation, without modifying it.
- The game and the launcher connect to GitHub and Cloudflare to check for and download new versions, and to [quakeclub.com](https://quakeclub.com) to show servers, matches, profiles, demos and news.

## Building from source

The repository uses Git submodules for SDL3, curl, libogg, libvorbis, opus, opusfile, and FFmpeg. To clone the repository along with its dependencies, run:

```bash
git clone --recursive https://github.com/foressssst/ioquakezero.git
```

If you have already cloned the repository, you can download or update the submodules with:

```bash
git submodule update --init --recursive
```

To run the game once it's built you need the `pak00.pk3` file from your Quake Live installation. If the game doesn't find it in Steam automatically, copy it to the `baseq3` folder next to the executable.

### Windows

You need Visual Studio 2026 or its Build Tools, with the "Desktop development with C++" workload.

Installing [NASM](https://www.nasm.us/) is optional. If it's installed in its default folder, JPEG image loading is optimized.

Training Center videos are played using FFmpeg. To build it, you need MSYS2 with the `make` and `diffutils` packages installed. Before building the game, run `powershell -ExecutionPolicy Bypass -File code\tools\Build-FFmpeg.ps1` (add `-Platform ARM64` when building for ARM64).

This step is optional. If skipped, the game will still build and run normally, but Training Center videos will not be available.

From the Visual Studio Developer PowerShell, run:

```powershell
msbuild misc\msvc\ioquakelive.sln /p:Configuration=Release /p:Platform=x64 /m
```

The binaries are placed in `build\Release\x64\`.

To build for ARM64 you also need the MSVC ARM64 component, available from the Visual Studio installer. In this case, build SDL3 first and then the game solution:

```powershell
powershell -ExecutionPolicy Bypass -File code\tools\Build-SDL3.ps1
msbuild misc\msvc\ioquakelive.sln /p:Configuration=Release /p:Platform=ARM64 /m
```

The binaries are placed in `build\Release\arm64\`.

### Linux

Install the dependencies we use in our Ubuntu 22.04 build environment:

```bash
sudo apt-get install -y build-essential git zip pkg-config cmake ninja-build nasm \
  libfreetype-dev libogg-dev libvorbis-dev \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev \
  libxss-dev libxtst-dev libxkbcommon-dev libwayland-dev libdecor-0-dev \
  libegl1-mesa-dev libgl1-mesa-dev libgles2-mesa-dev libdrm-dev libgbm-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev libibus-1.0-dev
```

Before building the game, build FFmpeg to enable Training Center video playback:

```bash
sh code/tools/build-ffmpeg.sh code/libs/ffmpeg/linux-x86_64 --enable-pic
```

When building for ARM64, replace `linux-x86_64` with `linux-arm64`.

Build SDL3 from its submodule first, then the game:

```bash
cmake -S code/SDL3 -B build/SDL3 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$PWD/sdl3-local" -DCMAKE_INSTALL_LIBDIR=lib \
  -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF
cmake --build build/SDL3
cmake --install build/SDL3

PKG_CONFIG_PATH="$PWD/sdl3-local/lib/pkgconfig" make release -j"$(nproc)"
cp -L sdl3-local/lib/libSDL3.so.0 build/release-linux-x86_64/
```

The binaries are placed in `build/release-linux-x86_64/`.

On ARM64, the output folder is `build/release-linux-arm64/`. Remember to use that same path in the `cp` command.

### macOS

You need the Xcode command line tools and [Homebrew](https://brew.sh/).

Before building the game, build FFmpeg to enable Training Center video playback:

```bash
sh code/tools/build-ffmpeg.sh code/libs/ffmpeg/darwin-arm64 --extra-cflags=-mmacosx-version-min=11.0 --extra-ldflags=-mmacosx-version-min=11.0
```

For Apple Silicon computers:

```bash
brew install cmake pkgconf freetype libogg libvorbis

cmake -S code/SDL3 -B build/SDL3 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DCMAKE_INSTALL_PREFIX="$PWD/sdl3-local" \
  -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF
cmake --build build/SDL3 -j"$(sysctl -n hw.logicalcpu)"
cmake --install build/SDL3

PKG_CONFIG_PATH="$PWD/sdl3-local/lib/pkgconfig" make release USE_LOCAL_HEADERS=0 ARCH=arm64 -j"$(sysctl -n hw.logicalcpu)"
```

For Macs with an Intel processor, replace `arm64` with `x86_64` in every command and add `MACOSX_VERSION_MIN=11.0` to the `make` command.

The binaries are placed in `build/release-darwin-arm64/` or `build/release-darwin-x86_64/`, depending on the architecture.

The pipeline builds two separate `.app` bundles, one per architecture, each with SDL3 and MoltenVK embedded. The published assets are `ioquakelive-macos-arm64.zip` and `ioquakelive-macos-x86_64.zip`.

Platform-specific build and packaging commands are available in [`build.yml`](.github/workflows/build.yml). [`macos-intel.yml`](.github/workflows/macos-intel.yml) is only a manual recovery tool for repairing or adding the Intel asset of an already-published release; the normal publishing path is `build.yml`.

The launcher is developed in a separate private repository and distributed with official ioquakezero releases. The game's source code remains public.

### Repository layout

| Folder | Contents |
| --- | --- |
| `code/client`, `code/server`, `code/qcommon` | Engine code |
| `code/cgame`, `code/game`, `code/ui` | Game modules |
| `code/renderergl1`, `code/renderergl2`, `code/renderervk` | OpenGL, OpenGL 2 and Vulkan renderers |
| `content/pak01` | ioquakezero's own files, packed into `pak01.pk3` |
| `misc/msvc` | Visual Studio solution |
| `.github/workflows` | Build and release workflows |

## Reporting bugs

If you find a bug, you can report it in the [Issues](https://github.com/foressssst/ioquakezero/issues) section of this repository or in our support channel on the [Quake Club Discord](https://discord.gg/JKDWykm2Jy).

If possible, include the ioquakezero version you're using, your operating system, the renderer and the steps to reproduce the bug.

Want to contribute to the project? Check out our [contributing guidelines](.github/CONTRIBUTING.md).

## Contributors

<table>
  <tr>
    <td align="center"><a href="https://github.com/scryd1ke"><img src="https://github.com/scryd1ke.png?size=128" width="64" alt=""><br><sub><b>scryd1ke</b></sub></a></td>
    <td align="center"><a href="https://github.com/Splicho"><img src="https://github.com/Splicho.png?size=128" width="64" alt=""><br><sub><b>Splicho</b></sub></a></td>
    <td align="center"><a href="https://github.com/mmranni"><img src="https://github.com/mmranni.png?size=128" width="64" alt=""><br><sub><b>mmranni</b></sub></a></td>
    <td align="center"><a href="https://github.com/bvillarroelr"><img src="https://github.com/bvillarroelr.png?size=128" width="64" alt=""><br><sub><b>bvillarroelr</b></sub></a></td>
    <td align="center"><a href="https://github.com/pabtorreso"><img src="https://github.com/pabtorreso.png?size=128" width="64" alt=""><br><sub><b>pabtorreso</b></sub></a></td>
    <td align="center"><a href="https://github.com/firebotQL"><img src="https://github.com/firebotQL.png?size=128" width="64" alt=""><br><sub><b>firebotQL</b></sub></a></td>
    <td align="center"><a href="https://github.com/d1zulya"><img src="https://github.com/d1zulya.png?size=128" width="64" alt=""><br><sub><b>d1zulya</b></sub></a></td>
    <td align="center"><a href="https://github.com/mstshambler"><img src="https://github.com/mstshambler.png?size=128" width="64" alt=""><br><sub><b>mstshambler</b></sub></a></td>
    <td align="center"><a href="https://github.com/maddvillain03"><img src="https://github.com/maddvillain03.png?size=128" width="64" alt=""><br><sub><b>maddvillain03</b></sub></a></td>
    <td align="center"><a href="https://github.com/sesencheg"><img src="https://github.com/sesencheg.png?size=128" width="64" alt=""><br><sub><b>sesencheg</b></sub></a></td>
  </tr>
</table>

## Credits and license

This project also builds on the work of other developers and open-source projects:

- [ioquakelive by Thomas Jones](https://github.com/tjone270/ioquakelive)
- [ioquake3](https://github.com/ioquake/ioq3)
- [Quake3e](https://github.com/ec-/Quake3e)
- [CPMA](https://playmorepromode.com/)

Quake Live and its assets belong to id Software. The ioquakezero source code is distributed under the GPL v2 license.

</details>
