#include "enemy_view.h"

#include <algorithm>
#include <cmath>

#include "../../common_src/define.h"

EnemyView::EnemyView(SDL2pp::Renderer &renderer, Loader &loader)
    : renderer(renderer), loader(loader) {}

void EnemyView::draw(const std::vector<EnemyState> &enemies,
                     const PlayerState &self, Camera &camera, int &it) {
  if (enemies.size() < anims.size()) {
    anims.clear();
  }

  for (size_t i = 0; i < enemies.size(); ++i) {
    const EnemyState &enemy = enemies[i];

    auto [it_map, inserted] = anims.try_emplace(
        i, EnemyAnim{enemy.x, enemy.y, enemy.health, -100, it, false,
                     EnemyAnimState::MOVEMENT});
    EnemyAnim &anim = it_map->second;

    if (!inserted) {
      update_anim_state(enemy, anim, self, it);
    }

    switch (enemy.kind) {
    case EnemyKind::SKELETON:
      draw_skeleton(enemy, anim, camera, it);
      break;
    case EnemyKind::ORC:
        draw_orc(enemy, anim, camera, it);
        break;
    case EnemyKind::VAMPIRE:
        draw_vampite(enemy, anim, camera, it);
        break;
    case EnemyKind::SKULL:
        draw_skull(enemy, anim, camera, it);
        break;
    default:
      break;
    }
  }
}

EnemyAnimState EnemyView::update_anim_state(const EnemyState &enemy,
                                            EnemyAnim &anim,
                                            const PlayerState &self, int it) {
  float dx = enemy.x - anim.x;
  float dy = enemy.y - anim.y;

  if (std::abs(dx) > 0.001f) {
    anim.flip_left = (dx < 0.0f);
  }
  if (std::abs(dx) > 0.001f || std::abs(dy) > 0.001f) {
    anim.last_move_it = it;
  }

  // 1. Muerte
  if (enemy.health <= 0) {
    if (anim.state != EnemyAnimState::DEAD) {
      anim.state = EnemyAnimState::DEAD;
      anim.state_start_it = it;
    }
  }
  // 2. Recibió daño
  else if (enemy.health < anim.last_health) {
    anim.state = EnemyAnimState::TAKE_DAMAGE;
    anim.state_start_it = it;
  }
  // 3. Si está en medio de la animación de daño, dejarla terminar
  else if (anim.state == EnemyAnimState::TAKE_DAMAGE &&
           (it - anim.state_start_it) < SKELETON_DAMAGE_FRAMES * FRAME_TICKS) {
    // sigue en TAKE_DAMAGE
  }
  // 4. Ataque cuerpo a cuerpo si está cerca del jugador
  else {
    float dist = std::max(std::abs(enemy.x - self.x), std::abs(enemy.y - self.y));
    if (dist <= 1.2f) {
      if (anim.state != EnemyAnimState::ATTACK) {
        anim.state = EnemyAnimState::ATTACK;
        anim.state_start_it = it;
      }
      anim.flip_left = (self.x < enemy.x);
    } else {
      anim.state = EnemyAnimState::MOVEMENT;
    }
  }

  anim.x = enemy.x;
  anim.y = enemy.y;
  anim.last_health = enemy.health;
  return anim.state;
}

void EnemyView::draw_skeleton(const EnemyState &enemy, const EnemyAnim &anim,
                              Camera &camera, int it) {
  switch (anim.state) {
  case EnemyAnimState::MOVEMENT:
    draw_movement("skeleton_movement", SKELETON_MOVE_FRAMES, enemy, anim,
                  camera, it);
    break;
  case EnemyAnimState::ATTACK:
    draw_attack("skeleton_attack", SKELETON_ATTACK_FRAMES, enemy, anim, camera,
                it);
    break;
  case EnemyAnimState::TAKE_DAMAGE:
    draw_take_damage("skeleton_take_damage", SKELETON_DAMAGE_FRAMES, enemy,
                     anim, camera, it);
    break;
  case EnemyAnimState::DEAD:
    draw_dead("skeleton_death", SKELETON_DEAD_FRAMES, enemy, anim, camera, it);
    break;
  }
}
void EnemyView::draw_orc(const EnemyState &enemy, const EnemyAnim &anim,
                        Camera &camera, int it) {
    switch (anim.state)
    {
    case EnemyAnimState::MOVEMENT:
        draw_movement("orc_movement", ORC_MOVE_FRAMES, enemy, anim, camera, it);
        break;
    case EnemyAnimState::ATTACK:
        draw_attack("orc_attack", ORC_ATTACK_FRAMES, enemy, anim, camera, it);
        break;
    case EnemyAnimState::TAKE_DAMAGE:
        draw_take_damage("orc_take_damage", ORC_DAMAGE_FRAMES, enemy, anim, camera, it);
        break;
    case EnemyAnimState::DEAD:
        draw_movement("orc_death", ORC_DEAD_FRAMES, enemy, anim, camera, it);
        break;
    }
}

void EnemyView::draw_skull(const EnemyState &enemy, const EnemyAnim &anim,
                           Camera &camera, int it) {
  int frame_idx = (it / FRAME_TICKS) % 4;
  SDL2pp::Texture &tex = loader.get_texture(SKULL_FRAMES[frame_idx]);

  int w = tex.GetWidth();
  int h = tex.GetHeight();

  const SDL2pp::Rect &cam = camera.get_rect();
  int dest_x = static_cast<int>(enemy.x * TILE_SIZE) - cam.x - w / 2;
  int dest_y = static_cast<int>(enemy.y * TILE_SIZE) - cam.y - h;

  SDL2pp::Rect dest(dest_x, dest_y, w, h);
  SDL_RendererFlip flip =
      anim.flip_left ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

  renderer.Copy(tex, SDL2pp::NullOpt, dest, 0.0, SDL2pp::NullOpt, flip);
}

void EnemyView::draw_projectiles(const std::vector<ProjectileState> &projectiles, 
                                 Camera &camera) {
  SDL2pp::Texture &tex = loader.get_texture("fire_skull");
  int w = tex.GetWidth();
  int h = tex.GetHeight();
  const SDL2pp::Rect &cam = camera.get_rect();

  for (const ProjectileState &proj : projectiles) {
    if (proj.variant == EnemyVariant::GREEN_FLAME) {
      tex.SetColorMod(100, 255, 100);
    } else {
      tex.SetColorMod(255, 255, 255);
    }

    int dest_x = static_cast<int>(proj.x * TILE_SIZE) - cam.x - w / 2;
    int dest_y = static_cast<int>(proj.y * TILE_SIZE) - cam.y - h / 2;

    float scale = 0.3f;
    SDL2pp::Rect dest(dest_x, dest_y, w*scale, h*scale);
    renderer.Copy(tex, SDL2pp::NullOpt, dest);
  }

  tex.SetColorMod(255, 255, 255);
}



void EnemyView::draw_vampite(const EnemyState &enemy, const EnemyAnim &anim,
                            Camera &camera, int it) {
    switch(anim.state) {
    case EnemyAnimState::MOVEMENT:
        draw_movement("vampire_movement", VAMPIRE_MOVE_FRAMES, enemy, anim, camera, it); 
        break;       
    case EnemyAnimState::ATTACK:
        draw_movement("vampire_attack", VAMPIRE_ATTACK_FRAMES, enemy, anim, camera, it); 
        break; 
    case EnemyAnimState::TAKE_DAMAGE:
        draw_movement("vampire_take_damage", VAMPIRE_DAMAGE_FRAMES, enemy, anim, camera, it); 
        break; 
    case EnemyAnimState::DEAD:
        draw_movement("vampire_death", VAMPIRE_DEAD_FRAMES, enemy, anim, camera, it); 
        break; 
    }

}


void EnemyView::draw_movement(const std::string &tex_key, int frame_count,
                              const EnemyState &enemy, const EnemyAnim &anim,
                              Camera &camera, int it) {
  bool is_moving = (it - anim.last_move_it) < 8;
  int frame_idx = is_moving ? ((it / FRAME_TICKS) % frame_count) : 0;
  draw_strip_frame(tex_key, frame_count, frame_idx, enemy, anim.flip_left,
                   camera);
}

void EnemyView::draw_attack(const std::string &tex_key, int frame_count,
                            const EnemyState &enemy, const EnemyAnim &anim,
                            Camera &camera, int it) {
  int frame_idx = ((it - anim.state_start_it) / FRAME_TICKS) % frame_count;
  draw_strip_frame(tex_key, frame_count, frame_idx, enemy, anim.flip_left,
                   camera);
}

void EnemyView::draw_take_damage(const std::string &tex_key, int frame_count,
                                 const EnemyState &enemy, const EnemyAnim &anim,
                                 Camera &camera, int it) {
  int frame_idx =
      std::min((it - anim.state_start_it) / FRAME_TICKS, frame_count - 1);
  draw_strip_frame(tex_key, frame_count, frame_idx, enemy, anim.flip_left,
                   camera);
}

void EnemyView::draw_dead(const std::string &tex_key, int frame_count,
                          const EnemyState &enemy, const EnemyAnim &anim,
                          Camera &camera, int it) {
  int frame_idx =
      std::min((it - anim.state_start_it) / FRAME_TICKS, frame_count - 1);
  draw_strip_frame(tex_key, frame_count, frame_idx, enemy, anim.flip_left,
                   camera);
}

void EnemyView::draw_strip_frame(const std::string &tex_key, int frame_count,
                                 int frame_idx, const EnemyState &enemy,
                                 bool flip_left, Camera &camera) {
  SDL2pp::Texture &tex = loader.get_texture(tex_key);

  int frame_w = tex.GetWidth() / frame_count;
  int frame_h = tex.GetHeight();

  const SDL2pp::Rect &cam = camera.get_rect();
  int dest_x = static_cast<int>(enemy.x * TILE_SIZE) - cam.x - frame_w / 2;
  int dest_y = static_cast<int>(enemy.y * TILE_SIZE) - cam.y - frame_h;

  SDL2pp::Rect src(frame_idx * frame_w, 0, frame_w, frame_h);
  SDL2pp::Rect dest(dest_x, dest_y, frame_w, frame_h);

  SDL_RendererFlip flip = flip_left ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
  renderer.Copy(tex, src, dest, 0.0, SDL2pp::NullOpt, flip);
}
