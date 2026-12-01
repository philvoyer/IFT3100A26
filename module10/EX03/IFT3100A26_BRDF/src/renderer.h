// IFT3100A26_BRDF/renderer.h
// Classe responsable du rendu de l'application.

#pragma once

#include "ofMain.h"

// nombre de fonctions BRDF
const int brdf_count = 5;

// index de chaque fonction BRDF (touches 1 à 5)
const int brdf_lambert = 0;
const int brdf_phong = 1;
const int brdf_blinn_phong = 2;
const int brdf_ward = 3;
const int brdf_cook_torrance = 4;

// résolution de la grille du lobe affiché (nombre d'intervalles en θ, de 0 à 90 degrés, et en φ, de 0 à 360 degrés)
const int lobe_resolution_theta = 96;
const int lobe_resolution_phi = 192;

// opacité de la surface du lobe
const float lobe_surface_alpha = 0.618f;

// nombre de points de la coupe du lobe dans le plan d'incidence (de -90 à 90 degrés autour de la normale)
const int polar_plot_resolution = 180;

// opacité du remplissage de la coupe du lobe
const float polar_plot_alpha = 0.382f;

// résolution de la grille de la somme de Riemann qui approxime l'intégrale sur l'hémisphère
const int integral_resolution_theta = 120;
const int integral_resolution_phi = 240;

class Renderer
{
public:

  // nom et couleur de chaque fonction BRDF
  string brdf_name[brdf_count];
  ofColor brdf_color[brdf_count];

  // fonction BRDF sélectionnée
  int brdf_index;

  // paramètres de la fonction de Lambert
  float lambert_albedo;

  // paramètres de la fonction de Phong
  float phong_spec;
  float phong_brightness;

  // paramètres de la fonction de Blinn-Phong
  float blinn_phong_spec;
  float blinn_phong_brightness;

  // paramètres de la fonction de Ward (laiton laminé, un des matériaux mesurés par Ward), dont la rugosité est multipliée par un facteur d'échelle
  float ward_diff;
  float ward_spec;
  float ward_slope_x_base;
  float ward_slope_y_base;
  float ward_slope_scale;
  float ward_slope_x;
  float ward_slope_y;

  // paramètres de la fonction de Cook-Torrance (aluminium, dont la réflectance à incidence normale f0 est de 0.91)
  float cook_torrance_f0;
  float cook_torrance_roughness;

  // facteur par lequel le paramètre du lobe est multiplié ou divisé à chaque touche (c pour concentrer le lobe, x pour le dilater)
  float lobe_step;

  // directions du rayon de lumière incident ω_i et de l'observateur ω_o, en coordonnées sphériques (en degrés) :
  // θ est l'angle avec la normale de la surface et φ est l'angle autour de la normale, à partir de la tangente t
  float theta_i;
  float phi_i;
  float theta_o;
  float phi_o;

  // centre et étendue du balayage de ω_i par les deux oscillateurs
  float theta_i_center;
  float phi_i_center;
  float theta_i_range;
  float phi_i_range;

  // directions normalisées dans l'espace tangent de la surface (t en x, b en y et la normale n en z)
  glm::vec3 w_i;
  glm::vec3 w_o;
  glm::vec3 reflection_direction;

  // valeur de la fonction BRDF sur la grille du lobe
  float lobe_value[lobe_resolution_theta + 1][lobe_resolution_phi];

  // plus grande valeur de la fonction BRDF sur l'hémisphère, trouvée parmi les échantillons de l'image courante
  float brdf_max_sample;

  // plus grande valeur lissée dans le temps, qui sert à normaliser la taille du lobe
  // (près de l'horizon, la pointe de Ward et de Cook-Torrance est si étroite que le maximum échantillonné saute d'une image à l'autre)
  float brdf_max;

  // valeur de la fonction BRDF pour ω_i et ω_o
  float brdf_value;

  // radiances de l'équation de rendu de Kajiya : reflétée en direction de ω_o (l_o),
  // reçue de la direction ω_i (l_i) et émise par la surface (l_e)
  float l_o;
  float l_i;
  float l_e;

  // réflectance directionnelle : intégrale de f (n • ω_o) dω_o sur l'hémisphère, qui doit être inférieure ou égale à 1
  float reflectance;

  // géométrie du lobe : une surface semi-transparente
  ofMesh lobe_mesh;

  // position et normale de chaque nœud de la grille du lobe, dans l'espace de la scène
  glm::vec3 lobe_position[lobe_resolution_theta + 1][lobe_resolution_phi];
  glm::vec3 lobe_normal[lobe_resolution_theta + 1][lobe_resolution_phi];

  float hemisphere_radius;
  float line_width_lobe;
  float line_width_vector;
  float line_width_outline;
  float marker_radius;

  float angle_speed;

  float camera_angle;
  float camera_tilt;
  float camera_rotation_speed;

  float oscillation_theta;
  float oscillation_phi;
  float oscillation_period_theta;
  float oscillation_period_phi;
  float oscillation_amplitude;

  float animation_time;

  int framebuffer_width;
  int framebuffer_height;

  int index;

  bool isAnimationActive;

  void setup();
  void update();
  void draw();
  void draw_polar_plot();
  void reset();
  void resize();

  void select_brdf(int brdf);
  void concentrate_lobe(float factor);

  float brdf(const glm::vec3& w_i, const glm::vec3& w_o);
  string brdf_parameter_text();

  float lobe_theta(int j);
  glm::vec3 spherical_to_direction(float theta, float phi);
  glm::vec3 to_screen(const glm::vec3& direction, float length);

  float oscillate(float time, float amplitude, float period);
};
