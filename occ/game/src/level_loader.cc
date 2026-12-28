#include "level_loader.h"

#include <cstdio>
#include <fstream>
#include <unordered_set>
#include <utility>

#include "game.h"
#include "level.h"
#include "logger.h"

namespace LevelLoader
{

// https://moddingwiki.shikadi.net/wiki/Crystal_Caves_Map_Format

struct EpisodeDef
{
  std::unordered_set<LevelId> completedLevels;
  const Sprite blockColors[static_cast<int>(LevelId::NUM_LEVELS)];
  const std::tuple<Sprite, geometry::Size, int> levelBGs[static_cast<int>(LevelId::NUM_LEVELS)];
  const Sprite bump_platforms[static_cast<int>(LevelId::NUM_LEVELS)];
  const int levelRows[static_cast<int>(LevelId::NUM_LEVELS)];
  // For levels with 23 rows, whether the extra row comes after (true) or before (false)
  const bool extraRowBelow[static_cast<int>(LevelId::NUM_LEVELS)];
  const Sprite platforms[static_cast<int>(LevelId::NUM_LEVELS)];
  const Sprite crystal_sprite;
};

static const std::array<EpisodeDef, 3> episodes{{
  {{
     LevelId::LEVEL_1,
     LevelId::LEVEL_2,
     LevelId::LEVEL_3,
     LevelId::LEVEL_4,
     LevelId::LEVEL_5,
     LevelId::LEVEL_6,
     LevelId::LEVEL_7,
     LevelId::LEVEL_8,
     LevelId::LEVEL_9,
     LevelId::LEVEL_10,
     LevelId::LEVEL_11,
     LevelId::LEVEL_12,
     LevelId::LEVEL_13,
     LevelId::LEVEL_14,
     LevelId::LEVEL_15,
     LevelId::LEVEL_16,
   },
   {
     // Intro 1-2
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     // Main
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     // 1-8
     Sprite::SPRITE_BLOCK_BROWN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     Sprite::SPRITE_BLOCK_BLUE_NW,
     // 9-16
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     Sprite::SPRITE_BLOCK_BLUE_NW,
     Sprite::SPRITE_BLOCK_BLUE_NW,
     Sprite::SPRITE_BLOCK_GREEN_NW,
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     Sprite::SPRITE_BLOCK_METAL_NW,
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
   },
   {
     // intro
     {Sprite::SPRITE_STARS_1, {6, 1}, 0},
     // finale
     {Sprite::SPRITE_STARS_1, {6, 1}, 0},
     // main
     {Sprite::SPRITE_ROCKS_1, {2, 2}, 0},
     // 1-8
     {Sprite::SPRITE_HEX_ROCKS_1, {4, 2}, 1},
     {Sprite::SPRITE_VERTICAL_WALL_1, {2, 2}, 0},
     {Sprite::SPRITE_COBBLE_1, {2, 2}, 0},
     {Sprite::SPRITE_RED_PANEL_1, {2, 2}, 0},
     {Sprite::SPRITE_PEBBLE_WALL_1, {2, 2}, 0},
     {Sprite::SPRITE_DARK_STONE_1, {3, 2}, 1},
     {Sprite::SPRITE_DIAMOND_WALL_1, {2, 2}, 0},
     {Sprite::SPRITE_COLUMN_AND_KNOB_1, {2, 2}, 0},
     // 9-16
     {Sprite::SPRITE_GREEN_SCAFFOLD_1, {3, 2}, 1},
     {Sprite::SPRITE_WOOD_WALL_1, {4, 2}, 1},
     {Sprite::SPRITE_GREY_STONE_1, {2, 2}, 0},
     {Sprite::SPRITE_RED_RECT_1, {4, 2}, 1},
     {Sprite::SPRITE_BRICK_1, {2, 2}, 0},
     {Sprite::SPRITE_RED_SCAFFOLD_1, {4, 2}, 1},
     {Sprite::SPRITE_METAL_BARS_1, {2, 2}, 0},
     {Sprite::SPRITE_BLUE_DIAMOND_1, {2, 2}, 0},
   },
   {
     // Intro 1-2
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     // Main
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     // 1-8
     Sprite::SPRITE_BUMP_PLATFORM_RED_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_RED_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_GREEN_L,
     // 9-16
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_GREEN_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
   },
   {
     // intro
     5,
     // finale
     6,
     // main
     25,
     // 1-8
     24,
     24,
     24,
     24,
     24,
     24,
     23,
     23,
     // 9-16
     24,
     24,
     24,
     24,
     24,
     23,
     24,
     24,
   },
   {
     // intro
     false,
     // finale
     false,
     // main
     false,
     // 1-8
     false,
     false,
     false,
     false,
     false,
     false,
     false,
     false,
     // 9-16
     false,
     false,
     false,
     false,
     false,
     false,
     false,
     false,
   },
   {
     // Intro 1-2
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     // Main
     Sprite::SPRITE_PLATFORM_BLUE,
     // 1-8
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_RED,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_RED,
     Sprite::SPRITE_PLATFORM_GREEN,
     // 9-16
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_GREEN,
     Sprite::SPRITE_PLATFORM_GREEN,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_GREEN,
     Sprite::SPRITE_PLATFORM_RED,
     Sprite::SPRITE_PLATFORM_BLUE,
   },
   Sprite::SPRITE_CRYSTAL_1_R},
  {{LevelId::LEVEL_1, LevelId::LEVEL_2, LevelId::LEVEL_3, LevelId::LEVEL_4, LevelId::LEVEL_5},
   {
     // Intro 1-2
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     // Main
     Sprite::SPRITE_BLOCK_PEBBLE_NW,
     // 1-8
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_PINK_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     // 9-16
     Sprite::SPRITE_BLOCK_BLUE_NW,
     Sprite::SPRITE_BLOCK_BROWN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_PINK_NW,
     Sprite::SPRITE_BLOCK_BROWN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
     Sprite::SPRITE_BLOCK_CYAN_NW,
   },
   {
     // intro
     {Sprite::SPRITE_STARS_1, {6, 1}, 0},
     // finale
     {Sprite::SPRITE_STARS_1, {6, 1}, 0},
     // main
     {Sprite::SPRITE_ROCKS_1, {2, 2}, 0},
     // 1-8
     {Sprite::SPRITE_DIAMOND_WALL_1, {2, 2}, 0},
     {Sprite::SPRITE_BLUE_TILE_1, {2, 2}, 0},
     {Sprite::SPRITE_RED_RECT_1, {4, 2}, 1},
     {Sprite::SPRITE_DARK_STONE_1, {3, 2}, 1},
     {Sprite::SPRITE_PEBBLE_WALL_1, {2, 2}, 0},
     {Sprite::SPRITE_WOOD_WALL_1, {4, 2}, 1},
     {Sprite::SPRITE_PEBBLE_WALL_1, {2, 2}, 0},
     {Sprite::SPRITE_COLUMN_AND_KNOB_1, {2, 2}, 0},
     // 9-16
     {Sprite::SPRITE_GREY_STONE_1, {2, 2}, 0},
     {Sprite::SPRITE_METAL_BARS_1, {2, 2}, 0},
     {Sprite::SPRITE_VERTICAL_WALL_1, {2, 2}, 0},
     {Sprite::SPRITE_GREEN_SCAFFOLD_1, {3, 2}, 1},
     {Sprite::SPRITE_WOOD_WALL_1, {4, 2}, 1},
     {Sprite::SPRITE_BLUE_DIAMOND_1, {2, 2}, 0},
     {Sprite::SPRITE_RED_PANEL_1, {2, 2}, 0},
     {Sprite::SPRITE_BRICK_1, {2, 2}, 0},
   },
   {
     // Intro 1-2
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     // Main
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     // 1-8
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_RED_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     // 9-16
     Sprite::SPRITE_BUMP_PLATFORM_GREEN_L,
     Sprite::SPRITE_BUMP_PLATFORM_GREEN_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_GREEN_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
     Sprite::SPRITE_BUMP_PLATFORM_BLUE_L,
   },
   {
     // intro
     5,
     // finale
     6,
     // main
     25,
     // 1-8
     24,
     25,
     24,
     23,
     23,
     24,
     23,
     23,
     // 9-16
     24,
     24,
     24,
     24,
     24,
     23,
     24,
     23,
   },
   {
     // intro
     false,
     // finale
     false,
     // main
     false,
     // 1-8
     false,
     false,
     false,
     true,
     false,
     false,
     false,
     false,
     // 9-16
     false,
     false,
     false,
     false,
     false,
     false,
     false,
     false,
   },
   {
     // Intro 1-2
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     // Main
     Sprite::SPRITE_PLATFORM_BLUE,
     // 1-8
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_BLUE,
     // 9-16
     Sprite::SPRITE_PLATFORM_GREEN,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_RED,
     Sprite::SPRITE_PLATFORM_RED,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_RED,
     Sprite::SPRITE_PLATFORM_BLUE,
     Sprite::SPRITE_PLATFORM_GREEN,
   },
   Sprite::SPRITE_CRYSTAL_2_R},
  {{}, {}, {}},
}};

constexpr int levelLoc = 0x8CE0;
const std::string emptyRow(40, ' ');
std::vector<Sprite> STARS{
  // The sprite with the bright star (3) seems to be less common...
  Sprite::SPRITE_STARS_1, Sprite::SPRITE_STARS_1, Sprite::SPRITE_STARS_1, Sprite::SPRITE_STARS_1, Sprite::SPRITE_STARS_2,
  Sprite::SPRITE_STARS_2, Sprite::SPRITE_STARS_2, Sprite::SPRITE_STARS_2, Sprite::SPRITE_STARS_3, Sprite::SPRITE_STARS_4,
  Sprite::SPRITE_STARS_4, Sprite::SPRITE_STARS_4, Sprite::SPRITE_STARS_4, Sprite::SPRITE_STARS_5, Sprite::SPRITE_STARS_5,
  Sprite::SPRITE_STARS_5, Sprite::SPRITE_STARS_5, Sprite::SPRITE_STARS_6, Sprite::SPRITE_STARS_6, Sprite::SPRITE_STARS_6,
  Sprite::SPRITE_STARS_6,
};
std::vector<Sprite> HORIZON{
  Sprite::SPRITE_HORIZON_LAMP,
  Sprite::SPRITE_HORIZON_1,
  Sprite::SPRITE_HORIZON_2,
  Sprite::SPRITE_HORIZON_3,
  Sprite::SPRITE_HORIZON_4,
};

enum class TileMode
{
  NONE,
  BUMPABLE_PLATFORM,
  SIGN,
  WOOD_STRUT,
  WOOD_PILLAR,
  VOLCANO,
  EJECTA,
  EXIT,
  COLUMN,
  CRATE,
  CRATE_SECOND_ROW,
  HAMMER_RAIL,
  HAMMER,
  GLASS_BALL,
  CATERPILLAR,
  TRI_ENEMY,
  AIR_PIPE,
  METAL_CRATE,
  HAZARD_CRATE,
  ROCKY_PLATFORM,
  SECTOR_SIGN,
  SECTOR_SIGN_SECOND_ROW,
  STAND_MIXER,
  STAND_MIXER_SECOND_ROW,
  PLANET_SECOND_ROW,
};

struct TileResults
{
  std::unique_ptr<Actor> actor;
  std::unique_ptr<Enemy> enemy;
  std::unique_ptr<Hazard> hazard;
  std::unique_ptr<MovingPlatform> moving_platform;
  std::unique_ptr<Entrance> entrance;
  std::unique_ptr<Exit> exit;
  Tile tile;
  bool tile_unknown = false;
  TileMode mode;
  bool is_crystal = false;
  bool is_player_spawn = false;
  bool is_reverse_gravity = false;
  bool is_low_gravity = false;
};

TileResults decode_tile(TileMode mode,
                        const PlayerState& state,
                        int tile_id,
                        const int i,
                        const int w,
                        const int h,
                        LevelId level_id,
                        const std::vector<int>& tile_ids,
                        const EpisodeDef& episode_def,
                        const geometry::Position position,
                        int& volcano_sprite,
                        int& sprite_concrete,
                        int& entrance_level,
                        Caterpillar*& caterpillar,
                        Earth*& earth,
                        bool& is_stars_row,
                        bool& is_horizon_row,
                        bool& falling_rocks,
                        int& switch_flags);

std::unique_ptr<Level> load(const ExeData& exe_data, const LevelId level_id, const PlayerState& state)
{
  LOG_INFO("Loading level %d", static_cast<int>(level_id));
  const EpisodeDef& episode_def = episodes[exe_data.episode - 1];
  // Find the location in exe data of the level
  const char* ptr = exe_data.data.c_str() + levelLoc;
  int l;
  for (l = static_cast<int>(LevelId::INTRO); l <= static_cast<int>(LevelId::LEVEL_16); l++)
  {
    if (l == static_cast<int>(level_id))
    {
      break;
    }
    // Skip this level's rows
    for (int row = 0; row < episode_def.levelRows[l]; row++)
    {
      const size_t len = *ptr;
      ptr++;
      ptr += len;
    }
  }

  auto level = std::make_unique<Level>();
  level->level_id = level_id;
  // Render player control hints if player hasn't completed any level
  level->show_player_controls = level_id == LevelId::MAIN_LEVEL && !state.has_completed_any_level();
  if (level->is_space())
  {
    level->gravity = 0;
  }

  // Read the tile ids of the level
  level->width = 0;
  if (level->is_space())
  {
    // Space levels have a garbage first row, and we want to add extra rows
    // above and below
    const int extraRows = 24 - episode_def.levelRows[l];
    for (int i = 0; i < extraRows / 2 + 1; i++)
    {
      LOG_DEBUG("%s", emptyRow.c_str());
      for (char c : emptyRow)
      {
        level->tile_ids.push_back(static_cast<int>(c));
        level->tile_unknown.push_back(false);
      }
    }
  }
  for (int row = 0; row < episode_def.levelRows[l]; row++)
  {
    const int len = *ptr;
    if (level->width == 0)
    {
      level->width = len;
    }
    ptr++;
    const auto row_str = std::string(ptr).substr(0, len);
    LOG_DEBUG("%s", row_str.c_str());
    for (int i = 0; i < len; i++, ptr++)
    {
      // Skip first row for space levels
      if (level->is_space() && row == 0)
      {
        continue;
      }
      level->tile_ids.push_back(static_cast<int>(*ptr));
      level->tile_unknown.push_back(false);
    }
  }
  if (episode_def.levelRows[l] == 23)
  {
    if (episode_def.extraRowBelow[l])
    {
      // Some levels have a missing last row - copy from the first row
      for (int i = 0; i < level->width; i++)
      {
        const auto c = level->tile_ids[i];
        level->tile_ids.push_back(static_cast<int>(c));
        level->tile_unknown.push_back(false);
      }
    }
    else
    {
      // Some levels have a missing first row - copy from the last row
      std::vector<int> first_row;
      std::vector<bool> first_unknown;
      int last = 0;
      for (int i = 0; i < level->width; i++)
      {
        const auto c = level->tile_ids[i + 22 * level->width];
        // ...but only valid block types
        switch (c)
        {
          case 'k':
          case 'K':
          case 'l':
          case 'L':
          case 'r':
          case 't':
          case 'y':
          case '2':
          case '4':
          case '5':
          case '6':
          case 'g':
          case 'f':
          case 'h':
          case 'C':
            first_row.push_back(static_cast<int>(c));
            last = static_cast<int>(c);
            break;
          default:
            first_row.push_back(last);
            break;
        }
        first_unknown.push_back(false);
      }
      level->tile_ids.insert(level->tile_ids.begin(), first_row.begin(), first_row.end());
      level->tile_unknown.insert(level->tile_unknown.begin(), first_unknown.begin(), first_unknown.end());
    }
  }
  // Insert extra rows below for space levels
  else if (level->is_space())
  {
    const int extraRows = 24 - episode_def.levelRows[l];
    for (int i = 0; i < (extraRows + 1) / 2; i++)
    {
      LOG_DEBUG("%s", emptyRow.c_str());
      for (char c : emptyRow)
      {
        level->tile_ids.push_back(static_cast<int>(c));
        level->tile_unknown.push_back(false);
      }
    }
  }
  level->height = episode_def.levelRows[l];
  if (episode_def.levelRows[l] == 23)
  {
    level->height++;
  }
  else if (level->is_space())
  {
    const int extraRows = 24 - episode_def.levelRows[l];
    level->height += extraRows;
  }
  const auto background = episode_def.levelBGs[static_cast<int>(level_id)];
  Earth* earth = nullptr;

  bool is_stars_row = false;
  bool is_horizon_row = false;
  bool skip_row = false;
  auto mode = TileMode::NONE;
  int volcano_sprite = -1;
  int sprite_concrete = static_cast<int>(Sprite::SPRITE_CONCRETE);
  int entrance_level = static_cast<int>(LevelId::LEVEL_1);
  Caterpillar* caterpillar = nullptr;
  bool falling_rocks = false;
  int y = -1;
  for (int i = 0; i < static_cast<int>(level->tile_ids.size()); i++)
  {
    const int x = i % level->width;
    const auto tile_id = level->tile_ids[i];
    if (x == 0)
    {
      is_stars_row = level->is_space();
      is_horizon_row = false;
      mode = TileMode::NONE;
      volcano_sprite = -1;
      skip_row = !level->is_space() && tile_id == ' ';
      if (skip_row)
      {
        level->height--;
      }
      else
      {
        y++;
      }
    }
    // Decode tile ids from exe data
    const auto position = geometry::Position{x * 16, (y + (skip_row ? 1 : 0)) * 16};
    auto results = decode_tile(mode,
                               state,
                               tile_id,
                               i,
                               level->width,
                               level->height,
                               level_id,
                               level->tile_ids,
                               episode_def,
                               position,
                               volcano_sprite,
                               sprite_concrete,
                               entrance_level,
                               caterpillar,
                               earth,
                               is_stars_row,
                               is_horizon_row,
                               falling_rocks,
                               level->switch_flags);
    if (skip_row)
    {
      // Just add enemies etc from the skip row
      if (results.enemy)
      {
        level->enemies.emplace_back(std::move(results.enemy));
      }
      continue;
    }
    int bg = static_cast<int>(std::get<0>(background));
    if (is_stars_row)
    {
      bg = static_cast<int>(STARS[rand() % STARS.size()]);
    }
    else if (is_horizon_row)
    {
      bg = static_cast<int>(HORIZON[rand() % HORIZON.size()]);
    }
    else
    {
      // Normal background
      const auto bgsize = std::get<1>(background);
      bg = bg + (((y + 1) % bgsize.y()) * 4) + ((x - std::get<2>(background)) % bgsize.x());
    }
    if (results.tile_unknown)
    {
      level->tile_unknown[i] = true;
    }
    if (results.actor)
    {
      level->actors.emplace_back(std::move(results.actor));
    }
    if (results.enemy)
    {
      level->enemies.emplace_back(std::move(results.enemy));
    }
    if (results.hazard)
    {
      level->hazards.emplace_back(std::move(results.hazard));
    }
    if (results.moving_platform)
    {
      level->moving_platforms.push_back(std::move(*results.moving_platform));
    }
    if (results.entrance)
    {
      level->entrances.push_back(std::move(*results.entrance));
    }
    if (results.exit)
    {
      level->exit.swap(results.exit);
    }
    if (results.is_crystal)
    {
      level->crystals++;
      level->has_crystals = true;
    }
    if (results.is_player_spawn)
    {
      level->player_spawn = geometry::Position{x * 16, y * 16};
    }
    if (results.is_reverse_gravity)
    {
      level->gravity = -GRAVITY;
    }
    if (results.is_low_gravity)
    {
      // High recoil on odd levels, low recoil on even levels (just a guess)
      level->recoil = static_cast<int>(level->level_id) & 1 ? 7 : 2;
    }
    level->tiles.push_back(results.tile);
    level->bgs.push_back(bg);
    mode = results.mode;
  }
  if (falling_rocks)
  {
    // add falling rocks to level
    // Scan level left-to-right and add rectangles
    // Add area as long as there's a non-solid block in the column
    geometry::Rectangle r{{0, 8 * 16}, {0, 15 * 16}};
    for (int fx = 0; fx < 40; fx++)
    {
      bool has_non_solid_block = false;
      for (int fy = 8; fy < 24; fy++)
      {
        if (!level->collides_solid({fx * 16, fy * 16}, {16, 16}))
        {
          has_non_solid_block = true;
          break;
        }
      }
      if (!has_non_solid_block)
      {
        // A whole column is solid; add the current rectangle if able and start a new one
        if (r.size.x() > 0)
        {
          level->falling_rocks_areas.push_back(r);
        }
        r.position = {(fx + 1) * 16, r.position.y()};
        r.size = {0, r.size.y()};
      }
      else
      {
        // Column has non-solid blocks, extend the current rectangle
        r.size += {16, 0};
      }
    }
    if (r.size.x() > 0)
    {
      level->falling_rocks_areas.push_back(r);
    }
  }

  return level;
}

TileResults decode_tile(TileMode mode,
                        const PlayerState& state,
                        int tile_id,
                        const int i,
                        const int w,
                        const int h,
                        LevelId level_id,
                        const std::vector<int>& tile_ids,
                        const EpisodeDef& episode_def,
                        const geometry::Position position,
                        int& volcano_sprite,
                        int& sprite_concrete,
                        int& entrance_level,
                        Caterpillar*& caterpillar,
                        Earth*& earth,
                        bool& is_stars_row,
                        bool& is_horizon_row,
                        bool& falling_rocks,
                        int& switch_flags)
{
  const int bump_sprite = static_cast<int>(episode_def.bump_platforms[static_cast<int>(level_id)]);
  const auto block_sprite = episode_def.blockColors[static_cast<int>(level_id)];
  const bool block_solid = block_sprite != Sprite::SPRITE_BLOCK_GREEN_NW;
  Tile tile;
  int sprite = -1;
  int sprite_count = 1;
  int flags = 0;
  TileResults results;
  switch (mode)
  {
    case TileMode::BUMPABLE_PLATFORM:
      switch (tile_id)
      {
        case 'd':
        case -103:
          results.actor = std::make_unique<BumpPlatform>(position, static_cast<Sprite>(bump_sprite + 1), tile_id == -103);
          break;
        case 'n':
        case -102:
          results.actor = std::make_unique<BumpPlatform>(position, static_cast<Sprite>(bump_sprite + 2), tile_id == -102);
          mode = TileMode::NONE;
          break;
        default:
          break;
      }
      break;
    case TileMode::SIGN:
      switch (tile_id)
      {
        case '-':
          // [- = hanging platform
          sprite = static_cast<int>(Sprite::SPRITE_HANGING_PLATFORM_2);
          flags |= TILE_SOLID;
          mode = TileMode::NONE;
          break;
        case '1':
          // [1 = reverse gravity sign
          sprite = static_cast<int>(Sprite::SPRITE_REVERSE_GRAVITY_2);
          flags |= TILE_SOLID_TOP;
          mode = TileMode::NONE;
          break;
        case '2':
          // [2 = low gravity sign
          sprite = static_cast<int>(Sprite::SPRITE_LOW_GRAVITY_2);
          flags |= TILE_SOLID_TOP;
          mode = TileMode::NONE;
          break;
        case '3':
          // [3 = kilroy sign
          sprite = static_cast<int>(Sprite::SPRITE_KILROY_2);
          flags |= TILE_SOLID_TOP;
          mode = TileMode::NONE;
          break;
        case '4':
          // [4n = winners drugs sign
          sprite = static_cast<int>(Sprite::SPRITE_WINNERS_2);
          flags |= TILE_SOLID_TOP;
          break;
        case '5':
          // [5 = trading post sign
          sprite = static_cast<int>(Sprite::SPRITE_TRADING_POST_2);
          mode = TileMode::NONE;
          break;
        case ':':
          // [: = pipe top
          sprite = static_cast<int>(Sprite::SPRITE_PIPE_TOP_R);
          flags |= TILE_SOLID;
          mode = TileMode::NONE;
          break;
        case ';':
          // [; = pipe
          sprite = static_cast<int>(Sprite::SPRITE_PIPE_R);
          flags |= TILE_SOLID;
          mode = TileMode::NONE;
          break;
        case 'A':
          // [A = planet
          sprite = static_cast<int>(Sprite::SPRITE_PLANET_UR);
          mode = TileMode::NONE;
          break;
        case 'B':
          // [B = trading planet
          sprite = static_cast<int>(Sprite::SPRITE_TRADING_PLANET_2);
          mode = TileMode::NONE;
          break;
        case 'd':
          // [d = danger sign
          sprite = static_cast<int>(Sprite::SPRITE_DANGER_2);
          flags |= TILE_SOLID_TOP;
          mode = TileMode::NONE;
          break;
        case 'D':
          // [D = danger sign (falls)
          mode = TileMode::NONE;
          break;
        case 'f':
          // [f = falling rocks sign
          sprite = static_cast<int>(Sprite::SPRITE_FALLING_ROCKS_2);
          flags |= TILE_SOLID_TOP;
          mode = TileMode::NONE;
          break;
        case 'm':
          // [m = mine sign
          sprite = static_cast<int>(Sprite::SPRITE_MINE_SIGN_2);
          flags |= TILE_RENDER_IN_FRONT;
          mode = TileMode::NONE;
          break;
        case 'n':
          sprite = static_cast<int>(Sprite::SPRITE_WINNERS_3);
          flags |= TILE_SOLID_TOP;
          mode = TileMode::NONE;
          break;
        case 'r':
          // [r = red crate
          sprite = static_cast<int>(Sprite::SPRITE_RED_CRATE_2);
          flags |= TILE_SOLID_TOP;
          mode = TileMode::NONE;
          break;
        case '#':  // [# = 2x2 grille
          sprite = static_cast<int>(Sprite::SPRITE_GRILLE_2);
          mode = TileMode::NONE;
          break;
        case '*':  // [* = 2x2 gear
          sprite = static_cast<int>(Sprite::SPRITE_GEAR_2);
          mode = TileMode::NONE;
          break;
        case '^':  // [^ = hanging platform hoist
          sprite = static_cast<int>(Sprite::SPRITE_HANGING_PLATFORM_HOIST_2);
          mode = TileMode::NONE;
          break;
        case '|':
          // [| = Hanging platform cable
          sprite = static_cast<int>(Sprite::SPRITE_HANGING_PLATFORM_CABLE_2);
          mode = TileMode::NONE;
          break;
        default:
          break;
      }
      break;
    case TileMode::WOOD_STRUT:
      switch (tile_id)
      {
        case 'n':
          sprite = static_cast<int>(Sprite::SPRITE_WOOD_STRUT_2);
          mode = TileMode::NONE;
          break;
        default:
          break;
      }
      break;
    case TileMode::WOOD_PILLAR:
      switch (tile_id)
      {
        case 'n':
          sprite = static_cast<int>(Sprite::SPRITE_WOOD_PILLAR_2);
          mode = TileMode::NONE;
          break;
        default:
          break;
      }
      break;
    case TileMode::VOLCANO:
      results.actor =
        std::make_unique<BasicTile>(position + geometry::Position{VOLCANO_DX, 0}, static_cast<Sprite>(volcano_sprite), VOLCANO_PARALLAX);
      volcano_sprite++;
      if (tile_ids[i + 1] != 'n')
      {
        mode = TileMode::NONE;
        volcano_sprite = -1;
      }
      break;
    case TileMode::EJECTA:
      results.actor = std::make_unique<VolcanoEjecta>(position, Sprite::SPRITE_VOLCANO_EJECTA_L_1);
      mode = TileMode::NONE;
      break;
    case TileMode::EXIT:
      sprite = static_cast<int>(Sprite::SPRITE_EXIT_TOP_RIGHT_1);
      flags |= TILE_SOLID;
      mode = TileMode::NONE;
      break;
    case TileMode::COLUMN:
      flags |= TILE_SOLID_TOP;
      if (tile_id == 'n')
      {
        sprite = static_cast<int>(Sprite::SPRITE_COLUMN_HEAD_R);
        mode = TileMode::NONE;
      }
      else
      {
        sprite = static_cast<int>(Sprite::SPRITE_COLUMN_HEAD);
      }
      break;
    case TileMode::CRATE:
      flags |= TILE_SOLID_TOP;
      switch (tile_id)
      {
        case 'b':
          sprite = static_cast<int>(Sprite::SPRITE_CRATE_U1);
          break;
        case 'g':
          sprite = static_cast<int>(Sprite::SPRITE_CRATE_U1);
          break;
        case 'n':
          if (tile_ids[i + 1] != 'n')
          {
            sprite = static_cast<int>(Sprite::SPRITE_CRATE_UR);
            mode = TileMode::NONE;
          }
          else
          {
            sprite = static_cast<int>(Sprite::SPRITE_CRATE_U2);
          }
          break;
        case 'y':
          sprite = static_cast<int>(Sprite::SPRITE_CRATE_UR);
          mode = TileMode::NONE;
          break;
        default:
          break;
      }
      break;
    case TileMode::CRATE_SECOND_ROW:
      switch (tile_ids[i - w])
      {
        case 'n':
          if (tile_ids[i + 1] != 'n')
          {
            sprite = static_cast<int>(Sprite::SPRITE_CRATE_DR);
            mode = TileMode::NONE;
          }
          else
          {
            sprite = static_cast<int>(Sprite::SPRITE_CRATE_D2);
          }
          break;
        case 'y':
          sprite = static_cast<int>(Sprite::SPRITE_CRATE_DR);
          mode = TileMode::NONE;
          break;
        default:
          sprite = static_cast<int>(Sprite::SPRITE_CRATE_D1);
          break;
      }
      break;
    case TileMode::HAMMER_RAIL:
      switch (tile_id)
      {
        case 'n':
          if (tile_ids[i + 1] != 'n')
          {
            mode = TileMode::NONE;
          }
          sprite = static_cast<int>(Sprite::SPRITE_HAMMER_RAIL_2);
          break;
        default:
          break;
      }
      break;
    case TileMode::HAMMER:
      switch (tile_id)
      {
        case 'n':
          if (tile_ids[i + 1] != 'n')
          {
            mode = TileMode::NONE;
          }
          sprite = static_cast<int>(Sprite::SPRITE_HAMMER_RAIL_2);
          break;
        default:
          break;
      }
      break;
    case TileMode::GLASS_BALL:
      switch (tile_id)
      {
        case 'n':
          if (tile_ids[i + 1] != 'n')
          {
            mode = TileMode::NONE;
          }
          sprite = static_cast<int>(tile_ids[i - 1] == 'n' ? Sprite::SPRITE_GLASS_BALL_4 : Sprite::SPRITE_GLASS_BALL_2);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        default:
          break;
      }
      break;
    case TileMode::CATERPILLAR:
      switch (tile_id)
      {
        case 'P':  // fallthrough
        case 'n':
        {
          auto new_caterpillar = new Caterpillar(position);
          if (caterpillar)
          {
            caterpillar->set_child(*new_caterpillar);
          }
          caterpillar = new_caterpillar;
          results.enemy.reset(caterpillar);
          if (tile_ids[i + 1] != 'n')
          {
            mode = TileMode::NONE;
            caterpillar = nullptr;
          }
        }
        break;
        default:
          break;
      }
      break;
    case TileMode::TRI_ENEMY:
      if (tile_ids[i + 1] != 'n')
      {
        mode = TileMode::NONE;
      }
      break;
    case TileMode::AIR_PIPE:
      // Skip this tile
      mode = TileMode::NONE;
      break;
    case TileMode::METAL_CRATE:
      flags |= TILE_SOLID_TOP;
      sprite = static_cast<int>(Sprite::SPRITE_METAL_CRATE_UR);
      mode = TileMode::NONE;
      break;
    case TileMode::HAZARD_CRATE:
      flags |= TILE_SOLID_TOP;
      sprite = static_cast<int>(Sprite::SPRITE_HAZARD_CRATE_UR);
      mode = TileMode::NONE;
      break;
    case TileMode::ROCKY_PLATFORM:
      switch (tile_id)
      {
        case 'j':
          // Rocky platform (mid)
          sprite = static_cast<int>(Sprite::SPRITE_ROCKY_PLATFORM_MID);
          flags |= TILE_SOLID_TOP;
          break;
        case 'n':
          // Rocky platform (right)
          sprite = static_cast<int>(Sprite::SPRITE_ROCKY_PLATFORM_R);
          flags |= TILE_SOLID_TOP;
          mode = TileMode::NONE;
          break;
        default:
          break;
      }
      break;
    case TileMode::SECTOR_SIGN:
      sprite = static_cast<int>(Sprite::SPRITE_SECTOR_ALPHA_SIGN_TOP_2);
      flags |= TILE_SOLID_TOP | TILE_RENDER_IN_FRONT;
      mode = TileMode::NONE;
      break;
    case TileMode::SECTOR_SIGN_SECOND_ROW:
      sprite = static_cast<int>(Sprite::SPRITE_SECTOR_ALPHA_SIGN_BOTTOM_2);
      flags |= TILE_RENDER_IN_FRONT;
      mode = TileMode::NONE;
      break;
    case TileMode::STAND_MIXER:
      sprite = static_cast<int>(Sprite::SPRITE_STAND_MIXER_TOP_2);
      flags |= TILE_RENDER_IN_FRONT;
      mode = TileMode::NONE;
      break;
    case TileMode::STAND_MIXER_SECOND_ROW:
      sprite = static_cast<int>(Sprite::SPRITE_STAND_MIXER_BOTTOM_2);
      flags |= TILE_RENDER_IN_FRONT | TILE_SOLID_TOP;
      mode = TileMode::NONE;
      break;
    case TileMode::PLANET_SECOND_ROW:
      sprite = static_cast<int>(Sprite::SPRITE_PLANET_DR);
      mode = TileMode::NONE;
      break;
    default:
      switch (tile_id)
      {
        case ' ':
          // Special case for finale - show planet at player spawn
          if (level_id == LevelId::FINALE && position.x() > 0 && position.y() > 0)
          {
            if (tile_ids[i - 1] == 'Y')
            {
              sprite = static_cast<int>(Sprite::SPRITE_PLANET_UR);
            }
            else if (tile_ids[i - w] == 'Y')
            {
              sprite = static_cast<int>(Sprite::SPRITE_PLANET_DL);
            }
            else if (tile_ids[i - 1 - w] == 'Y')
            {
              sprite = static_cast<int>(Sprite::SPRITE_PLANET_DR);
            }
          }
          else if (i < w * (h - 1))
          {
            // Check tile below in case it's a chain to continue
            switch (tile_ids[i + w])
            {
              case -122:
                // Small chains
                sprite = static_cast<int>(Sprite::SPRITE_SMALL_CHAINS);
                flags |= TILE_RENDER_IN_FRONT;
                break;
              case -123:
                // Big chains
                sprite = static_cast<int>(Sprite::SPRITE_BIG_CHAINS);
                flags |= TILE_RENDER_IN_FRONT;
                break;
              default:
                break;
            }
          }
          break;
        case '!':
          // Faucet
          results.hazard = std::make_unique<Faucet>(position);
          break;
        case '"':
          // Ceiling moss 2
          sprite = static_cast<int>(Sprite::SPRITE_CEILING_MOSS_2);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case '#':
          // Spider
          results.enemy = std::make_unique<Spider>(position);
          break;
        case '%':
          // Pipe (V)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_V);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case '&':
          // Robot
          results.enemy = std::make_unique<Robot>(position);
          break;
        case '(':
          // Stalactite 1
          results.hazard = std::make_unique<Speleothem>(position, Sprite::SPRITE_STALACTITE_1);
          break;
        case ')':
          // Stalactite 2
          results.hazard = std::make_unique<Speleothem>(position, Sprite::SPRITE_STALACTITE_2);
          break;
        case '*':
          // Rockman
          results.enemy = std::make_unique<Rockman>(position);
          break;
        case '$':
          // Air tank (top)
          results.actor = std::make_unique<AirTank>(position, true);
          break;
        case ':':
          // Ceiling moss 1
          sprite = static_cast<int>(Sprite::SPRITE_CEILING_MOSS_1);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case '=':
          // Wall monster (left)
          results.enemy = std::make_unique<WallMonster>(position, true);
          break;
          // Crystals
        case '+':
          results.actor = std::make_unique<Crystal>(position, static_cast<Sprite>(static_cast<int>(episode_def.crystal_sprite) + 1));
          results.is_crystal = true;
          break;
        case 'b':
          results.actor = std::make_unique<Crystal>(position, static_cast<Sprite>(static_cast<int>(episode_def.crystal_sprite) + 2));
          results.is_crystal = true;
          break;
        case 'R':
          results.actor = std::make_unique<Crystal>(position, episode_def.crystal_sprite);
          results.is_crystal = true;
          break;
        case 'c':
          results.actor = std::make_unique<Crystal>(position, static_cast<Sprite>(static_cast<int>(episode_def.crystal_sprite) + 3));
          results.is_crystal = true;
          break;
        case '-':
          // Pipe (H)
          // Add one way platform as sometimes V pipe also occurs together
          results.actor = std::make_unique<OneWayPlatform>(position, Sprite::SPRITE_GPIPE_H);
          break;
        case '.':
          // Pipe (L)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_L);
          flags |= TILE_SOLID;
          break;
          // Ammo
        case 'G':
          results.actor = std::make_unique<Ammo>(position);
          break;
          // Blocks
        case 'r':
          sprite = static_cast<int>(block_sprite);  // NW
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          else
          {
            flags |= TILE_SOLID_TOP;
          }
          break;
        case 't':
          sprite = static_cast<int>(block_sprite) + 1;  // N
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          else
          {
            flags |= TILE_SOLID_TOP;
          }
          break;
        case 'y':
          sprite = static_cast<int>(block_sprite) + 2;  // NE
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          else
          {
            flags |= TILE_SOLID_TOP;
          }
          break;
        case '2':
          if (tile_ids[i + w] != '6')
          {
            sprite = static_cast<int>(block_sprite) + 5;  // S
          }
          else
          {
            sprite = static_cast<int>(block_sprite) + 9;  // MID
          }
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          break;
        case '4':
          if (tile_ids[i - 1] != '2')
          {
            sprite = static_cast<int>(block_sprite) + 8;  // W
          }
          else
          {
            sprite = static_cast<int>(block_sprite) + 9;  // MID
          }
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          break;
        case '5':
          sprite = static_cast<int>(block_sprite) + 9;  // MID
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          break;
        case '6':
          sprite = static_cast<int>(block_sprite) + 10;  // E
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          break;
        case '8':
          // Big chain
          sprite = static_cast<int>(Sprite::SPRITE_BIG_CHAIN);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case '9':
          // Mine cart
          results.enemy = std::make_unique<MineCart>(position);
          break;
        case '?':
          // Tentacle
          results.enemy = std::make_unique<Tentacle>(position);
          break;
        case 'a':
          // Moving left laser
          results.hazard = std::make_unique<Laser>(position, true, true);
          break;
        case 'B':
          // Clear block
          results.actor = std::make_unique<ClearBlock>(position);
          break;
        case 'f':
          sprite = static_cast<int>(block_sprite) + 4;  // SW
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          break;
        case 'F':
          results.hazard = std::make_unique<Flame>(position);
          break;
        case 'g':
          sprite = static_cast<int>(block_sprite) + 5;  // S
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          break;
        case 'h':
          sprite = static_cast<int>(block_sprite) + 6;  // SE
          if (block_solid)
          {
            flags |= TILE_SOLID;
          }
          break;
          // Bumpable platforms
        case 'D':
        case -104:
          // Keep adding bumpable platforms until we get an 'n'
          results.actor = std::make_unique<BumpPlatform>(position, static_cast<Sprite>(bump_sprite), tile_id == -104);
          mode = TileMode::BUMPABLE_PLATFORM;
          break;
        case 'd':
        case -103:
          results.actor = std::make_unique<BumpPlatform>(position, static_cast<Sprite>(bump_sprite + 1), tile_id == -103);
          mode = TileMode::BUMPABLE_PLATFORM;
          break;
        case 'A':
          // Green slime
          results.enemy = std::make_unique<Slime>(position);
          break;
        case 'C':
          // Cycle through concrete sprites
          sprite = sprite_concrete;
          if (sprite_concrete == static_cast<int>(Sprite::SPRITE_CONCRETE))
          {
            sprite_concrete = static_cast<int>(Sprite::SPRITE_CONCRETE_X);
          }
          else
          {
            sprite_concrete--;
          }
          flags |= TILE_SOLID;
          break;
        case 'H':
          results.moving_platform = std::make_unique<MovingPlatform>(position, true, false);
          break;
        case 'i':
          // Stop sign
          results.actor = std::make_unique<StopSign>(position);
          break;
        case 'I':
          // Thorn
          results.hazard = std::make_unique<Thorn>(position);
          break;
        case 'J':
          // Flame spout
          sprite = static_cast<int>(Sprite::SPRITE_FLAME_SPOUT);
          flags |= TILE_SOLID;
          break;
        case 'k':
          sprite = static_cast<int>(Sprite::SPRITE_CONCRETE_V);
          flags |= TILE_SOLID;
          break;
        case 'K':
          sprite = static_cast<int>(Sprite::SPRITE_CONCRETE);
          flags |= TILE_SOLID;
          break;
        case 'l':
          sprite = static_cast<int>(Sprite::SPRITE_CONCRETE_X);
          flags |= TILE_SOLID;
          break;
        case 'L':
          sprite = static_cast<int>(Sprite::SPRITE_CONCRETE_H);
          flags |= TILE_SOLID;
          break;
        case 'm':
          // Moving earth
          earth = new Earth(position, true);
          results.actor.reset(earth);
          break;
        case 'M':
          // Ostrich
          results.enemy = std::make_unique<Ostrich>(position);
          break;
        case 'n':
        {
          bool handled = false;

          // Check tile above for continuation tile, unless it's the first row
          if (i >= w)
          {
            handled = true;
            switch (tile_ids[i - w])
            {
              case '[':
                switch (tile_ids[i - w + 1])
                {
                  case '#':
                    // Bottom left of grille
                    sprite = static_cast<int>(Sprite::SPRITE_GRILLE_3);
                    break;
                  case '*':
                    // Bottom left of gear
                    sprite = static_cast<int>(Sprite::SPRITE_GEAR_3);
                    break;
                  case 'b':  // Fallthrough
                  case 'g':  // Fallthrough
                  case 'y':
                    // Bottom left of crate
                    sprite = static_cast<int>(Sprite::SPRITE_CRATE_DL);
                    mode = TileMode::CRATE_SECOND_ROW;
                    break;
                  case 'A':  // Fallthrough
                  case 'B':
                    // Bottom left of planet
                    sprite = static_cast<int>(Sprite::SPRITE_PLANET_DL);
                    mode = TileMode::PLANET_SECOND_ROW;
                    break;
                  case 'c':
                    // Bottom left of hazard crate
                    sprite = static_cast<int>(Sprite::SPRITE_HAZARD_CRATE_DL);
                    break;
                  case 'x':
                    // Bottom left of metal crate
                    sprite = static_cast<int>(Sprite::SPRITE_METAL_CRATE_DL);
                    break;
                  default:
                    break;
                }
                break;
              case '#':
                // Bottom right of grille
                sprite = static_cast<int>(Sprite::SPRITE_GRILLE_4);
                break;
              case '*':
                // Bottom right of gear
                sprite = static_cast<int>(Sprite::SPRITE_GEAR_4);
                break;
              case '$':
                // Air tank (bottom)
                results.actor = std::make_unique<AirTank>(position, false);
                break;
              case 'c':
                // Bottom right of hazard crate
                sprite = static_cast<int>(Sprite::SPRITE_HAZARD_CRATE_DR);
                break;
              case 'x':
                // Bottom right of metal crate
                sprite = static_cast<int>(Sprite::SPRITE_METAL_CRATE_DR);
                break;
              case 'i':
                // Stop sign pole
                sprite = static_cast<int>(Sprite::SPRITE_STOP_POLE);
                break;
              case 'n':
                // Keep looking left to see what we're continuing from
                for (int ci = i - w - 1; ci >= 0; ci--)
                {
                  switch (tile_ids[ci])
                  {
                    case 'X':
                      // Bottom-right of exit
                      sprite = static_cast<int>(Sprite::SPRITE_EXIT_BOTTOM_RIGHT_1);
                      flags |= TILE_ANIMATED | TILE_SOLID;
                      sprite_count = 4;
                      break;
                    default:
                      break;
                  }
                  if (tile_ids[ci] != 'n')
                  {
                    break;
                  }
                }
                break;
              case 'T':
                // Column below head
                sprite = static_cast<int>(Sprite::SPRITE_COLUMN);
                break;
              case 'U':
                // Hammer
                sprite = static_cast<int>(Sprite::SPRITE_HAMMER_RAIL_1);
                mode = TileMode::HAMMER;
                break;
              case 'X':
                // Bottom-left of exit
                // Ignore - we've already added an exit
                break;
              case -8:
                // Glass ball thing
                sprite = static_cast<int>(Sprite::SPRITE_GLASS_BALL_3);
                mode = TileMode::GLASS_BALL;
                flags |= TILE_RENDER_IN_FRONT;
                break;
              case -32:
                // Bottom of stand mixer
                sprite = static_cast<int>(Sprite::SPRITE_STAND_MIXER_BOTTOM_1);
                flags |= TILE_RENDER_IN_FRONT | TILE_SOLID_TOP;
                mode = TileMode::STAND_MIXER_SECOND_ROW;
                break;
              case -91:
                // Bottom of blue door; skip as we should have added it using the top
                break;
              case -92:
                // Bottom of green door; skip as we should have added it using the top
                break;
              case -93:
                // Bottom of red door; skip as we should have added it using the top
                break;
              case -128:
                // Bottom of sector sign
                sprite = static_cast<int>(Sprite::SPRITE_SECTOR_ALPHA_SIGN_BOTTOM_1);
                flags |= TILE_RENDER_IN_FRONT;
                mode = TileMode::SECTOR_SIGN_SECOND_ROW;
                break;
              default:
                handled = false;
                break;
            }
          }

          if (!handled && i < w * (h - 1))
          {
            handled = true;
            // Check below for continuation tile
            switch (tile_ids[i + w])
            {
              case -120:
                // Hanging leaves
                sprite = static_cast<int>(Sprite::SPRITE_HANGING_LEAVES);
                flags |= TILE_RENDER_IN_FRONT;
                break;
              case -121:
                // Vine
                sprite = static_cast<int>(Sprite::SPRITE_VINE);
                flags |= TILE_RENDER_IN_FRONT;
                break;
              case -122:
                // Small chains
                sprite = static_cast<int>(Sprite::SPRITE_SMALL_CHAINS);
                flags |= TILE_RENDER_IN_FRONT;
                break;
              case -123:
                // Big chains
                sprite = static_cast<int>(Sprite::SPRITE_BIG_CHAINS);
                flags |= TILE_RENDER_IN_FRONT;
                break;
              default:
                handled = false;
                break;
            }
          }
          if (!handled && position.x() > 0)
          {
            handled = true;
            // Check previous tile
            switch (tile_ids[i - 1])
            {
              case -107:
                // Yellow fence (R)
                sprite = static_cast<int>(Sprite::SPRITE_FENCE_Y_R);
                flags |= TILE_RENDER_IN_FRONT;
                break;
              default:
                handled = false;
                break;
            }
          }
          if (!handled)
          {
            LOG_INFO("Unknown tile on level %d (%d,%d) tile_id=%d (%c)",
                     static_cast<int>(level_id),
                     position.x() / 16,
                     position.y() / 16,
                     tile_id,
                     static_cast<char>(tile_id));
            results.tile_unknown = true;
          }
        }
        break;
        case 'N':
          results.actor = std::make_unique<Moon>(position, *earth);
          break;
        case 'o':
          // Inactive rockman
          sprite = static_cast<int>(Sprite::SPRITE_ROCKMAN_R_1);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case 'p':
          // Rocky platform
          sprite = static_cast<int>(Sprite::SPRITE_ROCKY_PLATFORM_L);
          flags |= TILE_SOLID_TOP;
          mode = TileMode::ROCKY_PLATFORM;
          break;
        case 'q':
          // Left laser
          results.hazard = std::make_unique<Laser>(position, true);
          break;
        case 's':
          // Moving right laser
          results.hazard = std::make_unique<Laser>(position, false, true);
          break;
        case 'S':
          // Snake
          results.enemy = std::make_unique<Snake>(position);
          break;
        case 'T':
          // Hammer rail
          sprite = static_cast<int>(Sprite::SPRITE_HAMMER_RAIL_1);
          mode = TileMode::HAMMER_RAIL;
          break;
        case 'U':
          // Hammer
          sprite = static_cast<int>(Sprite::SPRITE_HAMMER_RAIL_1);
          mode = TileMode::HAMMER;
          results.hazard = std::make_unique<Hammer>(position);
          break;
        case 'u':
          results.actor = std::make_unique<VolcanoEjecta>(position, Sprite::SPRITE_VOLCANO_EJECTA_R_1);
          mode = TileMode::EJECTA;
          break;
        case 'v':
          // Horizontal toggle switch
          results.actor = std::make_unique<Switch>(position, Sprite::SPRITE_SWITCH_OFF, SWITCH_FLAG_MOVING_PLATFORMS);
          break;
        case 'V':
          results.moving_platform = std::make_unique<MovingPlatform>(position, false, false);
          break;
        case 'w':
          // Right laser
          results.hazard = std::make_unique<Laser>(position, false);
          break;
        case 'W':
          // Air Pipe
          // WL = left facing, WR = right facing
          results.hazard = std::make_unique<AirPipe>(position, tile_ids[i + 1] == 'L');
          mode = TileMode::AIR_PIPE;
          break;
        case 'x':
          // Show levels under construction with cones
          if (!episode_def.completedLevels.contains(static_cast<LevelId>(entrance_level)))
          {
            sprite = static_cast<int>(Sprite::SPRITE_CONES);
            flags |= TILE_RENDER_IN_FRONT;
          }
          results.entrance = std::make_unique<Entrance>(
            position, entrance_level, state.levels_completed[entrance_level] ? EntranceState::COMPLETE : EntranceState::CLOSED);
          entrance_level++;
          break;
        case 'X':
          // Xn = exit
          results.exit = std::make_unique<Exit>(position);
          mode = TileMode::EXIT;
          break;
        case 'Y':
          // Player spawn
          results.is_player_spawn = true;
          // Special case for finale - show planet at player spawn
          if (level_id == LevelId::FINALE)
          {
            sprite = static_cast<int>(Sprite::SPRITE_PLANET_UL);
          }
          break;
        case 'z':
          if (is_horizon_row || (position.x() == 0 && tile_ids[i + 1] == 'Z'))
          {
            is_horizon_row = true;
          }
          else
          {
            is_stars_row = true;
          }
          break;
        case 'Z':
          break;
        case '[':
          switch (tile_ids[i + 1])
          {
            case '-':
              // [- = hanging platform
              sprite = static_cast<int>(Sprite::SPRITE_HANGING_PLATFORM_1);
              flags |= TILE_SOLID;
              mode = TileMode::SIGN;
              break;
            case '1':
              // [1 = reverse gravity sign
              results.is_reverse_gravity = true;
              sprite = static_cast<int>(Sprite::SPRITE_REVERSE_GRAVITY_1);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::SIGN;
              break;
            case '2':
              // [2 = low gravity sign
              results.is_low_gravity = true;
              sprite = static_cast<int>(Sprite::SPRITE_LOW_GRAVITY_1);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::SIGN;
              break;
            case '3':
              // [3 = kilroy sign
              sprite = static_cast<int>(Sprite::SPRITE_KILROY_1);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::SIGN;
              break;
            case '4':
              // [4n = winners drugs sign
              sprite = static_cast<int>(Sprite::SPRITE_WINNERS_1);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::SIGN;
              break;
            case '5':
              // [5 = trading post sign
              sprite = static_cast<int>(Sprite::SPRITE_TRADING_POST_1);
              mode = TileMode::SIGN;
              break;
            case ':':
              // [: = pipe top
              sprite = static_cast<int>(Sprite::SPRITE_PIPE_TOP_L);
              flags |= TILE_SOLID;
              mode = TileMode::SIGN;
              break;
            case ';':
              // [; = pipe
              sprite = static_cast<int>(Sprite::SPRITE_PIPE_L);
              flags |= TILE_SOLID;
              mode = TileMode::SIGN;
              break;
            case '=':
              // [=n - triceratops
              results.enemy = std::make_unique<Triceratops>(position);
              mode = TileMode::TRI_ENEMY;
              break;
            case 'b':
              // [bnn = Yellow/green crate, 4x2
              sprite = static_cast<int>(Sprite::SPRITE_CRATE_UL);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::CRATE;
              break;
            case 'A':
              // [A = planet
              sprite = static_cast<int>(Sprite::SPRITE_PLANET_UL);
              mode = TileMode::SIGN;
              break;
            case 'B':
              // [B = trading planet
              sprite = static_cast<int>(Sprite::SPRITE_TRADING_PLANET_1);
              mode = TileMode::SIGN;
              break;
            case 'c':
              // [c = hazard crate, 2x2
              sprite = static_cast<int>(Sprite::SPRITE_HAZARD_CRATE_UL);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::HAZARD_CRATE;
              break;
            case 'd':
              // [d = danger sign
              sprite = static_cast<int>(Sprite::SPRITE_DANGER_1);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::SIGN;
              break;
            case 'D':
              // [D = danger sign (falls)
              results.hazard =
                std::make_unique<FallingSign>(position, std::vector<Sprite>{Sprite::SPRITE_DANGER_1, Sprite::SPRITE_DANGER_2});
              mode = TileMode::SIGN;
              break;
            case 'E':
              // [En = eye monster
              results.enemy = std::make_unique<EyeMonster>(position);
              mode = TileMode::TRI_ENEMY;
              break;
            case 'f':
              // [f = falling rocks sign
              falling_rocks = true;
              sprite = static_cast<int>(Sprite::SPRITE_FALLING_ROCKS_1);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::SIGN;
              break;
            case 'g':
              // [gn = Yellow/green crate, 3x2
              sprite = static_cast<int>(Sprite::SPRITE_CRATE_UL);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::CRATE;
              break;
            case 'm':
              // [m = mine sign
              sprite = static_cast<int>(Sprite::SPRITE_MINE_SIGN_1);
              flags |= TILE_RENDER_IN_FRONT;
              mode = TileMode::SIGN;
              break;
            case 'P':
              // [P = caterpillar
              {
                auto new_caterpillar = new Caterpillar(position);
                if (caterpillar)
                {
                  caterpillar->set_child(*new_caterpillar);
                }
                caterpillar = new_caterpillar;
                results.enemy.reset(caterpillar);
                mode = TileMode::CATERPILLAR;
              }
              break;
            case 'r':
              // [r = red crate
              sprite = static_cast<int>(Sprite::SPRITE_RED_CRATE_1);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::SIGN;
              break;
            case 'T':
              // [Tn = Head of column
              sprite = static_cast<int>(Sprite::SPRITE_COLUMN_HEAD_L);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::COLUMN;
              break;
            case 'x':
              // [x = Metal crate 2x2
              sprite = static_cast<int>(Sprite::SPRITE_METAL_CRATE_UL);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::METAL_CRATE;
              break;
            case 'y':
              // [y = Yellow/green crate, 2x2
              sprite = static_cast<int>(Sprite::SPRITE_CRATE_UL);
              flags |= TILE_SOLID_TOP;
              mode = TileMode::CRATE;
              break;
            case '#':
              // [# = 2x2 grille
              sprite = static_cast<int>(Sprite::SPRITE_GRILLE_1);
              mode = TileMode::SIGN;
              break;
            case '*':
              // [* = 2x2 gear
              sprite = static_cast<int>(Sprite::SPRITE_GEAR_1);
              mode = TileMode::SIGN;
              break;
            case '^':
              // [^ = Hanging platform hoist
              sprite = static_cast<int>(Sprite::SPRITE_HANGING_PLATFORM_HOIST_1);
              mode = TileMode::SIGN;
              break;
            case '|':
              // [| = Hanging platform cable
              sprite = static_cast<int>(Sprite::SPRITE_HANGING_PLATFORM_CABLE_1);
              mode = TileMode::SIGN;
              break;
            default:
              results.tile_unknown = true;
              break;
          }
          break;
        case ']':
          // Power
          results.actor = std::make_unique<Power>(position);
          break;
        case '^':
          // Bird
          results.enemy = std::make_unique<Bird>(position);
          break;
        case '/':
          results.enemy = std::make_unique<Hopper>(position);
          break;
        case '_':
          results.actor = std::make_unique<OneWayPlatform>(position, episode_def.platforms[static_cast<int>(level_id)]);
          break;
        case '|':
          // Stalactite
          results.hazard = std::make_unique<Stalactite>(position);
          break;
        case '~':
          // Bat
          results.enemy = std::make_unique<Bat>(position);
          break;
        case -4:
          // Nukage
          results.hazard = std::make_unique<Nukage>(position, Sprite::SPRITE_NUKAGE_1);
          break;
        case -5:
          sprite = static_cast<int>(Sprite::SPRITE_BARREL_BROKEN);
          flags |= TILE_SOLID_TOP;
          break;
        case -6:
          sprite = static_cast<int>(Sprite::SPRITE_BARREL_CRACKED);
          flags |= TILE_SOLID_TOP;
          break;
        case -7:
          sprite = static_cast<int>(Sprite::SPRITE_BARREL);
          flags |= TILE_SOLID_TOP;
          break;
        case -8:
          // Glass ball thing
          sprite = static_cast<int>(Sprite::SPRITE_GLASS_BALL_1);
          mode = TileMode::GLASS_BALL;
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -9:
          // Stalagmite
          results.hazard = std::make_unique<Speleothem>(position, Sprite::SPRITE_STALAGMITE_2);
          break;
        case -10:
          // Stalagmite
          results.hazard = std::make_unique<Speleothem>(position, Sprite::SPRITE_STALAGMITE_1);
          break;
        case -11:
          // Shovel
          results.actor = std::make_unique<ScoreItem>(position, Sprite::SPRITE_SHOVEL, SoundType::SOUND_PICKUP_GUN, 800);
          break;
        case -12:
          // Pickaxe
          results.actor = std::make_unique<ScoreItem>(position, Sprite::SPRITE_PICKAXE, SoundType::SOUND_PICKUP_GUN, 5000);
          break;
        case -13:
          // Snoozer
          results.enemy = std::make_unique<Snoozer>(position);
          break;
        case -14:
          // Tall Green Monster
          results.enemy = std::make_unique<Bigfoot>(position);
          break;
        case -16:
          if (tile_ids[i + 1] == 'n')
          {
            // Wood struts
            sprite = static_cast<int>(Sprite::SPRITE_WOOD_STRUT_1);
            mode = TileMode::WOOD_STRUT;
          }
          break;
        case -19:
          sprite = static_cast<int>(Sprite::SPRITE_PIPE_DR);
          break;
        case -20:
          sprite = static_cast<int>(Sprite::SPRITE_PIPE_DL);
          break;
        case -21:
          sprite = static_cast<int>(Sprite::SPRITE_PIPE_UL);
          break;
        case -22:
          sprite = static_cast<int>(Sprite::SPRITE_PIPE_UR);
          break;
        case -23:
          sprite = static_cast<int>(Sprite::SPRITE_PIPE_H);
          break;
        case -24:
          sprite = static_cast<int>(Sprite::SPRITE_PIPE_V);
          break;
        case -25:
          sprite = static_cast<int>(Sprite::SPRITE_MINE_PIPE);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -32:
          // Stand mixer
          sprite = static_cast<int>(Sprite::SPRITE_STAND_MIXER_TOP_1);
          flags |= TILE_RENDER_IN_FRONT;
          mode = TileMode::STAND_MIXER;
          break;
        case -36:
          // Static moon
          results.actor = std::make_unique<Moon>(position, *earth);
          break;
        case -37:
          // Static earth
          earth = new Earth(position, false);
          results.actor.reset(earth);
          break;
        case -38:
          // Pipe (UL)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_UL);
          flags |= TILE_SOLID;
          break;
        case -39:
          // Pipe (DR)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_DR);
          flags |= TILE_SOLID;
          break;
        case -40:
          // Switch for turning off laser
          results.actor = std::make_unique<Switch>(position, Sprite::SPRITE_SWITCH_OFF, SWITCH_FLAG_LASERS);
          break;
        case -41:
          // Stopped vertical moving platform
          results.moving_platform = std::make_unique<MovingPlatform>(position, false, true);
          break;
        case -43:
          sprite = static_cast<int>(Sprite::SPRITE_TORCH_1);
          sprite_count = 4;
          flags |= TILE_ANIMATED;
          break;
        case -47:
          // Pipe (U)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_U);
          flags |= TILE_SOLID_TOP | TILE_RENDER_IN_FRONT;
          break;
        case -48:
          sprite = static_cast<int>(Sprite::SPRITE_METER);
          break;
        case -49:
          // Pipe (D)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_D);
          break;
        case -50:
          // Grass
          sprite = static_cast<int>(Sprite::SPRITE_GRASS);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -53:
          sprite = static_cast<int>(Sprite::SPRITE_PILLAR_1);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -54:
          sprite = static_cast<int>(Sprite::SPRITE_PILLAR_3);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -56:
          // Slime barrier
          flags |= TILE_BLOCKS_SLIME;
          break;
        case -57:
          sprite = static_cast<int>(Sprite::SPRITE_SIGN_UP);
          break;
        case -58:
          sprite = static_cast<int>(Sprite::SPRITE_SIGN_DOWN);
          break;
        case -59:
          // Pipes (H+V)
          results.actor = std::make_unique<OneWayPlatform>(position, Sprite::SPRITE_GPIPE_H);
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_V);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -62:
          // Pipe (UT)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_UT);
          flags |= TILE_SOLID;
          break;
        case -63:
          // Pipe (DT)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_DT);
          flags |= TILE_SOLID;
          break;
        case -64:
          // Pipe (DL)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_DL);
          flags |= TILE_SOLID;
          break;
        case -65:
          // Pipe (UR)
          sprite = static_cast<int>(Sprite::SPRITE_GPIPE_UR);
          flags |= TILE_SOLID;
          break;
        case -66:
          sprite = static_cast<int>(Sprite::SPRITE_LEDGE_L);
          flags |= TILE_SOLID_TOP;
          break;
        case -67:
          sprite = static_cast<int>(Sprite::SPRITE_LEDGE_R);
          flags |= TILE_SOLID_TOP;
          break;
        case -69:
          sprite = static_cast<int>(Sprite::SPRITE_PURPLE_MUSHROOM);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -70:
          sprite = static_cast<int>(Sprite::SPRITE_PILLAR_2);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -77:
          if (tile_ids[i + 1] == 'n')
          {
            // Wood pillar
            sprite = static_cast<int>(Sprite::SPRITE_WOOD_PILLAR_1);
            mode = TileMode::WOOD_PILLAR;
          }
          break;
        case -78:
          sprite = static_cast<int>(Sprite::SPRITE_WOOD_V);
          flags |= TILE_SOLID;
          break;
        case -79:
          sprite = static_cast<int>(Sprite::SPRITE_WOOD_H);
          flags |= TILE_SOLID;
          break;
        case -80:
          // Hidden block
          results.actor = std::make_unique<HiddenBlock>(position);
          break;
        case -84:
          // Green mushroom
          results.actor = std::make_unique<GreenMushroom>(position);
          break;
        case -85:
          // Red mushroom
          results.actor = std::make_unique<RedMushroom>(position);
          break;
        case -86:
          // Blue mushroom
          results.actor = std::make_unique<ScoreItem>(position, Sprite::SPRITE_MUSHROOM_BLUE, SoundType::SOUND_BLUE_MUSHROOM, 1000);
          break;
        case -87:
          // Egg
          results.actor = std::make_unique<Egg>(position);
          break;
        case -88:
          // Key
          results.actor = std::make_unique<Key>(position);
          break;
        case -89:
          // Chest
          results.actor = std::make_unique<Chest>(position);
          break;
        case -90:
          // Light switch
          results.actor = std::make_unique<Switch>(position, Sprite::SPRITE_LIGHT_SWITCH_OFF, SWITCH_FLAG_LIGHTS);
          // Light switch implies level is dark
          switch_flags &= ~SWITCH_FLAG_LIGHTS;
          break;
        case -91:
          // Top of blue door
          results.actor = std::make_unique<Door>(position, LeverColor::LEVER_COLOR_B);
          break;
        case -92:
          // Top of green door
          results.actor = std::make_unique<Door>(position, LeverColor::LEVER_COLOR_G);
          break;
        case -93:
          // Top of red door
          results.actor = std::make_unique<Door>(position, LeverColor::LEVER_COLOR_R);
          break;
        case -94:
          // Blue lever
          results.actor = std::make_unique<Lever>(position, LeverColor::LEVER_COLOR_B);
          break;
        case -95:
          // Green lever
          results.actor = std::make_unique<Lever>(position, LeverColor::LEVER_COLOR_G);
          break;
        case -96:
          // Red lever
          results.actor = std::make_unique<Lever>(position, LeverColor::LEVER_COLOR_R);
          break;
        case -107:
          // Yellow fence (mid)
          sprite = static_cast<int>(Sprite::SPRITE_FENCE_Y_MID);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -108:
          // Yellow fence (L)
          sprite = static_cast<int>(Sprite::SPRITE_FENCE_Y_L);
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -110:
          // Nukage with a bone
          results.hazard = std::make_unique<Nukage>(position, Sprite::SPRITE_NUKAGE_BONE);
          break;
        case -111:
          // Nukage
          results.hazard = std::make_unique<Nukage>(position, Sprite::SPRITE_NUKAGE_2);
          break;
        case -112:
          sprite = static_cast<int>(Sprite::SPRITE_COLUMN);
          break;
        case -113:
          if (tile_ids[i + 1] == 'n')
          {
            // -113 nnn = bottom of volcano
            results.actor =
              std::make_unique<BasicTile>(position + geometry::Position{VOLCANO_DX, 0}, Sprite::SPRITE_VOLCANO_BOTTOM_1, VOLCANO_PARALLAX);
            mode = TileMode::VOLCANO;
            volcano_sprite = static_cast<int>(Sprite::SPRITE_VOLCANO_BOTTOM_1) + 1;
          }
          break;
        case -114:
          if (tile_ids[i + 1] == 'n')
          {
            // -114 n = top of volcano
            results.actor =
              std::make_unique<BasicTile>(position + geometry::Position{VOLCANO_DX, 0}, Sprite::SPRITE_VOLCANO_TOP_1, VOLCANO_PARALLAX);
            mode = TileMode::VOLCANO;
            volcano_sprite = static_cast<int>(Sprite::SPRITE_VOLCANO_TOP_1) + 1;
          }
          break;
        case -116:
          // Gravity
          results.actor = std::make_unique<Gravity>(position);
          break;
        case -117:
          // Candle
          results.actor = std::make_unique<ScoreItem>(position, Sprite::SPRITE_CANDLE, SoundType::SOUND_PICKUP_GUN, 1000);
          break;
        case -119:
          // Pipe in hole (H)
          sprite = static_cast<int>(Sprite::SPRITE_HOLE_PIPE_H);
          break;
        case -118:
          // Pipe in hole (V)
          sprite = static_cast<int>(Sprite::SPRITE_HOLE_PIPE_V);
          break;
        case -120:
          if (tile_ids[i - w] == -120)
          {
            // Hanging flower
            sprite = static_cast<int>(Sprite::SPRITE_HANGING_FLOWER);
          }
          else
          {
            // Hanging leaves
            sprite = static_cast<int>(Sprite::SPRITE_HANGING_LEAVES);
          }
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -121:
          // Vine
          if (i < w * (h - 1) && tile_ids[i + w] == -121)
          {
            // Continuing vine
            sprite = static_cast<int>(Sprite::SPRITE_VINE);
          }
          else
          {
            // Vine loop
            sprite = static_cast<int>(Sprite::SPRITE_VINE_LOOP);
          }
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -122:
          // Small chains
          if (i < w * (h - 1) && tile_ids[i + w] == -122)
          {
            // Continuing chains
            sprite = static_cast<int>(Sprite::SPRITE_SMALL_CHAINS);
          }
          else
          {
            // Chain end
            sprite = static_cast<int>(Sprite::SPRITE_SMALL_CHAINS_END);
          }
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -123:
          // Big chains
          if (i < w * (h - 1) && tile_ids[i + w] == -123)
          {
            // Continuing chains
            sprite = static_cast<int>(Sprite::SPRITE_BIG_CHAINS);
          }
          else
          {
            // Chain end
            sprite = static_cast<int>(Sprite::SPRITE_BIG_CHAINS_HOOK);
          }
          flags |= TILE_RENDER_IN_FRONT;
          break;
        case -124:
          // Right laser
          results.hazard = std::make_unique<Laser>(position, false);
          break;
        case -126:
          // Right laser
          results.hazard = std::make_unique<Laser>(position, true);
          break;
        case -128:
          // Sector alpha sign
          sprite = static_cast<int>(Sprite::SPRITE_SECTOR_ALPHA_SIGN_TOP_1);
          flags |= TILE_SOLID_TOP | TILE_RENDER_IN_FRONT;
          mode = TileMode::SECTOR_SIGN;
          break;
        default:
          LOG_INFO("Unknown tile on level %d (%d,%d) tile_id=%d (%c)",
                   static_cast<int>(level_id),
                   position.x() / 16,
                   position.y() / 16,
                   tile_id,
                   static_cast<char>(tile_id));
          results.tile_unknown = true;
          break;
      }
      break;
  }
  if (sprite == -1 && flags == 0)
  {
    tile = Tile::INVALID;
  }
  else
  {
    tile = Tile(sprite, sprite_count, flags);
  }
  results.tile = tile;
  results.mode = mode;
  return results;
}
}
