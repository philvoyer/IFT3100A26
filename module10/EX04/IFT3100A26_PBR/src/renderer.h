// IFT3100A26_PBR/renderer.h
// Classe responsable du rendu de l'application.

#pragma once

#include "ofMain.h"
#include "ofxAssimpModelLoader.h"

// nombre de matériaux (touche tab pour passer au suivant, shift + tab pour revenir au précédent, touches 1 à 4 pour les quatre premiers)
const int material_count = 4;

class Renderer
{
public:

  ofShader shader;

  ofColor material_color_ambient;
  ofColor material_color_diffuse;
  ofColor material_color_specular;

  float material_metallic;
  float material_roughness;
  float material_occlusion;
  float material_brightness;

  glm::vec3 material_fresnel_f0;

  // matériau sélectionné
  int material_index;

  // préfixe des noms de fichier des textures de chaque matériau
  string material_texture_name[material_count];

  // textures de chaque matériau
  ofImage texture_diffuse[material_count];
  ofImage texture_arm[material_count];
  ofImage texture_normal[material_count];

  // chaque canal de la texture arm en niveaux de gris (occlusion, rugosité et métallicité), pour la vue des textures (touche 7)
  ofImage texture_arm_channel[material_count][3];

  // activer le normal mapping (touche 6) ou non (touche 5)
  bool normal_mapping;

  // afficher la scène et les textures du matériau dans une grille de 2x2 (touche 7)
  bool show_textures;

  // framebuffer dans lequel la scène est rendue quand elle est affichée dans la grille
  ofFbo fbo_scene;

  // lumière qui sert seulement à garder une position, passée au shader (l'éclairage est entièrement calculé par le shader PBR, sans ofEnableLighting ni light.enable)
  ofLight light;
  ofColor light_color;
  float light_intensity;
  bool light_motion;

  // mode de la lumière (barre d'espacement pour passer de l'un à l'autre) : animé, où la lumière oscille devant la scène, ou manuel, où elle suit le curseur
  bool light_animation;

  // temps de l'animation, et période et amplitude des deux oscillateurs de la lumière en mode animé (amplitude relative à la demi-fenêtre)
  float animation_time;
  float oscillation_period_x;
  float oscillation_period_y;
  float oscillation_amplitude;

  float tone_mapping_exposure;
  float tone_mapping_gamma;
  bool tone_mapping_toggle;

  ofxAssimpModelLoader teapot;

  glm::vec3 position_cube;
  glm::vec3 position_sphere;
  glm::vec3 position_teapot;

  float scale_cube;
  float scale_sphere;
  float scale_teapot;

  float speed_motion;
  float speed_rotation;
  float speed_material;
  float speed_light;

  float offset_x;
  float offset_z;

  float delta_x;
  float delta_y;
  float delta_z;

  float rotation_y;

  float initial_x;
  float initial_z;

  float center_x;
  float center_y;

  void setup();
  void reset();
  void update();
  void draw();
  void draw_scene();

  void select_material(int index);

  float oscillate(float time, float amplitude, float period);
};
