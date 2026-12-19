/*
 * ppu.hpp
 * - code for all direct graphics handling using SDL
 * - is the bridge between the gb vram and the sdl surface
 */

#include "../../include/ppu/ppu.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_pixels.h>
#include <SDL2/SDL_stdinc.h>
#include <SDL2/SDL_surface.h>
#include <SDL2/SDL_video.h>
#include <sys/types.h>

constexpr int DIV_FACTOR{1};

SDL_Surface *PPU::GetSurface() const { return SDL_GetWindowSurface(SDLWindow); }

Uint32 PPU::MapColorToSDL(Palette::Colors color, SDL_PixelFormat *format) {
  switch (color) {
  case Palette::WHITE:
    return SDL_MapRGBA(format, 224, 248, 208, 255);
  case Palette::LIGHT_GRAY:
    return SDL_MapRGBA(format, 136, 192, 112, 255);
  case Palette::DARK_GRAY:
    return SDL_MapRGBA(format, 52, 104, 86, 255);
  case Palette::BLACK:
    return SDL_MapRGBA(format, 8, 24, 32, 255);
  default:
    return SDL_MapRGBA(format, 255, 0, 255, 255);
  }
}

void PPU::SetPixel(Uint32 color) {
  for (int dx{0}; dx < SCALE; dx++) {
    for (int dy{0}; dy < SCALE; dy++) {
      Uint8 *pixelPtr = (Uint8 *)GetSurface()->pixels +
                        (ly * SCALE + dy) * GetSurface()->pitch +
                        (lx * SCALE + dx) * GetSurface()->format->BytesPerPixel;
      *(Uint32 *)pixelPtr = color;
    }
  }
}

PPU::PPU(Opts *cli_, MMU *mmu_)
    : cli{cli_}, mmu{mmu_},
      SDLWindow{SDL_CreateWindow("ppGB Window", SDL_WINDOWPOS_CENTERED,
                                 SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, 0)},
      pixel_fifo{mmu_, lx}, ly{mmu->ly()} {};

void PPU::ppu_step() {
  // HACK: for wayland to show window
  GetSurface();

  ticks++;

  switch (ppu_state) {
  case MODE2_OAM_SCAN: {
    // 2 ticks per object, 40 objects
    if (ticks == (80 / DIV_FACTOR)) {
      pixel_fifo.sprite_store.clear();
      if (mmu->lcdc.areObjEnabled()) {
        if (pixel_fifo.sprite_store.size() < 10) {
          for (const Object &sprite : mmu->OAM) {
            // YPos is given by required ly + 16
            if ((pixel_fifo.sprite_store.size() < 10) &&
                (sprite.GetXPostition() > 0) &&
                (sprite.GetYPostition() <= ly + 16) &&
                (sprite.GetYPostition() + mmu->lcdc.ObjSize() > ly + 16)) {
              pixel_fifo.sprite_store.push_back(sprite);
            }
          }
        }
      }
      lx = 0;
      pixel_fifo.start_fifo();
      if (ly == mmu->wy())
        pixel_fifo.wy_triggered = true;
      ppu_state = MODE3_PIXEL_TRANSFER;
      mmu->stat.SetPPUMode(3);
    }
  } break;
  case MODE3_PIXEL_TRANSFER:
    pixel_fifo.fifo_step();
    if (pixel_fifo.windowStarts()) {
      pixel_fifo.start_window();
      break;
    }
    // don't pop if fifo has less than 8 pixels
    if (pixel_fifo.fifo.size() <= 8) {
      break;
    }

    // scrolled off pixels, each dropped pixel takes one tick
    // dropped before checking sprites so that sprites are only pushed once
    if (pixel_fifo.drop_pixels) {
      pixel_fifo.drop_pixels--;
      pixel_fifo.fifo.pop();
      break;
    }

    // check for sprites on current scanline (sprite store populated by PPU)
    // TODO: fix dmg-acid2 left mole (lower x sprite in overlapping regions)
    if (mmu->lcdc.areObjEnabled()) {
      for (const auto &s : pixel_fifo.sprite_store) {
        if (s.GetXPostition() == lx + 8) {
          pixel_fifo.push_sprite(s);
          ticks += 6;
          break; // first sprite only
        }
      }
    }

    if (!pixel_fifo.fifo.empty()) {
      Pixel px = pixel_fifo.fifo.front();
      pixel_fifo.fifo.pop();

      // finish sprites that began before the window did
      if (!pixel_fifo.sprite_carry.empty()) {
        if (pixel_fifo.sprite_carry.front().layer == TILE::OBJECT &&
            px.layer != TILE::OBJECT)
          px = pixel_fifo.sprite_carry.front();
        pixel_fifo.sprite_carry.pop();
      }

      SetPixel(MapColorToSDL(px.color, GetSurface()->format));
      lx++;
    }
    // HBLANK is entered after each row of pixels has been rendered
    if (lx == 160) {
      ppu_state = MODE0_HBLANK;
      mmu->stat.SetPPUMode(0);
    }
    break;
  case MODE0_HBLANK:
    if (ticks >= (456 / DIV_FACTOR)) {
      ticks = 0;
      // only lines where the window was actually drawn advance its counter
      if (pixel_fifo.window_active) {
        pixel_fifo.window_line++;
      }
      ly++;
      // VBLANK is entered after an entire frame has been rendered
      if (ly == 144) {
        ppu_state = MODE1_VBLANK;
        mmu->stat.SetPPUMode(1);
        mmu->interrupt_flag.ReqVBLANK();
      } else {
        ppu_state = MODE2_OAM_SCAN;
        mmu->stat.SetPPUMode(2);
      }
    }
    break;
  case MODE1_VBLANK:
    if (ticks >= (456 / DIV_FACTOR)) {
      ticks = 0;
      ly++;
      // wait 10 more rows before moving to next frame
      if (ly == 153) {
        ly = 0;
        mmu->stat.SetPPUMode(2);
        // reset window line counter
        pixel_fifo.window_line = 0;
        pixel_fifo.wy_triggered = false;
        ppu_state = MODE2_OAM_SCAN;
      }
    }
    break;
  }

  // set ly==lyc
  if (ly == mmu->lyc()) {
    mmu->stat.SetLYEqualLYC();
  } else {
    mmu->stat.ResetLYEqualLYC();
  }

  // req stat if needed
  bool statline{mmu->stat.getStatline()};
  if (statline && !prev_statline)
    mmu->interrupt_flag.ReqLCD();
  prev_statline = statline;
}

void PPU::Update() { SDL_UpdateWindowSurface(SDLWindow); }

// TODO: add debug levels
void PPU::print_debug() const {
  printf("ie: %4x, if: %4x\n", mmu->read_byte(0xffff), mmu->read_byte(0xff0f));

  printf("lyc: %d, ly: %d, lx: %d\n", mmu->lyc(), ly, lx);
  printf("scy: %d, scx: %d\n", mmu->scy(), mmu->scx());
  printf("wy: %d, wx: %d\n", mmu->wy(), mmu->wx());
  printf("lcdc = %4x\n", mmu->read_byte(0xff40));
  printf("stat = %4x\n", mmu->read_byte(0xff41));
  if (ppu_state == MODE0_HBLANK) {
    printf("state: hblank\n");
  } else if (ppu_state == MODE1_VBLANK) {
    printf("state: vblank\n");
  } else if (ppu_state == MODE2_OAM_SCAN) {
    printf("state: oam scan\n");
  } else {
    printf("state: pixel transfer\n");
  }
}
