# hyprstretch

A tiny Hyprland plugin that **stretches window contents during resize animations**, picom-style.

Stock Hyprland crops (or edge-extends) the client buffer while a window's size is animating,
so text stays the same size and the window just "reveals" more of itself.
With hyprstretch, the whole buffer is mapped onto the animated box, so the contents
grow and shrink smoothly together with the window.

## How it works

It hooks `Render::IElementRenderer::calculateUVForSurface`. While a window's size
animation is running, the plugin remembers the window's last settled size and shows
the content at that scale, stretched to the animated box (picom-style: content grows
when you enlarge a window and shrinks when you make it smaller). Towards the end of
the animation it eases back to 1:1, so there is no snap. Nothing changes when no
animation is running, and the window open animation is left alone.

## Requirements

- Hyprland **0.57.x** (tested on 0.57.2) with headers (`pkg-config hyprland` must work)
- `g++`, `make`

## Build & load

```bash
git clone https://github.com/walizka/hyprstretch
cd hyprstretch
make
hyprctl plugin load "$PWD/hyprstretch.so"
```

Load on startup (Lua config):

```lua
hl.on("hyprland.start", function()
    hl.exec_cmd("hyprctl plugin load " .. os.getenv("HOME") .. "/hyprstretch/hyprstretch.so")
end)
```

Make sure size changes are animated, e.g.:

```lua
hl.animation({ leaf = "windowsMove", enabled = true, speed = 3.5, bezier = "default" })
hl.config { misc = { animate_manual_resizes = true } }
```

Rebuild after every Hyprland update: the plugin refuses to load if the headers don't match.

## License

MIT
