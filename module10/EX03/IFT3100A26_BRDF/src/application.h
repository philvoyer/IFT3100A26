// IFT3100A26_BRDF/application.h
// Classe principale de l'application.

#pragma once

#include "ofMain.h"

#include "renderer.h"

class Application : public ofBaseApp
{
public:

  Renderer renderer;

  float time_current;
  float time_last;
  float time_elapsed;

  // touches qui déplacent la direction de l'observateur ω_o (flèches)
  bool is_key_press_up;
  bool is_key_press_down;
  bool is_key_press_left;
  bool is_key_press_right;

  // touches qui déplacent le centre du balayage du rayon incident ω_i (wasd)
  bool is_key_press_w;
  bool is_key_press_a;
  bool is_key_press_s;
  bool is_key_press_d;

  void setup();
  void update();
  void draw();
  void exit();

  void keyPressed(int key);
  void keyReleased(int key);

  void windowResized(int w, int h);
};
