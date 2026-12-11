
# Building on Windows

This software can be built using Visual Studio 2022 and Qt 6.12

## Required Software

### Visual Studio Community 2022
- https://visualstudio.microsoft.com/ja/vs/
- During the installation, make sure to select all the Visual C++ packages.

### CMake
- https://cmake.org/download/
- This will be used to create the `MSVC 2022` project file (3.22 or later).

### Qt
- https://www.qt.io/download-open-source/
- Qt is a cross-platform GUI framework.
- Install Qt 6.12 (6.12.1 or later) with the Qt Online Installer. Select the following components:
  - MSVC 2022 64-bit
  - Qt Image Formats, under Additional Libraries (needed to load TIFF, TGA, WebP and other images)
- XDTS Viewer uses the WinTab API for pen tablet input. The official Qt 6 supports switching to it, so no customized Qt is needed.

## Acquiring the Source Code
- Note: You can also perform these next commands with Github for Desktop client.
- Clone the base repository.
- Throughout the explanation `$xdts_viewer` will represent the root for the base repository.
- The source code is UTF-8 without BOM. The CMake settings tell Visual Studio so (`/utf-8`).

### Using CMake to Create a Visual Studio Project
- Launch CMake
- In `Where is the source code`, navigate to `$xdts_viewer/sources`
- In `Where to build the binaries`, navigate to `$xdts_viewer/build`
  - Or to wherever you usually build to.
  - If the build directory is in the git repository, be sure to add the directory to .gitignore
  - If the build directory is different from the one above, be sure to change to the specified directory where appropriate below.
- Click on Configure and select the version of Visual Studio you are using.
  - If Qt was installed to a directory other than the default, and the error Specify QTDIR properly appears, navigate to the `QTDIR` install folder and specify the path to `msvc2022_64`. Rerun Configure.
  - If red lines appear in the bottom box, you can safely ignore them.
- Click Generate
- Should the CMakeLists.txt file change, such as during automatic build cleanup, there is no need to rerun CMake.

## Building
- Open `$xdts_viewer/build/xdts_viewer.sln` and change to `Debug` or `Release` in the top bar.
- Compile the build.
- The output will be in the corresponding folder in `$xdts_viewer/build/`

## Running the Program
### Setting Up the Program's Path
1. Copy the entire contents of `$xdts_viewer/build/Release` to an appropriate folder.

1. Open a Command Prompt and navigate to `QTDIR/bin`. Run the Qt program `windeployqt.exe` with the path for `xdts_viewer.exe` as an argument. (Another way to do this is navigate to the exe that was created in your Release folder and drag and drop the IwaWarper.exe on top of the windeployqt.exe This will automatically generate the QT files and folders you will need.)
    - The necessary Qt library files should be in the same folder as `xdts_viewer.exe`
  
### Copying the resource folder

- Copy the entire folder `$xdts_viewer/xdts_viewer_resources` to the same folder as `xdts_viewer.exe`. This folder contains various settings, translation files, exposure sheet templates, etc. which are necessary for the software to work.

### Running
`xdts_viewer.exe` can now be run.  Congratulations!

## Creating Translation Files
Qt translation files are generated first from the source code to .ts files, then from .ts files to a .qm file.  These files can be created in Visual Studio if the `translation_` project and `Build translation_??? only` (`translation_???`のみをビルド) is used.  These files are not created in the default `Build Project Solution`.
