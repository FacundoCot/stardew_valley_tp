#ifndef ENEMY_VIEW_H
#define ENEMY_VIEW_H

#include <SDL2pp/Renderer.hh>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/messages.h"
#include "camera.h"
#include "loader.h"

enum class EnemyAnimState { MOVEMENT, ATTACK, TAKE_DAMAGE, DEAD };

struct EnemyAnim {
  float x = 0.0f;
  float y = 0.0f;
  int last_health = 0;
  int last_move_it = -100;
  int state_start_it = 0;
  bool flip_left = false;
  EnemyAnimState state = EnemyAnimState::MOVEMENT;
};

class EnemyView {
private:
  SDL2pp::Renderer &renderer;
  Loader &loader;

  std::unordered_map<size_t, EnemyAnim> anims;

  static constexpr int FRAME_TICKS = 6;

  static constexpr int SKELETON_MOVE_FRAMES = 10;
  static constexpr int SKELETON_ATTACK_FRAMES = 9;
  static constexpr int SKELETON_DAMAGE_FRAMES = 5;
  static constexpr int SKELETON_DEAD_FRAMES = 16;

  static constexpr int ORC_MOVE_FRAMES = 10;
  static constexpr int ORC_ATTACK_FRAMES = 6;
  static constexpr int ORC_DAMAGE_FRAMES = 5;
  static constexpr int ORC_DEAD_FRAMES = 16;

  static constexpr int VAMPIRE_MOVE_FRAMES = 8;
  static constexpr int VAMPIRE_ATTACK_FRAMES = 16;
  static constexpr int VAMPIRE_DAMAGE_FRAMES = 5;
  static constexpr int VAMPIRE_DEAD_FRAMES = 14;


  static constexpr const char *SKULL_FRAMES[4] = {
    "skull_1", "skull_2", "skull_3", "skull_4"};



  EnemyAnimState update_anim_state(const EnemyState &enemy, EnemyAnim &anim,
                                   const PlayerState &self, int it);

  void draw_skeleton(const EnemyState &enemy, const EnemyAnim &anim,
                     Camera &camera, int it);

  void draw_movement(const std::string &tex_key, int frame_count,
                     const EnemyState &enemy, const EnemyAnim &anim,
                     Camera &camera, int it);
  void draw_attack(const std::string &tex_key, int frame_count,
                   const EnemyState &enemy, const EnemyAnim &anim,
                   Camera &camera, int it);
  void draw_take_damage(const std::string &tex_key, int frame_count,
                        const EnemyState &enemy, const EnemyAnim &anim,
                        Camera &camera, int it);
  void draw_dead(const std::string &tex_key, int frame_count,
                 const EnemyState &enemy, const EnemyAnim &anim, Camera &camera,
                 int it);

  void draw_strip_frame(const std::string &tex_key, int frame_count,
                        int frame_idx, const EnemyState &enemy, bool flip_left,
                        Camera &camera);

  void draw_orc(const EnemyState &enemy, const EnemyAnim &anim,
                Camera &camera, int it);

  void draw_vampite(const EnemyState &enemy, const EnemyAnim &anim,
                    Camera &camera, int it);
  void draw_skull(const EnemyState &enemy, const EnemyAnim &anim,
                Camera &camera, int it);


public:
  EnemyView(SDL2pp::Renderer &renderer, Loader &loader);

  void draw(const std::vector<EnemyState> &enemies, const PlayerState &self,
            Camera &camera, int &it);

  void draw_projectiles(const std::vector<ProjectileState> &projectiles, 
                       Camera& camera);
};

#endif
