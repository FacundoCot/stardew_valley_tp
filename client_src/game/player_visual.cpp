#include <SDL2pp/Rect.hh>
#include <SDL2pp/Renderer.hh>
#include <SDL2pp/Texture.hh>

#include "../../common_src/messages.h"
#include "../appearance_translator.h"
#include "../menu/characterpreview.h"
#include "camera.h"
#include "loader.h"
#include "player_visual.h"

#include "../../common_src/define.h"

using SDL2pp::Renderer;

PlayerVisual::PlayerVisual(SDL2pp::Renderer &renderer, Loader &loader, AudioManager& audio)
    : renderer(renderer), loader(loader), audio(audio) {}

void PlayerVisual::draw(const PlayerState &state, Camera &camera, int &it, bool is_self) {

  SDL2pp::Texture &player = loader.get_texture("bodies");

  const SDL2pp::Rect &r = camera.get_rect();

  float x_screen = state.x * TILE_SIZE - r.x - BODY_WIDTH / 2.0f;
  float y_screen = state.y * TILE_SIZE - r.y - BODY_HEIGHT;

  CharacterAppearance ap = state.appearance;
  AppearanceTranslator translator(ap);

  auto [it_map, inserted] = last_pos.try_emplace(
      state.player_name, PlayerAnim{state.x, state.y, -100});

  PlayerAnim &anim = it_map->second;

  if (!inserted) {
    float dx = std::abs(state.x - anim.x);
    float dy = std::abs(state.y - anim.y);

    if (dx > 0.001f || dy > 0.001f) {
      anim.last_move_it = it;
    }
    anim.x = state.x;
    anim.y = state.y;
  }

  bool is_moving = (it - anim.last_move_it) < 8;

  int step_dx = 0;
  int pos_animation = 0;
  if (is_moving) {
    pos_animation = (it / 8) % COUNT_ANIMATIONS;
    step_dx = STEPS[pos_animation];

    if (is_self && pos_animation != last_step_frame && (pos_animation == 1 || pos_animation == 3)) {
      audio.play_sfx("step");
    } 
    if (is_self) { last_step_frame = pos_animation; }
  } else if (is_self) {
    last_step_frame = -1;
  }

  Translator::Rect body = translator.body_rect();
  body.x += body.width * step_dx;
  auto iter = PLAYER_FACING.find(state.facing);
  int row = (iter != PLAYER_FACING.end()) ? iter->second : 0;

  body.y += body.height * row;

  int player_dy = (is_moving ? PLAYER_DY[pos_animation] * scale : 0);

  SDL2pp::Rect dest(x_screen, y_screen, body.width, body.height);

  SDL2pp::Rect src = to_SDLRect(body);
  SDL_RendererFlip flip =
      (state.facing == Direction::LEFT) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

  renderer.Copy(player, src, dest, 0.0, SDL2pp::NullOpt, flip);

  draw_pants(translator, dest, ap, step_dx, state.facing);

  if (ap.hair != 0) {
    draw_hair(translator, dest, ap, player_dy, state.facing);
  }
  draw_shirt(translator, dest, ap, player_dy, state.facing);
  draw_hat(translator, dest, ap, player_dy, state.facing);
}

void PlayerVisual::draw_hair(AppearanceTranslator &translator,
                             SDL2pp::Rect &body, CharacterAppearance &ap,
                             int &player_dy, const Direction &facing) {

  SDL2pp::Texture &hair = loader.get_texture("hair");

  Translator::Rect hair_dimensions = translator.hair_rect();
  auto iter = HAIR_FACING.find(facing);
  int row = (iter != HAIR_FACING.end()) ? iter->second : 0;

  hair_dimensions.y += hair_dimensions.height * row;

  int dy = HAIR_DY + (ap.body == 1 ? FEMALE_DY : 0);

  SDL2pp::Rect dest(body.x, body.y + dy * scale + player_dy,
                    hair_dimensions.width * scale,
                    hair_dimensions.height * scale);

  SDL2pp::Rect src = to_SDLRect(hair_dimensions);

  uint16_t hair_color = ap.hair_color % COLOR_COUNT;
  hair.SetColorMod(COLORS[hair_color][0], COLORS[hair_color][1],
                   COLORS[hair_color][2]);

  renderer.Copy(hair, src, dest);
}

void PlayerVisual::draw_pants(AppearanceTranslator &translator,
                              SDL2pp::Rect &body, CharacterAppearance &ap,
                              int &step_dx, const Direction &facing) {
  SDL2pp::Texture &pants = loader.get_texture("pants");

  Translator::Rect pants_dimensions = translator.pants_rect();
  pants_dimensions.x += step_dx * pants_dimensions.width;
  auto iter = PANTS_FACING.find(facing);
  int row = (iter != PANTS_FACING.end()) ? iter->second : 0;

  pants_dimensions.y += pants_dimensions.height * row;

  int dy = PANTS_DY + (ap.body == 1 ? FEMALE_DY : 0);

  SDL2pp::Rect dest(body.x, body.y + dy * scale, pants_dimensions.width * scale,
                    pants_dimensions.height * scale);

  SDL2pp::Rect src = to_SDLRect(pants_dimensions);

  uint16_t pants_color = ap.pants_color % COLOR_COUNT;
  pants.SetColorMod(COLORS[pants_color][0], COLORS[pants_color][1],
                    COLORS[pants_color][2]);

  SDL_RendererFlip flip =
      (facing == Direction::LEFT) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

  renderer.Copy(pants, src, dest, 0.0, SDL2pp::NullOpt, flip);
}

void PlayerVisual::draw_shirt(AppearanceTranslator &translator,
                              SDL2pp::Rect &body, CharacterAppearance &ap,
                              int &player_dy, const Direction &facing) {
  SDL2pp::Texture &shirt = loader.get_texture("shirts");

  Translator::Rect shirt_dimension = translator.shirt_rect();
  auto iter = SHIRT_FACING.find(facing);
  int row = (iter != SHIRT_FACING.end()) ? iter->second : 0;

  shirt_dimension.y += shirt_dimension.height * row;

  int dy = SHIRT_DY + (ap.body == 1 ? FEMALE_DY : 0);

  SDL2pp::Rect dest(body.x + SHIRT_DX * scale, body.y + dy * scale + player_dy,
                    shirt_dimension.width * scale,
                    shirt_dimension.height * scale);

  SDL2pp::Rect src = to_SDLRect(shirt_dimension);

  renderer.Copy(shirt, src, dest);
}

void PlayerVisual::draw_hat(AppearanceTranslator &translator,
                            SDL2pp::Rect &body, CharacterAppearance &ap,
                            int &player_dy, const Direction &facing) {

  if (ap.hat == 0) {
    return;
  }

  SDL2pp::Texture &hat = loader.get_texture("hats");

  Translator::Rect hat_dimension = translator.hat_rect();

  auto iter = HAT_FACING.find(facing);
  int row = (iter != HAT_FACING.end()) ? iter->second : 0;

  hat_dimension.y += hat_dimension.height * row;

  int dy = HAT_DY + (ap.body == 1 ? FEMALE_DY : 0);

  SDL2pp::Rect dest(body.x + HAT_DX * scale, body.y + dy * scale + player_dy,
                    hat_dimension.width * scale, hat_dimension.height * scale);

  SDL2pp::Rect src = to_SDLRect(hat_dimension);

  renderer.Copy(hat, src, dest);
}

SDL2pp::Rect PlayerVisual::to_SDLRect(Translator::Rect &rect) {
  return SDL2pp::Rect(rect.x, rect.y, rect.width, rect.height);
}
