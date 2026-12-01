// IFT3100A26_PBR/renderer.cpp
// Classe responsable du rendu de l'application.

#include "renderer.h"

void Renderer::setup()
{
  ofSetFrameRate(60);
  ofSetBackgroundColor(0);
  ofDisableArbTex();
  ofSetLogLevel(OF_LOG_VERBOSE);
  ofSetSphereResolution(32);

  // chargement d'un modèle 3D
  teapot.load("geometry/teapot.obj");

  // désactiver le matériau par défaut du modèle
  teapot.disableMaterials();

  // charger, compiler et linker les sources des shaders
  shader.load(
    "shader/pbr_330_vs.glsl",
    "shader/pbr_330_fs.glsl");

  // préfixe des noms de fichier des textures de chaque matériau (les quatre premiers sont aussi sélectionnés avec les touches 1 à 4)
  material_texture_name[0] = "metal_plate";
  material_texture_name[1] = "mossy_brick";
  material_texture_name[2] = "rebar_reinforced_concrete";
  material_texture_name[3] = "curly_teddy_checkered";

  for (int index = 0; index < material_count; ++index)
  {
    // charger les textures du matériau
    texture_diffuse[index].load("texture/" + material_texture_name[index] + "_diffuse_1k.jpg");
    texture_arm[index].load("texture/" + material_texture_name[index] + "_arm_1k.jpg");
    texture_normal[index].load("texture/" + material_texture_name[index] + "_normal_1k.jpg");

    // paramètres des textures du matériau
    texture_diffuse[index].getTexture().setTextureWrap(GL_REPEAT, GL_REPEAT);
    texture_arm[index].getTexture().setTextureWrap(GL_REPEAT, GL_REPEAT);
    texture_normal[index].getTexture().setTextureWrap(GL_REPEAT, GL_REPEAT);

    // générer les mipmaps des textures du matériau et les utiliser en minification : les textures de 1024x1024 sont réduites
    // à quelques centaines de pixels à l'écran, et sans mipmaps, l'échantillonnage cause de l'aliasing (moiré et scintillement)
    texture_diffuse[index].getTexture().generateMipmap();
    texture_arm[index].getTexture().generateMipmap();
    texture_normal[index].getTexture().generateMipmap();

    texture_diffuse[index].getTexture().setTextureMinMagFilter(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
    texture_arm[index].getTexture().setTextureMinMagFilter(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
    texture_normal[index].getTexture().setTextureMinMagFilter(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);

    // extraire chaque canal de la texture arm dans une image en niveaux de gris, sans conversion de couleur (valeurs linéaires)
    for (int channel = 0; channel < 3; ++channel)
      texture_arm_channel[index][channel].setFromPixels(texture_arm[index].getPixels().getChannel(channel));
  }

  // matériau sélectionné au lancement
  material_index = 0;

  // normal mapping activé au lancement
  normal_mapping = true;

  // scène en pleine fenêtre au lancement
  show_textures = false;
}

void Renderer::reset()
{
  // paramètres de transformation
  speed_motion = 150.0f;
  speed_rotation = 50.0f;
  speed_material = 0.5f;
  speed_light = 2.0f;
  initial_x = 0.0f;
  initial_z = -100.0f;
  rotation_y = 0.0f;
  scale_cube = 110.0f;
  scale_sphere = 90.0f;
  scale_teapot = 0.618f;

  // positions initiales des maillages géométriques
  position_cube = glm::vec3(-ofGetWidth() * (1.0f / 4.0f), 0.0f, 0.0f);
  position_sphere = glm::vec3(0.0f, 0.0f, 0.0f);
  position_teapot = glm::vec3(ofGetWidth() * (1.0f / 4.0f), 50.0f, 0.0f);

  // paramètres du matériau
  material_color_ambient = ofColor(63, 63, 63);
  material_color_diffuse = ofColor(255, 255, 255);
  material_color_specular = ofColor(255, 255, 255);

  // facteurs de métallicité et de rugosité, multipliés par les valeurs de la texture arm (convention de glTF) :
  // à 1, le matériau s'affiche tel qu'il a été créé (un matériau non métallique reste non métallique peu importe le facteur)
  material_metallic = 1.0f;
  material_roughness = 1.0f;
  material_occlusion = 1.0f;
  material_brightness = 1.0f;

  material_fresnel_f0 = glm::vec3(0.04f, 0.04f, 0.04f);

  // paramètres de la lumière
  light_color = ofColor(255, 255, 255);
  light_intensity = 1.0f;
  light_motion = true;

  // lumière animée au lancement, avec deux oscillateurs de périodes différentes (comme dans l'exemple 10.3)
  light_animation = true;
  animation_time = 0.0f;
  oscillation_period_x = 15.0f;
  oscillation_period_y = 21.0f;
  oscillation_amplitude = 0.8f;

  // paramètres de mappage tonal
  tone_mapping_exposure = 1.0f;
  tone_mapping_gamma = 2.2f;
  tone_mapping_toggle = true;

  // initialisation des variables
  delta_x = speed_motion;
  delta_y = speed_rotation;
  delta_z = speed_motion;

  // position initiale de la caméra
  offset_x = initial_x;
  offset_z = initial_z;

  ofLog() << "<reset>";
}

void Renderer::update()
{
  // centre de la fenêtre d'affichage
  center_x = ofGetWidth() / 2.0f;
  center_y = ofGetHeight() / 2.0f;

  // positionner la lumière dans l'espace de vue (relative à la caméra) plutôt que dans l'espace du monde,
  // car le shader compare cette position à celle des fragments, aussi exprimée dans l'espace de vue
  // (quand le mouvement est désactivé, la lumière reste où elle est, dans les deux modes)
  if (light_motion)
  {
    if (light_animation)
    {
      // mode animé : la lumière suit une courbe de Lissajous devant la scène, avec deux oscillateurs de périodes différentes en x et en y
      animation_time += ofGetLastFrameTime();

      light.setGlobalPosition(
        oscillate(animation_time, center_x * oscillation_amplitude, oscillation_period_x),
        oscillate(animation_time, center_y * oscillation_amplitude, oscillation_period_y),
        -offset_z * 1.0f);
    }
    else
    {
      // mode manuel : la lumière suit le curseur
      light.setGlobalPosition(
        ofMap(ofGetMouseX() / (float) ofGetWidth(), 0.0f, 1.0f, -center_x, center_x),
        ofMap(ofGetMouseY() / (float) ofGetHeight(), 0.0f, 1.0f, -center_y, center_y),
        -offset_z * 1.0f);
    }
  }

  // passer les attributs uniformes au shader de fragments
  shader.begin();

  shader.setUniform3f("material_color_ambient", material_color_ambient.r/255.0f, material_color_ambient.g/255.0f, material_color_ambient.b/255.0f);
  shader.setUniform3f("material_color_diffuse", material_color_diffuse.r/255.0f, material_color_diffuse.g/255.0f, material_color_diffuse.b/255.0f);
  shader.setUniform3f("material_color_specular", material_color_specular.r/255.0f, material_color_specular.g/255.0f, material_color_specular.b/255.0f);

  shader.setUniform1f("material_brightness", material_brightness);
  shader.setUniform1f("material_metallic", material_metallic);
  shader.setUniform1f("material_roughness", material_roughness);
  shader.setUniform1f("material_occlusion", material_occlusion);

  shader.setUniform3f("material_fresnel_f0", material_fresnel_f0);

  shader.setUniformTexture("texture_diffuse", texture_diffuse[material_index].getTexture(), 1);
  shader.setUniformTexture("texture_arm", texture_arm[material_index].getTexture(), 2);
  shader.setUniformTexture("texture_normal", texture_normal[material_index].getTexture(), 3);
  shader.setUniform1i("normal_mapping_toggle", normal_mapping);

  shader.setUniform1f("light_intensity", light_intensity);
  shader.setUniform3f("light_color", light_color.r/255.0f, light_color.g/255.0f, light_color.b/255.0f);
  shader.setUniform3f("light_position", light.getGlobalPosition());

  shader.setUniform1f("tone_mapping_exposure", tone_mapping_exposure);
  shader.setUniform1f("tone_mapping_gamma", tone_mapping_gamma);
  shader.setUniform1i("tone_mapping_toggle", tone_mapping_toggle);

  shader.end();
}

void Renderer::draw()
{
  if (!show_textures)
  {
    // dessiner la scène en pleine fenêtre
    draw_scene();
    return;
  }

  float w = ofGetWidth();
  float h = ofGetHeight();

  // réallouer le framebuffer de la scène si la fenêtre a changé de dimensions
  if (!fbo_scene.isAllocated() || fbo_scene.getWidth() != w || fbo_scene.getHeight() != h)
  {
    ofFboSettings settings;
    settings.width = w;
    settings.height = h;
    settings.internalformat = GL_RGBA;
    settings.useDepth = true;
    settings.numSamples = 4;
    fbo_scene.allocate(settings);
  }

  // rendre la scène dans le framebuffer, aux dimensions de la fenêtre
  fbo_scene.begin();
  ofClear(0, 0, 0, 255);
  draw_scene();
  fbo_scene.end();

  // dimension et marge des textures, carrées et centrées dans leur case de la grille
  float size = std::min(w, h) / 2.0f;
  float margin = (w / 2.0f - size) / 2.0f;

  ofSetColor(255);

  // dessiner la scène et les textures du matériau dans une grille de 2x2
  fbo_scene.draw(0.0f, 0.0f, w / 2.0f, h / 2.0f);
  texture_diffuse[material_index].draw(w / 2.0f + margin, 0.0f, size, size);
  texture_normal[material_index].draw(w / 2.0f + margin, h / 2.0f, size, size);

  // dessiner la texture arm et chacun de ses canaux en niveaux de gris dans une sous-grille de 2x2
  float half = size / 2.0f;
  texture_arm[material_index].draw(margin, h / 2.0f, half, half);
  texture_arm_channel[material_index][0].draw(margin + half, h / 2.0f, half, half);
  texture_arm_channel[material_index][1].draw(margin, h / 2.0f + half, half, half);
  texture_arm_channel[material_index][2].draw(margin + half, h / 2.0f + half, half, half);

  // nom de chaque case de la grille
  ofDrawBitmapStringHighlight("scene", 12.0f, h / 2.0f - 12.0f);
  ofDrawBitmapStringHighlight("diffuse", w / 2.0f + 12.0f, h / 2.0f - 12.0f);
  ofDrawBitmapStringHighlight("normal", w / 2.0f + 12.0f, h - 12.0f);

  // nom de chaque case de la sous-grille de la texture arm
  ofDrawBitmapStringHighlight("arm", margin + 8.0f, h / 2.0f + half - 8.0f);
  ofDrawBitmapStringHighlight("r: occlusion", margin + half + 8.0f, h / 2.0f + half - 8.0f);
  ofDrawBitmapStringHighlight("g: roughness", margin + 8.0f, h / 2.0f + size - 8.0f);
  ofDrawBitmapStringHighlight("b: metallic", margin + half + 8.0f, h / 2.0f + size - 8.0f);
}

void Renderer::draw_scene()
{
  // activer l'occlusion en profondeur
  ofEnableDepthTest();

  // activer le shader
  shader.begin();

  ofPushMatrix();

    // transformer l'origine de la scène au milieu de la fenêtre d'affichage
    ofTranslate(center_x + offset_x, center_y, offset_z);

    // rotation globale
    ofRotateDeg(rotation_y, 0.0f, 1.0f, 0.0f);

    ofPushMatrix();

      // positionner le cube
      ofTranslate(
        position_cube.x,
        position_cube.y,
        position_cube.z);

      // rotation locale
      ofRotateDeg(45.0f, 1.0f, 0.0f, 0.0f);

      // dessiner un cube
      ofDrawBox(0.0f, 0.0f, 0.0f, scale_cube);

    ofPopMatrix();

    ofPushMatrix();

      // positionner la sphère
      ofTranslate(
        position_sphere.x,
        position_sphere.y,
        position_sphere.z);

      // dessiner une sphère
      ofDrawSphere(0.0f, 0.0f, 0.0f, scale_sphere);

    ofPopMatrix();

    ofPushMatrix();

      // positionner le teapot
      teapot.setPosition(
        position_teapot.x + 25.0f,
        position_teapot.y + 15.0f,
        position_teapot.z);

      // dimension du teapot
      teapot.setScale(
        scale_teapot,
        scale_teapot,
        scale_teapot);

      // dessiner un teapot
      teapot.draw(OF_MESH_FILL);

    ofPopMatrix();

  ofPopMatrix();

  // désactiver le shader
  shader.end();

  // désactiver l'occlusion en profondeur
  ofDisableDepthTest();
}

void Renderer::select_material(int index)
{
  material_index = index;

  ofLog() << "<select material " << index + 1 << ": " << material_texture_name[index] << ">";
}

float Renderer::oscillate(float time, float amplitude, float period)
{
  return amplitude * sin(2.0f * PI * time / period);
}
