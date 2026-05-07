# Going Ball 3D 🎮

A 3D "Going Ball" game built in **C++ with OpenGL** as the core rendering engine.

## 🎯 Gameplay

- Roll a ball forward along a procedurally-generated 3D track
- **Dodge** red obstacles and **avoid** falling off the edges
- **Collect** gold coins to increase your score
- The track features straight paths, slight curves, and gaps

## 🕹️ Controls

| Key | Action |
|-----|--------|
| `A` / `←` | Move left |
| `D` / `→` | Move right |
| `W` / `↑` | Speed up |
| `S` / `↓` | Slow down |
| `ENTER` | Start game (from menu) |
| `R` | Restart (from game over) |
| `ESC` | Return to menu / Quit |

## 🏗️ Technology Stack

| Library | Purpose |
|---------|---------|
| **OpenGL 3.3 Core** | Core 3D rendering engine |
| **GLFW 3** | Window management & keyboard input |
| **GLEW** | OpenGL function loader |
| **GLM** | Mathematics (vectors, matrices, transforms) |
| **FreeType 2** | TrueType font rasterization for UI text |
| **SDL2_mixer** | Background music & sound effects (.mp3/.wav) |

## 📦 Prerequisites

Install dependencies via [Homebrew](https://brew.sh/):

```bash
brew install glfw glew glm freetype sdl2 sdl2_mixer
```

## 🔨 Build & Run

```bash
# Create build directory
mkdir build && cd build

# Generate build files
cmake ..

# Compile
make -j$(sysctl -n hw.ncpu)

# Run the game
./GoingBall3D
```

## 🎵 Audio Files (Optional)

Place your audio files in the `assets/audio/` directory:

| File | Format | Purpose |
|------|--------|---------|
| `bgm.mp3` or `bgm.wav` | MP3/WAV | Background music (loops) |
| `coin.wav` | WAV | Coin collection sound effect |
| `hit.wav` | WAV | Obstacle collision sound effect |
| `gameover.wav` | WAV | Game over sound effect |

The game runs perfectly without audio files — it will simply be silent.

## 🏗️ Project Structure

```
src/
├── main.cpp              # Entry point, GLFW window, game loop
├── game.h / game.cpp     # Game state machine & orchestrator
├── shader.h              # Shader loading/compilation utility
├── camera.h              # Third-person follow camera
├── ball.h / ball.cpp     # Ball entity (UV sphere mesh + physics)
├── track.h / track.cpp   # Track segments, obstacles, collectibles
├── text_renderer.h/.cpp  # FreeType-based text rendering
└── audio_manager.h/.cpp  # SDL2_mixer audio wrapper

shaders/
├── object.vert / object.frag  # Blinn-Phong 3D lighting
├── text.vert / text.frag      # 2D text overlay
└── sky.vert / sky.frag        # Gradient sky background
```

## 📐 Technical Details

### Rendering Pipeline
1. **Clear** color + depth buffers
2. **Sky pass** — fullscreen gradient triangle (depth write disabled)
3. **Scene pass** — Blinn-Phong lit geometry (track, obstacles, coins, ball)
4. **UI pass** — orthographic text overlay (depth test disabled, alpha blending)

### Collision Detection
- **Ball vs Track Edge**: Check if ball XZ position is within any segment bounds
- **Ball vs Obstacle**: Sphere–AABB intersection (clamp sphere center to box, check distance)
- **Ball vs Collectible**: Sphere–sphere distance test
- **Ball vs Gap**: No segment found → apply gravity → game over when Y < threshold

### Mesh Generation
- **Ball**: Procedural UV-sphere (32 sectors × 16 stacks)
- **Track/Obstacles**: Unit cube (36 vertices with normals), scaled per-instance
- **Coins**: Small sphere, scaled flat + rotated for coin appearance
