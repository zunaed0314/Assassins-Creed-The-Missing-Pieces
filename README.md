# Assassin's Creed: The Missing Pieces

A 2D action-platformer developed in C++ using the iGraphics library. Inspired by the Assassin's Creed universe, the game features five playable levels, enemy soldiers, boss battles, health management, and coin collection.

This repository also documents how the original legacy C++ project was made compatible with **Visual Studio 2026 (Visual Studio 18 Community)** without rewriting the original game.

---

## Table of Contents

1. Project Overview
2. Game Features
3. Technologies Used
4. Project Structure
5. System Requirements
6. Visual Studio 2026 Installation
7. Visual Studio 2026 Compatibility Setup
8. Legacy Library Configuration
9. Building the Project
10. Running the Game
11. Troubleshooting
12. Future Improvements
13. Author
14. License

---

## 1. Project Overview

Assassin's Creed: The Missing Pieces is a C++ game project originally developed using an older iGraphics-based development environment.

The original project relied on legacy graphics libraries and older Microsoft Visual C++ configurations.

The compatibility update allows the project to compile and run using the modern Visual Studio 2026 environment while retaining its original codebase and graphics dependencies.

## 2. Game Features

- Five playable levels.
- Enemy soldiers.
- Boss battles.
- Player health system.
- Coin collection system.
- 2D platforming gameplay.
- Assassin-themed environments and mechanics.

## 3. Technologies Used

| Technology         | Purpose                    |
| ------------------ | -------------------------- |
| C++                | Game programming           |
| Visual Studio 2026 | Development environment    |
| MSVC               | C++ compiler               |
| iGraphics          | 2D graphics framework      |
| OpenGL             | Graphics rendering         |
| GLaux              | Legacy graphics dependency |
| MSBuild            | Project compilation        |

## 4. Project Structure

```text
Assassin_s Creed- The missing pieces/
│
├── main/
│   ├── main.vcxproj
│   ├── iMain.cpp
│   ├── Debug/
│   └── Other source files
│
├── iGraphics.h
├── BitmapLoader.h
├── glaux.h
│
└── Other game assets and dependencies
```

_Note: This is a representative structure. Actual dependency and asset locations may differ._

---

## 5. System Requirements

Before starting, make sure you have:

- Windows 10 or Windows 11.
- Visual Studio 2026 (Visual Studio 18 Community).
- Desktop development with C++ workload.
- MSVC C++ build tools.
- Windows SDK.
- Legacy iGraphics dependencies.
- Required OpenGL libraries.

---

# 6. Visual Studio 2026 Installation

The original project was developed using an older development environment. Therefore, a modern Visual Studio installation must include the necessary C++ compilation tools.

### Step 1: Install Visual Studio 2026

Download Visual Studio Community from:

https://visualstudio.microsoft.com/vs/community/

Install Visual Studio 2026 (Visual Studio 18 Community).

### Step 2: Select the Required Workload

During installation, select:

**Desktop development with C++**

Make sure the following components are available:

- MSVC C++ build tools.
- Windows SDK.
- C++ build tools and libraries.

Install the selected components.

### Step 3: Verify Visual Studio Installation

Open **Developer Command Prompt for Visual Studio 2026**.

Run:

```cmd
cl
```

This checks whether the Microsoft C++ compiler is accessible.

The compiler should display its version information.

The environment used for this project:

| Component     | Version      |
| ------------- | ------------ |
| Visual Studio | 18 Community |
| MSVC Compiler | 19.51        |
| MSVC Toolset  | v145         |

---

# 7. Visual Studio 2026 Compatibility Setup

This section documents the project configuration required to build the older iGraphics-based C++ project using Visual Studio 2026.

### Step 1: Open the Original Project

Navigate to the game project directory.

Open:

```text
main\main.vcxproj
```

You can open the project directly through Visual Studio.

### Step 2: Select the Correct Configuration

In Visual Studio, select the following configuration from the toolbar:

| Setting       | Value |
| ------------- | ----- |
| Configuration | Debug |
| Platform      | Win32 |

**Important:** Use Win32 rather than x64 because the original project and its legacy dependencies were configured for a 32-bit build.

### Step 3: Configure the Platform Toolset

1. Right-click the project in Solution Explorer.
2. Select Properties.
3. Navigate to:

   `Configuration Properties → General`

4. Find **Platform Toolset**.
5. Select:

   `Visual Studio 2026 (v145)`

6. Click Apply.

If the toolset is unavailable, verify that the corresponding MSVC build tools are installed through Visual Studio Installer.

### Step 4: Check the Project Configuration

Before proceeding, verify:

```text
Configuration: Debug
Platform: Win32
Platform Toolset: v145
```

Do not change the architecture to x64 unless the source code and all dependencies are separately ported and configured for 64-bit compilation.

---

# 8. Legacy Library Configuration

The project uses older graphics-related libraries.

These dependencies must remain accessible to the compiler and linker.

### Step 1: Verify Header Files

The project uses legacy headers such as:

```cpp
#include "iGraphics.h"
#include "BitmapLoader.h"
#include "glaux.h"
```

Make sure these files exist in the project or in the configured include directories.

### Step 2: Verify OpenGL Dependencies

The original project uses OpenGL-related libraries.

Check:

`Project Properties → Linker → Input → Additional Dependencies`

Make sure the required original graphics libraries are included.

Depending on the original project configuration, these may include:

```text
opengl32.lib
glu32.lib
```

Retain the existing project dependencies rather than replacing the entire list.

**Important:** GLaux is an obsolete legacy library. Make sure its actual implementation and compatible library files are available. Having only `glaux.h` does not provide the complete dependency.

### Step 3: Add the Legacy C Runtime Compatibility Library

One important compatibility fix used in this project was adding:

```text
legacy_stdio_definitions.lib
```

This library helps resolve compatibility issues involving legacy C runtime function definitions.

To add it:

1. Right-click the project.
2. Select Properties.
3. Navigate to:

   `Configuration Properties → Linker → Input`

4. Find **Additional Dependencies**.
5. Add:

```text
legacy_stdio_definitions.lib
```

6. Preserve all existing dependencies.
7. Click Apply and OK.

This was one of the important fixes that helped resolve the legacy linking issue.

---

# 9. Building the Project

There are two ways to compile the project.

## Method A: Using Visual Studio

1. Open `main.vcxproj`.
2. Select Debug configuration.
3. Select Win32 platform.
4. Verify that the platform toolset is v145.
5. Navigate to:

   `Build → Build Solution`

6. Wait for the compilation process.

If the build succeeds, Visual Studio will generate the executable.

## Method B: Using MSBuild

This method was successfully used to build the project.

### Step 1: Open Developer Command Prompt

Open:

**Developer Command Prompt for Visual Studio 2026**

Do not use an ordinary CMD window unless the Visual Studio build environment has already been configured.

### Step 2: Navigate to the Project Directory

**Terminal:** Developer Command Prompt for Visual Studio 2026

**Location:** Project root directory.

Run:

```cmd
cd /d "D:\Projects\Assassins\Assassin_s Creed- The missing pieces"
```

Replace the path if the project is stored elsewhere.

### Step 3: Compile the Project

**Terminal:** Developer Command Prompt for Visual Studio 2026

**Location:** Project root directory.

Run:

```cmd
msbuild "main\main.vcxproj" /t:Build /p:Configuration=Debug /p:Platform=Win32 /v:minimal
```

Explanation:

| Command                  | Purpose                           |
| ------------------------ | --------------------------------- |
| `msbuild`                | Starts the Microsoft Build Engine |
| `main\main.vcxproj`      | Specifies the project file        |
| `/t:Build`               | Builds the project                |
| `/p:Configuration=Debug` | Uses Debug configuration          |
| `/p:Platform=Win32`      | Builds for 32-bit Windows         |
| `/v:minimal`             | Displays concise build output     |

If the build completes successfully, the executable will be generated.

---

# 10. Running the Game

After a successful build, navigate to the generated executable.

**Expected executable location:**

```text
main\Debug\main.exe
```

### Run from Developer Command Prompt

**Location:** Project root directory.

Execute:

```cmd
"main\Debug\main.exe"
```

Alternatively, open the `main\Debug` directory through File Explorer and double-click `main.exe`.

Make sure the required game assets and runtime dependencies are accessible when launching the executable.

---

# 11. Troubleshooting

### Problem 1: Unresolved External Symbols

If the linker reports unresolved external symbols related to legacy C runtime functions:

1. Open Project Properties.
2. Navigate to Linker → Input.
3. Verify that the following library is included:

```text
legacy_stdio_definitions.lib
```

4. Preserve other existing linker dependencies.
5. Rebuild the project.

### Problem 2: Missing Header Files

If the compiler reports:

```text
fatal error C1083: Cannot open include file
```

Check:

- Whether the required header exists.
- Whether the file is in the correct directory.
- Whether the project's Additional Include Directories are configured correctly.

### Problem 3: Missing Library Files

If the linker reports:

```text
LNK1104: Cannot open file
```

Check:

- Whether the library file exists.
- Whether the correct library directory is configured.
- Whether the library is compatible with Win32.

### Problem 4: Platform Toolset Errors

Verify the following:

```text
Configuration: Debug
Platform: Win32
Platform Toolset: v145
```

Also verify that the corresponding compiler tools are installed.

### Problem 5: Game Builds but Does Not Launch

Check:

- Whether the executable exists.
- Whether all required DLLs are accessible.
- Whether the game assets are in their expected locations.
- Whether the graphics dependencies are correctly installed.
- Whether the application is compatible with the current Windows environment.

---

# 12. Future Improvements

Potential improvements for future versions:

- Improved player animations.
- Enhanced enemy AI.
- Additional levels and environments.
- Better collision detection.
- Improved sound effects and background music.
- Enhanced graphics and visual effects.
- Improved performance and code organization.

---

# 13. Author

**Developer:** [Your Name]

**GitHub:** [Your GitHub Profile]

---

# 14. License

This project is intended for educational and personal development purposes.

Assassin's Creed is a trademark of Ubisoft. This is an independent fan-inspired project and is not affiliated with, endorsed by, or sponsored by Ubisoft.

---

**Developed with C++ | iGraphics | OpenGL | Visual Studio 2026**

**Compatibility:** Successfully built and executed using Visual Studio 2026 (Visual Studio 18 Community), MSVC 19.51, and the Win32 Debug configuration.
