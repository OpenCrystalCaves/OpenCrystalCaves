#include "game_impl.h"

#include <array>
#include <cstdint>
#include <sstream>

#include "constants.h"
#include "level_loader.h"
#include "logger.h"
#include "misc.h"

#define MAX_AMMO 99
#define AMMO_AMOUNT 5

std::unique_ptr<Game> Game::create()
{
  return std::make_unique<GameImpl>();
}

bool GameImpl::init(AbstractSoundManager& sound_manager,
                    const ExeData& exe_data,
                    const LevelId level,
                    const PlayerState& player_state,
                    const LevelId previous_level)
{
  objects_.clear();
  sound_manager_ = &sound_manager;
  level_ = LevelLoader::load(exe_data, level, player_state);
  if (!level_)
  {
    return false;
  }

  player_ = Player();
  player_.position = level_->get_player_start_pos(previous_level);
  entering_level = level;
  if (level == LevelId::INTRO)
  {
    player_.move_type = MoveType::SPACE_STALL;
  }
  else if (level == LevelId::FINALE)
  {
    player_.move_type = MoveType::SPACE_TRANSFER;
  }

  score_ = player_state.score;
  num_ammo_ = player_state.ammo;

  missile_.alive = false;

  return true;
}

void GameImpl::update(unsigned game_tick, const PlayerInput& player_input)
{
  // Clear objects_
  objects_.clear();

  // Update the level (e.g. moving platforms and other objects)
  // TODO: don't update enemies off screen
  update_level();
  update_actors();
  update_missile();
  update_enemies(game_tick);
  update_hazards(game_tick);

  // Hurt player when colliding enemy/hazards
  const auto prect = geometry::Rectangle(player_.position, player_.size);
  if (player_.stop_tick == 0)
  {
    for (auto&& enemy : level_->enemies)
    {
      if (geometry::isColliding(prect, geometry::Rectangle(enemy->position, enemy->size)))
      {
        touch_actor(*enemy);
        if (player_.tough_tick > 0)
        {
          enemy->on_hit(prect, *sound_manager_, prect, *level_, true);
        }
      }
    }
    for (auto&& hazard : level_->hazards)
    {
      if (geometry::isColliding(prect, geometry::Rectangle(hazard->position, hazard->size)))
      {
        touch_actor(*hazard);
      }
    }
  }

  // Update actor last as they may be affected by touch/hazards
  update_player(player_input);
}

std::wstring GameImpl::get_debug_info() const
{
  std::wostringstream oss;

  oss << L"player position: (" << player_.position.x() << L", " << player_.position.y() << L")\n";
  oss << L"player velocity: (" << player_.velocity.x() << L", " << player_.velocity.y() << L")\n";
  oss << L"player collide: " << (player_.collide_x ? L"x " : L"_ ") << (player_.collide_y ? L"y" : L"_") << L"\n";
  oss << L"player walking: " << (player_.walking ? L"true" : L"false") << L"\n";
  oss << L"player jumping: " << (player_.jumping ? L"true" : L"false") << L"\n";
  oss << L"player falling: " << (player_.falling ? L"true" : L"false") << L"\n";
  oss << L"player shooting: " << (player_.shooting ? L"true" : L"false") << "\n";
  oss << L"missile alive: " << (missile_.alive ? L"true" : L"false") << L"\n";
  oss << L"missile position: (" << missile_.position.x() << L", " << missile_.position.y() << L")\n";

  return oss.str();
}

void GameImpl::update_level()
{
  level_->dv = geometry::Position();

  // Update all MovingPlatforms
  for (auto& platform : level_->moving_platforms)
  {
    // Update platform
    const auto player_on_platform = (player_.position.y() + player_.size.y() == platform.position.y()) &&
      (player_.position.x() < platform.position.x() + SPRITE_W) && (player_.position.x() + player_.size.x() > platform.position.x());

    platform.update(*level_);

    // Move player if standing on platform
    if (player_on_platform)
    {
      // Only move player if not colliding with any static objects
      const auto new_player_pos = player_.position + platform.get_velocity(*level_);
      if (!level_->collides_solid(new_player_pos, player_.size))
      {
        player_.position = new_player_pos;
      }
    }
  }

  // Add moving platforms to objects_
  for (auto& platform : level_->moving_platforms)
  {
    objects_.emplace_back(platform.position, platform.get_sprite());
  }

  // Add entrances
  for (auto& entrance : level_->entrances)
  {
    if (entrance.state != EntranceState::COMPLETE)
    {
      entrance.state = geometry::isColliding({player_.position, player_.size}, {entrance.position, SPRITE_W, SPRITE_H})
        ? EntranceState::OPEN
        : EntranceState::CLOSED;
      if (entrance.state == EntranceState::OPEN)
      {
        if (entering_level != static_cast<LevelId>(entrance.level))
        {
          sound_manager_->play_sound(SoundType::SOUND_ENTER_LEVEL);
        }
        entering_level = static_cast<LevelId>(entrance.level);
      }
    }
    entrance.update();
    objects_.emplace_back(entrance.position, entrance.get_sprite(), 1, false, 0);
  }

  // Add exit
  if (level_->exit)
  {
    if (!level_->exit->open)
    {
      const bool can_exit = !level_->has_crystals || level_->crystals <= 0;
      level_->exit->open =
        can_exit && geometry::isColliding({player_.position, player_.size}, {level_->exit->position, SPRITE_W, 2 * SPRITE_H});
      if (level_->exit->open)
      {
        entering_level = static_cast<LevelId>(LevelId::MAIN_LEVEL);
        sound_manager_->play_sound(SoundType::SOUND_EXIT_LEVEL);
      }
    }
    level_->exit->update();
    for (const auto& sprite_pos : level_->exit->get_sprites())
    {
      objects_.emplace_back(
        sprite_pos.position, sprite_pos.sprite_id, 1, false, sprite_pos.bright ? static_cast<int>(ObjectFlags::BRIGHT) : 0);
    }
  }

  // Falling rocks
  if (level_->falling_rock_ticks == 0)
  {
    for (const auto& area : level_->falling_rocks_areas)
    {
      if (geometry::isColliding(area, player_.rect()))
      {
        level_->falling_rock_ticks = 40;
        // Spawn inside detection area
        level_->hazards.emplace_back(new FallingRock({area.position.x() + static_cast<int>(rand() % area.size.x()), 0}));
      }
    }
  }
  if (level_->falling_rock_ticks > 0)
  {
    level_->falling_rock_ticks--;
  }
}

void GameImpl::update_player(const PlayerInput& player_input)
{
  /**
   * Update player information based on input
   */

  if (entering_level != level_->level_id)
  {
    return;
  }
  if (level_->no_air && player_.dying_tick == 0 && player_.health_ > 0)
  {
    // TODO: message
    // TODO: death type
    player_.dying_tick = 48;
    player_.health_ = 0;
  }

  /**
   * 1. Update player information based on input
   */

  // Check cheat codes
  if (player_input.noclip_pressed)
  {
    player_.noclip = !player_.noclip;
    player_.falling = true;
    player_.velocity = Vector<int>(0, 0);
    sound_manager_->play_sound(SoundType::SOUND_STALACTITE_FALL);
    LOG_DEBUG("Player noclip %s", player_.noclip ? "ON" : "OFF");
  }
  if (player_input.ammo_pressed)
  {
    num_ammo_ = 40;
    sound_manager_->play_sound(SoundType::SOUND_PICKUP_GUN);
    LOG_DEBUG("Extra ammo");
  }
  if (player_input.godmode_pressed)
  {
    player_.godmode = !player_.godmode;
    sound_manager_->play_sound(SoundType::SOUND_POWER_FIRE);
    LOG_DEBUG("God mode %s", player_.godmode ? "ON" : "OFF");
  }
  if (player_input.reverse_gravity_pressed && player_.godmode)
  {
    level_->reverse_gravity();
    sound_manager_->play_sound(SoundType::SOUND_SWITCH);
    LOG_DEBUG("Reverse gravity %s", level_->gravity < 0 ? "ON" : "OFF");
  }

  // Check left / right
  if ((player_input.left && player_input.right) || (!player_input.left && !player_input.right))
  {
    player_.walking = false;
    player_.stand_tick += 1u;
  }
  else if (player_.walking &&
           ((player_input.right && player_.direction == Player::Direction::right) ||
            (player_input.left && player_.direction == Player::Direction::left)))
  {
    // Player is still walking in the same direction, just update walk tick
    player_.walk_tick += 1u;
  }
  else if ((player_input.left || player_input.right) && player_.recoil_tick == 0)
  {
    // Player started to walk
    player_.walking = true;
    player_.walk_tick = 0u;
    player_.stand_tick = 0u;

    // Set direction
    player_.direction = player_input.right ? Player::Direction::right : Player::Direction::left;
  }

  // Check up / down (noclip)
  const int y_vel = player_.free_vel();
  if (y_vel)
  {
    if (player_input.up)
    {
      player_.velocity = Vector<int>(player_.velocity.x(), -y_vel);
    }
    else if (player_input.down)
    {
      player_.velocity = Vector<int>(player_.velocity.x(), y_vel);
    }
    else
    {
      player_.velocity = Vector<int>(player_.velocity.x(), 0);
    }
  }

  // Check jump
  if (player_.move_type == MoveType::HUMAN)
  {
    // Slight coyote time
    if (player_input.jump && !player_.jumping && player_.ungrounded_tick < 2)
    {
      // Player wants to jump
      player_.jumping = true;
      player_.jump_tick = 0u;
      player_.position = geometry::Position(player_.position.x(), player_.ground_y);
    }
    else if (player_.jumping)
    {
      // Player still jumping
      player_.jump_tick += 1u;
    }
  }
  else
  {
    if (player_input.jump)
    {
      if (!player_.jumping)
      {
        player_.jumping = true;
        player_.jump_tick = 0u;
      }
      else
      {
        // Player still jumping
        player_.jump_tick += 1u;
      }
    }
    else
    {
      player_.jumping = false;
    }
  }

  // Check shooting/interacting
  bool interacted = false;
  if (player_input.shoot)
  {
    const auto rect = geometry::Rectangle(player_.position, player_.size);
    for (auto&& a : level_->actors)
    {
      if (geometry::isColliding(rect, geometry::Rectangle(a->position, a->size)) && a->interact(*sound_manager_, *level_))
      {
        interacted = true;
        break;
      }
    }
  }
  if (!interacted)
  {
    player_.shooting = player_input.shoot;
  }

  player_.update(*sound_manager_, *level_);
}

void GameImpl::update_missile()
{
  // Update particles (explosions etc.)
  for (auto it = level_->particles.begin(); it != level_->particles.end();)
  {
    auto p = it->get();
    p->update();

    if (!p->is_alive())
    {
      it = level_->particles.erase(it);
    }
    else
    {
      objects_.emplace_back(p->position, p->get_sprite(), 1, false, 0);
      it++;
    }
  }

  if (missile_.update(*sound_manager_, player_.rect(), *level_))
  {
    level_->particles.emplace_back(new Explosion(missile_.position, Explosion::sprites_explosion));
  }

  // Player wants to shoot new missile
  if (player_.shooting && !missile_.is_in_cooldown())
  {
    if (num_ammo_ > 0 || player_.godmode || player_.power_tick > 0)
    {
      missile_.init(*sound_manager_, player_);

      if (!player_.godmode && player_.power_tick == 0)
      {
        num_ammo_ -= 1;
      }
      player_.recoil_tick = level_->recoil;
    }
    else
    {
      sound_manager_->play_sound(SoundType::SOUND_NO_AMMO);
    }
  }

  // Add missile to objects_ if alive
  if (missile_.alive)
  {
    objects_.emplace_back(missile_.position, missile_.get_sprite(), missile_.get_num_sprites(), false, 0);
  }
}

void GameImpl::update_enemies(unsigned game_tick)
{
  // Iterate by index as we may add/remove enemies while updating
  for (int i = 0; i < static_cast<int>(level_->enemies.size()); i++)
  {
    auto e = level_->enemies[i].get();
    if (player_.stop_tick == 0)
    {
      // TODO: When enemy getting hit and not dying the enemy sprite should turn white for
      //       some time. All colors except black in the sprite should become white.
      //       This is applicable for when the player gets hit as well
      //       Modify the sprite on the fly / some kind of filter, or pre-create white sprites
      //       for all player and enemy sprite when loading sprites?
      e->update(*sound_manager_, player_.rect(), *level_);
    }

    // Check if enemy died
    if (!e->is_alive())
    {
      e->on_death(*sound_manager_, *level_);
      // Death explosion
      auto explosion_sprites = e->get_explosion_sprites();
      if (explosion_sprites && !missile_.killed_enemy)
      {
        level_->particles.emplace_back(new Explosion(e->position, *explosion_sprites));
      }

      // Give score
      score_ += e->get_points();
      // Don't even bother showing score particle unless it is high enough (>= 1000?)
      if (e->get_points() >= 1000)
      {
        level_->particles.emplace_back(new ScoreParticle(e->position, e->get_points()));
      }

      // Remove enemy
      level_->enemies.erase(level_->enemies.begin() + i);
      i--;
    }
    else
    {
      // Blink if time is stopped
      // Blink faster when the effect is about to wear off
      if (get_player().stop_tick == 0 || (get_player().stop_tick < 2 * FPS / FRAMES_PER_TICK ? (game_tick % 4) < 3 : (game_tick % 10) < 7))
      {
        for (const auto& sprite_pos : e->get_sprites(*level_))
        {
          objects_.emplace_back(sprite_pos.position,
                                sprite_pos.sprite_id,
                                1,
                                false,
                                (sprite_pos.bright ? static_cast<int>(ObjectFlags::BRIGHT) : 0) +
                                  (e->is_render_in_front() ? static_cast<int>(ObjectFlags::RENDER_IN_FRONT) : 0),
                                e->parallax());
        }
      }
    }
  }
}

void GameImpl::update_hazards(unsigned game_tick)
{
  for (int i = 0; i < static_cast<int>(level_->hazards.size());)
  {
    auto h = level_->hazards[i].get();
    if (player_.stop_tick == 0)
    {
      h->update(*sound_manager_, player_.rect(), *level_);
    }

    // Check if hazard died
    if (!h->is_alive())
    {
      level_->hazards.erase(level_->hazards.begin() + i);
    }
    else
    {
      // Blink if time is stopped
      // Blink faster when the effect is about to wear off
      if (get_player().stop_tick == 0 || (get_player().stop_tick < 2 * FPS / FRAMES_PER_TICK ? (game_tick % 4) < 3 : (game_tick % 10) < 7))
      {
        for (const auto& sprite_pos : h->get_sprites(*level_))
        {
          objects_.emplace_back(sprite_pos.position,
                                sprite_pos.sprite_id,
                                1,
                                false,
                                (sprite_pos.bright ? static_cast<int>(ObjectFlags::BRIGHT) : 0) +
                                  (h->is_render_in_front() ? static_cast<int>(ObjectFlags::RENDER_IN_FRONT) : 0),
                                h->parallax());
        }
      }
      i++;
    }
  }
}

void GameImpl::update_actors()
{
  const auto prect = geometry::Rectangle(player_.position, player_.size);
  for (auto it = level_->actors.begin(); it != level_->actors.end();)
  {
    auto a = it->get();
    a->update(*sound_manager_, player_.rect(), *level_);
    if (geometry::isColliding(prect, geometry::Rectangle(a->position, a->size)))
    {
      touch_actor(*a);
    }
    // Check if actor died
    if (!a->is_alive())
    {
      // Give score
      if (a->get_points() > 0)
      {
        LOG_DEBUG("Actor death gives score: %d", a->get_points());
        score_ += a->get_points();
        level_->particles.emplace_back(new ScoreParticle(a->position, a->get_points()));
      }
      it = level_->actors.erase(it);
    }
    else
    {
      for (const auto& sprite_pos : a->get_sprites(*level_))
      {
        objects_.emplace_back(sprite_pos.position,
                              sprite_pos.sprite_id,
                              1,
                              false,
                              (sprite_pos.bright ? static_cast<int>(ObjectFlags::BRIGHT) : 0) +
                                (a->is_render_in_front() ? static_cast<int>(ObjectFlags::RENDER_IN_FRONT) : 0),
                              a->parallax());
      }
      it++;
    }
  }
}

void GameImpl::touch_actor(Actor& actor)
{
  const auto touch_type = actor.on_touch(player_, *sound_manager_, *level_);
  switch (touch_type)
  {
    case TouchType::TOUCH_TYPE_NONE:
      break;
    case TouchType::TOUCH_TYPE_AMMO:
      LOG_DEBUG("Player took ammo");
      num_ammo_ += AMMO_AMOUNT;

      // 99 is max ammo
      num_ammo_ = num_ammo_ > MAX_AMMO ? MAX_AMMO : num_ammo_;
      break;
    case TouchType::TOUCH_TYPE_POWER:
      LOG_DEBUG("Player took item of type power");
      // Last 16 seconds
      player_.power_tick = 16 * FPS / FRAMES_PER_TICK;
      break;
    case TouchType::TOUCH_TYPE_GRAVITY:
      LOG_DEBUG("Player took item of type gravity");
      // Last 11 seconds
      player_.gravity_tick = 11 * FPS / FRAMES_PER_TICK;
      break;
    case TouchType::TOUCH_TYPE_STOP:
      LOG_DEBUG("Player took item of type stop");
      // Last 21 seconds
      player_.stop_tick = 21 * FPS / FRAMES_PER_TICK;
      break;
    case TouchType::TOUCH_TYPE_KEY:
      LOG_DEBUG("Player took key");
      level_->has_key = true;
      break;
    case TouchType::TOUCH_TYPE_HURT:
      LOG_DEBUG("Player got hurt");
      player_.hurt(touch_type);
      break;
    case TouchType::TOUCH_TYPE_CRUSHING:
      LOG_DEBUG("Player got crushed");
      player_.hurt(touch_type);
      break;
    case TouchType::TOUCH_TYPE_DIE:
      LOG_DEBUG("Player died");
      player_.health_ = 0;
      break;
    case TouchType::TOUCH_TYPE_GREEN_MUSHROOM:
      LOG_DEBUG("Player ate green mushroom");
      // TODO: message
      // TODO: death type
      player_.health_ = 0;
      break;
    case TouchType::TOUCH_TYPE_RED_MUSHROOM:
      LOG_DEBUG("Player ate red mushroom");
      // Last 16 seconds
      player_.tough_tick = 16 * FPS / FRAMES_PER_TICK;
      break;
    default:
      LOG_ERROR("unknown touch type");
      break;
  }
}
