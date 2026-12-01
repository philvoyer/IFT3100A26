// IFT3100A26_BRDF/application.cpp
// Classe principale de l'application.

#include "application.h"

void Application::setup()
{
  ofLog() << "<app::setup>";

  is_key_press_up = false;
  is_key_press_down = false;
  is_key_press_left = false;
  is_key_press_right = false;

  is_key_press_w = false;
  is_key_press_a = false;
  is_key_press_s = false;
  is_key_press_d = false;

  renderer.setup();

  time_last = ofGetElapsedTimef();
}

void Application::update()
{
  ofSetWindowTitle("brdf " + renderer.brdf_name[renderer.brdf_index] + " (12345 ↑↓←→ wasd cx r spacebar)");

  time_current = ofGetElapsedTimef();
  time_elapsed = time_current - time_last;
  time_last = time_current;

  float delta = renderer.angle_speed * time_elapsed;

  // les flèches déplacent la direction de l'observateur ω_o
  if (is_key_press_up)
    renderer.theta_o -= delta;
  if (is_key_press_down)
    renderer.theta_o += delta;
  if (is_key_press_left)
    renderer.phi_o -= delta;
  if (is_key_press_right)
    renderer.phi_o += delta;

  // les touches wasd déplacent le centre du balayage du rayon incident ω_i
  if (is_key_press_w)
    renderer.theta_i_center -= delta;
  if (is_key_press_s)
    renderer.theta_i_center += delta;
  if (is_key_press_a)
    renderer.phi_i_center -= delta;
  if (is_key_press_d)
    renderer.phi_i_center += delta;

  renderer.update();
}

void Application::draw()
{
  renderer.draw();
}

void Application::exit()
{
  ofLog() << "<app::exit>";
}

void Application::keyPressed(int key)
{
  switch(key)
  {
    case OF_KEY_LEFT: // touche ←
      is_key_press_left = true;
      break;

    case OF_KEY_UP: // touche ↑
      is_key_press_up = true;
      break;

    case OF_KEY_RIGHT: // touche →
      is_key_press_right = true;
      break;

    case OF_KEY_DOWN: // touche ↓
      is_key_press_down = true;
      break;

    case 119: // touche w
      is_key_press_w = true;
      break;

    case 97: // touche a
      is_key_press_a = true;
      break;

    case 115: // touche s
      is_key_press_s = true;
      break;

    case 100: // touche d
      is_key_press_d = true;
      break;

    default:
      break;
  }
}

void Application::keyReleased(int key)
{
  switch(key)
  {
    case 49: // touche 1 (lambert)
    case 50: // touche 2 (phong)
    case 51: // touche 3 (blinn-phong)
    case 52: // touche 4 (ward)
    case 53: // touche 5 (cook-torrance)
      renderer.select_brdf(key - 49);
      break;

    case 99: // touche c (concentrer le lobe : plus lustré, moins rugueux)
      renderer.concentrate_lobe(renderer.lobe_step);
      break;

    case 120: // touche x (dilater le lobe : moins lustré, plus rugueux)
      renderer.concentrate_lobe(1.0f / renderer.lobe_step);
      break;

    case 114: // touche r
      renderer.reset();
      break;

    case OF_KEY_LEFT: // touche ←
      is_key_press_left = false;
      break;

    case OF_KEY_UP: // touche ↑
      is_key_press_up = false;
      break;

    case OF_KEY_RIGHT: // touche →
      is_key_press_right = false;
      break;

    case OF_KEY_DOWN: // touche ↓
      is_key_press_down = false;
      break;

    case 119: // touche w
      is_key_press_w = false;
      break;

    case 97: // touche a
      is_key_press_a = false;
      break;

    case 115: // touche s
      is_key_press_s = false;
      break;

    case 100: // touche d
      is_key_press_d = false;
      break;

    case ' ' : // barre d'espacement
      renderer.isAnimationActive = !renderer.isAnimationActive;
      break;

    default:
      break;
  }
}

void Application::windowResized(int w, int h)
{
  renderer.resize();

  ofLog() << "<app::windowResized: (" << w << ", " << h << ")>";
}
