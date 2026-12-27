#include "actor.h"

#include "level.h"
#include "player.h"
#include <cmath>

std::vector<geometry::Rectangle> Actor::create_detection_rects(const int dx,
                                                               const int dy,
                                                               const Level& level,
                                                               const bool include_self,
                                                               int max_len,
                                                               const bool ignore_collision) const
{
  // Create rectangles originating from this actor extending toward a cardinal direction,
  // until there is a solid collision.
  std::vector<geometry::Rectangle> rects;
  // Note about max len: to preserve original behaviour where
  // detection can't happen off-screen, we limit max len to half
  // the screen size (320:200 / 16 / 2 + 1 = 11:7), growing to full
  // screen size if the direction is at the opposite edge of the level.
  if (dx == 1)
  {
    // right
    int y = position.y();
    if (max_len == 0)
    {
      max_len = 11 + std::max(0, position.x() / 16 + 11 - level.width);
    }
    for (int remain = size.y(); remain > 0; remain -= 16)
    {
      const int h = std::min(remain, 16);
      geometry::Rectangle r{position.x() + (include_self ? 0 : size.x()), y, 0, h};
      y += h;
      for (int count = 1;; count++)
      {
        auto r_new = r;
        r_new.size += geometry::Size{16, 0};
        // TODO: check camera for inside
        if ((!ignore_collision && level.collides_solid(r_new.position, r_new.size)) ||
            !geometry::is_inside(r_new, geometry::Rectangle(0, 0, level.width * 16, level.height * 16)) ||
            (max_len > 0 && count >= max_len))
        {
          rects.push_back(r);
          break;
        }
        r = r_new;
      }
    }
  }
  else if (dx == -1)
  {
    // left
    int y = position.y();
    if (max_len == 0)
    {
      max_len = 11 + std::max(0, 11 - position.x() / 16);
    }
    for (int remain = size.y(); remain > 0; remain -= 16)
    {
      const int h = std::min(remain, 16);
      geometry::Rectangle r{position.x() + (include_self ? size.x() : 0), y, 0, h};
      y += h;
      for (int count = 1;; count++)
      {
        auto r_new = r;
        r_new.position -= geometry::Position{16, 0};
        r_new.size += geometry::Size{16, 0};
        if ((!ignore_collision && level.collides_solid(r_new.position, r_new.size)) ||
            !geometry::is_inside(r_new, geometry::Rectangle(0, 0, level.width * 16, level.height * 16)) ||
            (max_len > 0 && count >= max_len))
        {
          rects.push_back(r);
          break;
        }
        r = r_new;
      }
    }
  }
  else if (dy == 1)
  {
    // down
    int x = position.x();
    if (max_len == 0)
    {
      max_len = 7 + std::max(0, position.y() / 16 - (level.height - 7));
    }
    for (int remain = size.x(); remain > 0; remain -= 16)
    {
      const int w = std::min(remain, 16);
      geometry::Rectangle r{x, position.y() + (include_self ? 0 : 16), w, 0};
      x += w;
      for (int count = 1;; count++)
      {
        auto r_new = r;
        r_new.size += geometry::Size{0, 16};
        if ((!ignore_collision && level.collides_solid(r_new.position, r_new.size)) ||
            !geometry::is_inside(r_new, geometry::Rectangle(0, 0, level.width * 16, level.height * 16)) ||
            (max_len > 0 && count >= max_len))
        {
          rects.push_back(r);
          break;
        }
        r = r_new;
      }
    }
  }
  else if (dy == -1)
  {
    // up
    int x = position.x();
    if (max_len == 0)
    {
      max_len = 7 + std::max(0, 7 - position.y() / 16);
    }
    for (int remain = size.x(); remain > 0; remain -= 16)
    {
      const int w = std::min(remain, 16);
      geometry::Rectangle r{x, position.y() + (include_self ? 16 : 0), w, 0};
      x += w;
      for (int count = 1;; count++)
      {
        auto r_new = r;
        r_new.position -= geometry::Position{0, 16};
        r_new.size += geometry::Size{0, 16};
        if ((!ignore_collision && level.collides_solid(r_new.position, r_new.size)) ||
            !geometry::is_inside(r_new, geometry::Rectangle(0, 0, level.width * 16, level.height * 16)) ||
            (max_len > 0 && count >= max_len))
        {
          rects.push_back(r);
          break;
        }
        r = r_new;
      }
    }
  }
  return rects;
}

bool Lever::interact(AbstractSoundManager& sound_manager, Level& level)
{
  if (!level.lever_on.test(static_cast<size_t>(color_)))
  {
    level.lever_on.set(static_cast<size_t>(color_));
    sound_manager.play_sound(SoundType::SOUND_LEVER);
    return true;
  }
  return false;
}

std::vector<ObjectDef> Lever::get_sprites(const Level& level) const
{
  const int sprite =
    static_cast<int>(Sprite::SPRITE_LEVER_R_OFF) + level.lever_on.test(static_cast<size_t>(color_)) + 2 * static_cast<int>(color_);
  return {{position, sprite, false}};
}

bool Door::is_solid(const Level& level) const
{
  return !level.lever_on.test(static_cast<size_t>(color_));
}

std::vector<ObjectDef> Door::get_sprites(const Level& level) const
{
  if (level.lever_on.test(static_cast<size_t>(color_)))
  {
    // Open
    const int sprite = static_cast<int>(Sprite::SPRITE_DOOR_OPEN_R_1) + 2 * static_cast<int>(color_);
    return {
      {position, sprite, false},
      {position + geometry::Position(0, 16), sprite + 1, false},
    };
  }
  else
  {
    // Closed
    const int sprite = static_cast<int>(Sprite::SPRITE_DOOR_CLOSED_R_1) + static_cast<int>(color_);
    return {
      {position, sprite, false},
      {position + geometry::Position(0, 16), sprite + 4, false},
    };
  }
}

bool Switch::interact(AbstractSoundManager& sound_manager, Level& level)
{
  level.switch_flags ^= switch_flag_;
  sound_manager.play_sound(SoundType::SOUND_SWITCH);
  return true;
}

std::vector<ObjectDef> Switch::get_sprites(const Level& level) const
{
  return {{position, static_cast<int>(sprite_) + static_cast<int>(!!(level.switch_flags & switch_flag_)), false}};
}

TouchType Chest::on_touch([[maybe_unused]] const Player& player, AbstractSoundManager& sound_manager, Level& level)
{
  if (!level.has_key || collected_)
  {
    return TouchType::TOUCH_TYPE_NONE;
  }
  collected_ = true;
  sound_manager.play_sound(SoundType::SOUND_CHEST);
  level.actors.emplace_back(new OpenChest(position));
  return TouchType::TOUCH_TYPE_NONE;
}

std::vector<ObjectDef> Chest::get_sprites([[maybe_unused]] const Level& level) const
{
  return {{position, static_cast<int>(collected_ ? Sprite::SPRITE_CHEST_OPEN : Sprite::SPRITE_CHEST_CLOSED), false}};
}

void BumpPlatform::on_collide(const Player& player, AbstractSoundManager& sound_manager, Level& level)
{
  // Only accept collisions from below
  if (player.jumping && player.position.y() >= position.y() + size.y())
  {
    if (has_crystal_)
    {
      sound_manager.play_sound(SoundType::SOUND_SECRET_CRYSTAL);
      has_crystal_ = false;
      level.actors.emplace_back(new HiddenCrystal(position));
    }
    frame_ = 8;
  }
}

std::vector<ObjectDef> BumpPlatform::get_sprites([[maybe_unused]] const Level& level) const
{
  const int dy = frame_ > 4 ? frame_ - 9 : -frame_;
  return {{position + geometry::Position(0, dy), static_cast<int>(sprite_), false}};
}

void BumpPlatform::update([[maybe_unused]] AbstractSoundManager& sound_manager,
                          [[maybe_unused]] const geometry::Rectangle& player_rect,
                          [[maybe_unused]] Level& level)
{
  if (frame_ > 0)
  {
    frame_--;
  }
}

bool ClearBlock::on_hit([[maybe_unused]] const geometry::Rectangle& rect,
                        AbstractSoundManager& sound_manager,
                        [[maybe_unused]] const geometry::Rectangle& player_rect,
                        [[maybe_unused]] Level& level,
                        [[maybe_unused]] const bool power)
{
  is_alive_ = false;
  sound_manager.play_sound(SoundType::SOUND_CLEAR_BLOCK);
  return true;
}

TouchType HiddenBlock::on_touch(const Player& player, [[maybe_unused]] AbstractSoundManager& sound_manager, [[maybe_unused]] Level& level)
{
  if (player.jumping)
  {
    is_hidden_ = false;
  }
  return TouchType::TOUCH_TYPE_NONE;
}

void HiddenCrystal::update([[maybe_unused]] AbstractSoundManager& sound_manager,
                           [[maybe_unused]] const geometry::Rectangle& player_rect,
                           Level& level)
{
  frame_--;
  position += geometry::Position{0, dy_};
  dy_++;
  if (dy_ > 0 && level.collides_solid(position, size))
  {
    // Shift up so it is not intersecting
    while (level.collides_solid(position, size))
    {
      position -= geometry::Position{0, 1};
    }
    // bounce up
    dy_ = -dy_ + 5;
  }
}

void AirTank::update([[maybe_unused]] AbstractSoundManager& sound_manager,
                     [[maybe_unused]] const geometry::Rectangle& player_rect,
                     Level& level)
{
  if (!is_alive_)
  {
    level.no_air = true;
    return;
  }
  frame_++;
  if (frame_ == 4)
  {
    frame_ = 0;
  }
}

std::vector<ObjectDef> AirTank::get_sprites([[maybe_unused]] const Level& level) const
{
  return {{position,
           top_ ? static_cast<int>(Sprite::SPRITE_AIR_TANK_TOP_1) + frame_ / 2 : static_cast<int>(Sprite::SPRITE_AIR_TANK_BOTTOM),
           false}};
}

bool AirTank::on_hit([[maybe_unused]] const geometry::Rectangle& rect,
                     [[maybe_unused]] AbstractSoundManager& sound_manager,
                     [[maybe_unused]] const geometry::Rectangle& player_rect,
                     [[maybe_unused]] Level& level,
                     [[maybe_unused]] const bool power)
{
  is_alive_ = false;
  return true;
}

bool Egg::on_hit([[maybe_unused]] const geometry::Rectangle& rect,
                 [[maybe_unused]] AbstractSoundManager& sound_manager,
                 [[maybe_unused]] const geometry::Rectangle& player_rect,
                 Level& level,
                 [[maybe_unused]] const bool power)
{
  is_alive_ = false;
  // Spawn BONUS
  // 10k for the S
  const Sprite sprite = static_cast<Sprite>(static_cast<int>(Sprite::SPRITE_BONUS) + level.bonus_counter);
  const bool last_bonus = level.bonus_counter == 4;
  level.actors.emplace_back(
    new ScoreItem(position, sprite, last_bonus ? SoundType::SOUND_10K : SoundType::SOUND_PICKUP_GUN, last_bonus ? 10000 : 100));
  level.bonus_counter++;
  return true;
}

void Earth::update([[maybe_unused]] AbstractSoundManager& sound_manager,
                   [[maybe_unused]] const geometry::Rectangle& player_rect,
                   [[maybe_unused]] Level& level)
{
  ticks_++;
  if (!moving_)
    return;
  const int earth_orbit_radius = (20 - 5) * 16 / 2;
  position = geometry::Position(19 * 16 / 2 + static_cast<int>(sin(ticks_ / 500.0 - M_PI_2) * earth_orbit_radius), position.y());
}

void Moon::update([[maybe_unused]] AbstractSoundManager& sound_manager,
                  [[maybe_unused]] const geometry::Rectangle& player_rect,
                  [[maybe_unused]] Level& level)
{
  ticks_++;
  constexpr int moon_orbit_radius = 2 * 16;
  constexpr double moon_orbit_period = 30.0;
  position = geometry::Position(earth_.position.x() + static_cast<int>(sin(ticks_ / moon_orbit_period) * moon_orbit_radius), position.y());
  in_front_ = cos(ticks_ / moon_orbit_period) <= 0;
}
