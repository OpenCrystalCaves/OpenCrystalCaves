/*
https://moddingwiki.shikadi.net/wiki/ProGraphx_Toolbox_tileset_format
*/
#include "spritemgr.h"

#include <filesystem>
#include <format>
#include <fstream>
#include <unordered_map>

#include "constants.h"
#include "logger.h"
#include "misc.h"
#include "occ_math.h"
#include "path.h"
#include "sprite.h"
#include "wchars.h"

#define GFX_FILENAME_FMT "CC{}.GFX"
#define FONT_FILENAME_FMT "CC{}-F{}.MNI"
#define SPL_FILENAME_FMT "CC{}-SPL.MNI"
#define FILLER 2
#define CHAR_STRIDE 50

struct Header
{
  uint8_t count;
  uint8_t width;
  uint8_t height;

  size_t size() const { return count * width * height * 5; }
};

const uint32_t colors[] = {
  0xFF000000,  // "⚫",
  0xFF0000AA,  // "🔵",
  0xFF00AA00,  // "🟢",
  0xFF00AAAA,  // "💧",
  0xFFAA0000,  // "🔴",
  0xFFAA00AA,  // "🟣",
  0xFFAA5500,  // "🟠",
  0xFFAAAAAA,  // "⚪",
  0xFF555555,  // "⬛",
  0xFF5555FF,  // "🟦",
  0xFF55FF55,  // "🟩",
  0xFF55FFFF,  // "🐬",
  0xFFFF5555,  // "🟥",
  0xFFFF55FF,  // "🟪",
  0xFFFFFF55,  // "🟨",
  0xFFFFFFFF,  // "⬜",
};
// Map all light colours to dark, and darks/greys to black
const std::unordered_map<uint32_t, uint32_t> ega_dark = {
  {0xFF000000, 0xFF000000},
  {0xFF555555, 0xFF000000},
  {0xFFAAAAAA, 0xFF000000},
  {0xFFFFFFFF, 0xFFAAAAAA},
  {0xFF0000AA, 0xFF000000},
  {0xFF5555FF, 0xFF0000AA},
  {0xFF00AA00, 0xFF000000},
  {0xFF55FF55, 0xFF00AA00},
  {0xFF00AAAA, 0xFF000000},
  {0xFF55FFFF, 0xFF00AAAA},
  {0xFFAA0000, 0xFF000000},
  {0xFFFF5555, 0xFFAA0000},
  {0xFFAA00AA, 0xFF000000},
  {0xFFFF55FF, 0xFFAA00AA},
  {0xFFAA5500, 0xFF000000},
  {0xFFFFFF55, 0xFFAA5500},
};
// Blue night palette https://lospec.com/palette-list/blue-night
const std::unordered_map<uint32_t, uint32_t> blue_night = {
  {0xFF000000, 0xFF000000},
  {0xFF555555, 0xFF050526},
  {0xFFAAAAAA, 0xFF12073e},
  {0xFFFFFFFF, 0xFF4576a3},
  {0xFF0000AA, 0xFF000000},
  {0xFF5555FF, 0xFF12073e},
  {0xFF00AA00, 0xFF000000},
  {0xFF55FF55, 0xFF201254},
  {0xFF00AAAA, 0xFF000000},
  {0xFF55FFFF, 0xFF241b67},
  {0xFFAA0000, 0xFF000000},
  {0xFFFF5555, 0xFF241b67},
  {0xFFAA00AA, 0xFF000000},
  {0xFFFF55FF, 0xFF242472},
  {0xFFAA5500, 0xFF000000},
  {0xFFFFFF55, 0xFF242472},
};
// Map all non-black colours to white
const std::unordered_map<uint32_t, uint32_t> ega_white = {
  {0xFF000000, 0xFF000000},
  {0xFF555555, 0xFFFFFFFF},
  {0xFFAAAAAA, 0xFFFFFFFF},
  {0xFFFFFFFF, 0xFFFFFFFF},
  {0xFF0000AA, 0xFFFFFFFF},
  {0xFF5555FF, 0xFFFFFFFF},
  {0xFF00AA00, 0xFFFFFFFF},
  {0xFF55FF55, 0xFFFFFFFF},
  {0xFF00AAAA, 0xFFFFFFFF},
  {0xFF55FFFF, 0xFFFFFFFF},
  {0xFFAA0000, 0xFFFFFFFF},
  {0xFFFF5555, 0xFFFFFFFF},
  {0xFFAA00AA, 0xFFFFFFFF},
  {0xFFFF55FF, 0xFFFFFFFF},
  {0xFFAA5500, 0xFFFFFFFF},
  {0xFFFFFF55, 0xFFFFFFFF},
};
// Bright palette (https://lospec.com/palette-list/peelyweelybananyicecreamy + https://lospec.com/palette-list/cherry-blossom-gb)
const std::unordered_map<uint32_t, uint32_t> banana_cherry = {
  {0xFF000000, 0xFF000000},
  {0xFF555555, 0xFFC48533},
  {0xFFAAAAAA, 0xFFE0983A},
  {0xFFFFFFFF, 0xFFFFFFFF},
  {0xFF0000AA, 0xFFE2E298},
  {0xFF5555FF, 0xFFFFD3E1},
  {0xFF00AA00, 0xFFFFFFAA},
  {0xFF55FF55, 0xFFFFFFAA},
  {0xFF00AAAA, 0xFFFFFFD3},
  {0xFF55FFFF, 0xFFFFD3E1},
  {0xFFAA0000, 0xFFFFEFFE},
  {0xFFFF5555, 0xFFFFD3E1},
  {0xFFAA00AA, 0xFFE2C298},
  {0xFFFF55FF, 0xFFFFEFFE},
  {0xFFAA5500, 0xFFE0A659},
  {0xFFFFFF55, 0xFFFFFFE8},
};

int read_sprite_count(std::ifstream& input, const int filler)
{
  Header header;
  int count = 0;
  while (input.read(reinterpret_cast<char*>(&header), sizeof header))
  {
    LOG_DEBUG("Read chunk %d sprites, %d bytes by %d pixels", header.count, header.width, header.height);
    if (header.count != 50)
    {
      // Don't read sprite chunks that are not exactly 50 sprites, they are lies!
      break;
    }
    count += header.count;
    if (header.count > 0)
    {
      count += filler;
    }
    input.seekg(header.size(), std::ios_base::cur);
  }
  input.clear();
  input.seekg(0, std::ios_base::beg);
  return count;
}

std::string load_pixels(const std::filesystem::path& path,
                        const int sprite_w,
                        const int sprite_h,
                        const int stride,
                        const int filler,
                        int& sheet_w,
                        int& sheet_h)
{
  LOG_DEBUG("Reading %s...", path.c_str());
  std::ifstream input{path, std::ios::binary};
  const int count = read_sprite_count(input, filler);
  if (count == 0)
  {
    LOG_CRITICAL("Could not load any sprites!");
    return "";
  }
  sheet_w = stride * sprite_w;
  sheet_h = math::round_up(count * sprite_h / stride, sprite_h);
  std::string all_pixels(sheet_w * sheet_h * sizeof(uint32_t), '\0');
  Header header;
  int index = 0;
  while (input.read(reinterpret_cast<char*>(&header), sizeof header))
  {
    if (header.count == 50)
    {
      std::string pixels(header.size(), '\0');
      input.read(&pixels[0], header.size());
      uint8_t* pp = (uint8_t*)(&pixels[0]);
      for (int c = 0; c < header.count; c++, index++)
      {
        int x_start = (index % stride) * sprite_w;
        int y_start = (index / stride) * sprite_h;
        int x = x_start;
        int y = y_start;
        // Note: deliberately ignoring the header width/height,
        //  and reading our preferred sprite size here... it seems to work
        for (int h = 0; h < sprite_h; h++)
        {
          for (int w = 0; w < sprite_w / 8; w++)
          {
            const uint8_t t_plane = *pp++;
            const uint8_t b_plane = *pp++;
            const uint8_t g_plane = *pp++;
            const uint8_t r_plane = *pp++;
            const uint8_t i_plane = *pp++;
            int pi = 0;
            for (int bit = 7; bit >= 0; bit--, pi++)
            {
              const bool t = (t_plane >> bit) & 1;
              const int pixel_i = x + y * stride * sprite_h;
              if (!t)
              {
                ((uint32_t*)all_pixels.data())[pixel_i] = 0;
              }
              else
              {
                const int b = (b_plane >> bit) & 1;
                const int g = (g_plane >> bit) & 1;
                const int r = (r_plane >> bit) & 1;
                const int i = (i_plane >> bit) & 1;
                const int color_index = (i << 3) | (r << 2) | (g << 1) | b;
                ((uint32_t*)all_pixels.data())[pixel_i] = colors[color_index];
              }
              x++;
              if (x == x_start + sprite_w)
              {
                y++;
                x = x_start;
              }
            }
          }
        }
      }
      index += filler;
    }
  }
  // Post processing (only for main sprites, not font sprites)
  if (count > 50)
  {
    // For stars, replace blacks with transparent
    for (int sprite = static_cast<int>(Sprite::SPRITE_STARS_1); sprite <= static_cast<int>(Sprite::SPRITE_STARS_6); sprite++)
    {
      const int x_start = (sprite % stride) * sprite_w;
      const int y_start = (sprite / stride) * sprite_h;
      for (int y = 0; y < sprite_h; y++)
      {
        for (int x = 0; x < sprite_w; x++)
        {
          const int pixel_i = x + x_start + (y + y_start) * stride * sprite_h;
          uint32_t* pixel = &((uint32_t*)all_pixels.data())[pixel_i];
          if (*pixel == colors[0])
          {
            *pixel = 0;
          }
        }
      }
    }
    // For horizon lamps/mountains, cut out the background by comparing it against the horizon sprite
    const auto horizon_sprites = {
      Sprite::SPRITE_HORIZON_LAMP, Sprite::SPRITE_HORIZON_1, Sprite::SPRITE_HORIZON_2, Sprite::SPRITE_HORIZON_3, Sprite::SPRITE_HORIZON_4};
    for (const auto& horizon_sprite : horizon_sprites)
    {
      const int bg_x_start = (static_cast<int>(Sprite::SPRITE_HORIZON) % stride) * sprite_w;
      const int bg_y_start = (static_cast<int>(Sprite::SPRITE_HORIZON) / stride) * sprite_h;
      const int h_x_start = (static_cast<int>(horizon_sprite) % stride) * sprite_w;
      const int h_y_start = (static_cast<int>(horizon_sprite) / stride) * sprite_h;
      for (int y = 0; y < sprite_h; y++)
      {
        for (int x = 0; x < sprite_w; x++)
        {
          const int bg_pixel_i = x + bg_x_start + (y + bg_y_start) * stride * sprite_h;
          const int h_pixel_i = x + h_x_start + (y + h_y_start) * stride * sprite_h;
          const uint32_t bg_pixel = ((uint32_t*)all_pixels.data())[bg_pixel_i];
          uint32_t* h_pixel = &((uint32_t*)all_pixels.data())[h_pixel_i];
          if (*h_pixel == bg_pixel)
          {
            *h_pixel = 0;
          }
        }
      }
    }
  }
  return all_pixels;
}

std::string swap_pixels(const std::string& in, const std::unordered_map<uint32_t, uint32_t>& mapping)
{
  // Palette swap pixels
  std::string out(in.length(), '\0');
  for (int i = 0; i < static_cast<int>(in.length()) / static_cast<int>(sizeof(uint32_t)); i++)
  {
    const uint32_t pixel_in = reinterpret_cast<const uint32_t*>(in.data())[i];
    uint32_t* pixel_out = &reinterpret_cast<uint32_t*>(out.data())[i];
    const int a = pixel_in & 0xff000000;
    const auto mapped = mapping.find(pixel_in);
    if (a == 0 || mapped == mapping.end())
    {
      *pixel_out = 0;
    }
    else
    {
      *pixel_out = mapped->second;
    }
  }
  return out;
}

std::unique_ptr<Surface> load_surface(const std::filesystem::path& path,
                                      Window& window,
                                      const int sprite_w,
                                      const int sprite_h,
                                      const int stride,
                                      const int filler)
{
  if (path.empty())
  {
    LOG_CRITICAL("Could not find game data!");
    return nullptr;
  }
  int sheet_w = 0, sheet_h = 0;
  const auto one_pixels = load_pixels(path, sprite_w, sprite_h, stride, filler, sheet_w, sheet_h);
  if (one_pixels.empty())
  {
    return nullptr;
  }
  // Duplicate the pixels and recolour/map them
  // The surfaces are now stacked vertically:
  // - normal
  // - EGA dark
  // - EGA white
  // - Blue Night
  // - Banana Cherry
  const auto all_pixels = one_pixels + swap_pixels(one_pixels, ega_dark) + swap_pixels(one_pixels, ega_white) +
    swap_pixels(one_pixels, blue_night) + swap_pixels(one_pixels, banana_cherry);
  sheet_h *= 5;
  auto surface = Surface::from_pixels(sheet_w, sheet_h, (uint32_t*)all_pixels.data(), window);
  if (!surface)
  {
    LOG_CRITICAL("Could not load '%s'", path.c_str());
  }
  return surface;
}

std::unique_ptr<Surface> load_tiles(Window& window, const int episode)
{
  // Load tileset
  const auto path = get_data_path(std::format(GFX_FILENAME_FMT, episode));
  return load_surface(path, window, SPRITE_W, SPRITE_H, SPRITE_STRIDE, FILLER);
}

bool try_load_char_pixels(const std::filesystem::path& path, std::string& all_pixels, int& all_sheet_w, int& all_sheet_h)
{
  if (path.empty())
  {
    return false;
  }
  int sheet_w, sheet_h;
  const auto pixels = load_pixels(path, CHAR_W, CHAR_H, CHAR_STRIDE, 0, sheet_w, sheet_h);
  if (pixels.empty())
  {
    return false;
  }
  all_pixels += pixels;
  all_sheet_w = sheet_w;
  all_sheet_h += sheet_h;
  return true;
}

std::unique_ptr<Surface> load_chars(Window& window, const int episode)
{
  // Load fonts/characters
  std::string all_pixels = "";
  int all_sheet_w = 0;
  int all_sheet_h = 0;
  for (int i = 1;; i++)
  {
    const auto path = get_data_path(std::format(FONT_FILENAME_FMT, episode, i));
    if (!try_load_char_pixels(path, all_pixels, all_sheet_w, all_sheet_h))
    {
      break;
    }
  }
  const auto spl_path = get_data_path(std::format(SPL_FILENAME_FMT, episode));
  try_load_char_pixels(spl_path, all_pixels, all_sheet_w, all_sheet_h);
  if (all_pixels.empty())
  {
    LOG_CRITICAL("Could not load font files");
    return nullptr;
  }
  auto surface = Surface::from_pixels(all_sheet_w, all_sheet_h, (uint32_t*)all_pixels.data(), window);
  if (!surface)
  {
    LOG_CRITICAL("Could not load font surface");
  }
  return surface;
}

bool SpriteManager::load_tilesets(Window& window, const int episode)
{
  if (!sprite_surface_)
  {
    sprite_surface_ = load_tiles(window, episode);
    if (!sprite_surface_)
    {
      return false;
    }
  }
  if (!char_surface_)
  {
    char_surface_ = load_chars(window, episode);
    if (!char_surface_)
    {
      return false;
    }
  }
  if (other_surfaces_.empty())
  {
    const std::vector<std::string> names = {
      "key_left",
      "key_right",
      "key_x",
      "key_z",
      "icon_walk",
      "icon_jump",
      "icon_fire",
      "cones",
      "light_recoil_sign",
      "heavy_recoil_sign",
      "kilroy_sign",
      "winners_sign",
    };
    for (const auto& name : names)
    {
      const auto path = get_data_path("../" + name + ".png");
      auto surface = Surface::from_image(path, window);
      if (!surface)
      {
        return false;
      }
      other_surfaces_[name] = std::move(surface);
    }
  }

  return true;
}

bool SpriteManager::reset_episode(Window& window, const int episode)
{
  sprite_surface_.reset();
  char_surface_.reset();
  return load_tilesets(window, episode);
}

const Surface* SpriteManager::get_surface() const
{
  return sprite_surface_.get();
}

geometry::Rectangle SpriteManager::get_rect_for_tile(const int sprite) const
{
  return {(sprite % (sprite_surface_->width() / SPRITE_W)) * SPRITE_W,
          (sprite / (sprite_surface_->width() / SPRITE_H)) * SPRITE_H,
          SPRITE_W,
          SPRITE_H};
}

void SpriteManager::render_tile(const int sprite,
                                const geometry::Position& pos,
                                const geometry::Position camera_position,
                                const Color color) const
{
  if (sprite == static_cast<int>(Sprite::SPRITE_CONES))
  {
    render_other("cones", pos, camera_position);
    return;
  }
  if (remaster)
  {
    // Show remaster signs; render whole sign, ignore subsequent sign tiles
    switch (sprite)
    {
      case static_cast<int>(Sprite::SPRITE_KILROY_1):
        render_sign("kilroy_sign", kilroy_sign_index_, pos, camera_position);
        return;
      case static_cast<int>(Sprite::SPRITE_WINNERS_1):
        render_sign("winners_sign", winners_sign_index_, pos, camera_position);
        return;
      case static_cast<int>(Sprite::SPRITE_KILROY_2):
        render_sign("kilroy_sign", kilroy_sign_index_, pos - geometry::Position{SPRITE_W, 0}, camera_position);
        return;
      case static_cast<int>(Sprite::SPRITE_WINNERS_2):
        render_sign("winners_sign", winners_sign_index_, pos - geometry::Position{SPRITE_W, 0}, camera_position);
        return;
      case static_cast<int>(Sprite::SPRITE_WINNERS_3):
        render_sign("winners_sign", winners_sign_index_, pos - geometry::Position{SPRITE_W * 2, 0}, camera_position);
        return;
      default:
        break;
    }
  }

  // Use alternate sprites for remaster gfx
  const int sprite_remaster = remaster && sprite >= SPRITE_TOTAL ? sprite + SPRITE_TOTAL * 2 : sprite;
  const auto src_rect = get_rect_for_tile(sprite_remaster);
  const geometry::Rectangle dest_rect{pos.x() - camera_position.x(), pos.y() - camera_position.y(), SPRITE_W, SPRITE_H};
  get_surface()->blit_surface(src_rect, dest_rect, false, color);
}

const Surface* SpriteManager::get_char_surface() const
{
  return char_surface_.get();
}

geometry::Rectangle SpriteManager::get_rect_for_char(const wchar_t ch) const
{
  int idx = char_map.find(L' ')->second;
  if (auto search = char_map.find(ch); search != char_map.end())
  {
    idx = search->second;
  }
  return get_rect_for_icon(idx);
}

geometry::Position SpriteManager::render_text(const std::wstring& text, const geometry::Position& pos, const Color tint) const
{
  int x = pos.x();
  int y = pos.y();
  for (const auto& ch : text)
  {
    if (ch == L'\n')
    {
      x = pos.x();
      y += CHAR_H;
    }
    else
    {
      const auto src_rect = get_rect_for_char(ch);
      const geometry::Rectangle dest_rect{x, y, CHAR_W, CHAR_H};
      get_char_surface()->blit_surface(src_rect, dest_rect, false, tint);
      x += CHAR_W;
    }
  }
  return Vector<int>(x, y);
}

void SpriteManager::render_other(const std::string& name, const geometry::Position& pos, const geometry::Position camera_position) const
{
  const auto it = other_surfaces_.find(name);
  if (it == other_surfaces_.end())
  {
    return;
  }
  const auto surface = it->second.get();
  const geometry::Rectangle dest_rect{pos.x() - camera_position.x(), pos.y() - camera_position.y(), surface->width(), surface->height()};
  surface->blit_surface({0, 0, surface->width(), surface->height()}, dest_rect);
}

void SpriteManager::render_sign(const std::string& name,
                                const int i,
                                const geometry::Position& pos,
                                const geometry::Position camera_position) const
{
  const auto it = other_surfaces_.find(name);
  if (it == other_surfaces_.end())
  {
    return;
  }
  const auto surface = it->second.get();
  const geometry::Rectangle src_rect{0, i * 16, surface->width(), 16};
  const geometry::Rectangle dest_rect{pos.x() - camera_position.x(), pos.y() - camera_position.y(), surface->width(), 16};
  surface->blit_surface(src_rect, dest_rect);
}

geometry::Rectangle SpriteManager::get_rect_for_number(const char ch) const
{
  return get_rect_for_icon(ch - '0' + static_cast<int>(Icon::ICON_0));
}

geometry::Position SpriteManager::render_number(const int num, const geometry::Position& pos) const
{
  const auto text = std::to_string(num);
  // Numbers are right-aligned
  int x = pos.x() - CHAR_W;
  // Iterate in reverse due to right align
  for (auto it = text.crbegin(); it != text.crend(); ++it)
  {
    const auto src_rect = get_rect_for_number(*it);
    const geometry::Rectangle dest_rect{x, pos.y(), CHAR_W, CHAR_H};
    get_char_surface()->blit_surface(src_rect, dest_rect);
    x -= CHAR_W;
  }
  return Vector<int>(x, pos.y());
}

geometry::Rectangle SpriteManager::get_rect_for_icon(const int idx) const
{
  return {(idx % (char_surface_->width() / CHAR_W)) * CHAR_W, (idx / (char_surface_->width() / CHAR_H)) * CHAR_H, CHAR_W, CHAR_H};
}

void SpriteManager::render_icon(const Icon icon, const geometry::Position& pos, const bool flip, const Color tint) const
{
  const auto src_rect = get_rect_for_icon(static_cast<int>(icon));
  const geometry::Rectangle dest_rect{pos.x(), pos.y(), CHAR_W, CHAR_H};
  get_char_surface()->blit_surface(src_rect, dest_rect, flip, tint);
}
