// IFT3100A26_BRDF/renderer.cpp
// Classe responsable du rendu de l'application.

#include "renderer.h"

void Renderer::setup()
{
  ofSetFrameRate(60);
  ofSetBackgroundColor(0);
  ofSetSphereResolution(16);

  // épaisseur des lignes
  line_width_lobe = 2.0f;
  line_width_vector = 4.0f;
  line_width_outline = 1.0f;

  // rayon de référence des marqueurs de la scène (point x, lumière au bout de ω_i et intersection de ω_o avec le lobe)
  marker_radius = 16.0f;

  // vitesse de déplacement des directions avec les touches (en degrés par seconde)
  angle_speed = 45.0f;

  // rotation lente de la caméra autour de la normale de la surface et inclinaison pour voir la surface du dessus
  camera_angle = 0.0f;
  camera_tilt = 20.0f;
  camera_rotation_speed = 10.0f;

  // deux oscillateurs désynchronisés pour que le rayon incident balaie l'hémisphère
  oscillation_theta = 0.0f;
  oscillation_phi = 0.0f;
  oscillation_period_theta = 15.0f;
  oscillation_period_phi = 21.0f;
  oscillation_amplitude = 0.5f;

  // variables en lien avec l'animation
  animation_time = 0.0f;
  isAnimationActive = true;

  // facteur de concentration ou de dilatation du lobe à chaque touche
  lobe_step = 1.5f;

  // plus grande valeur lissée de la fonction BRDF, initialisée à la première image
  brdf_max = 0.0f;

  // nom de chaque fonction BRDF
  brdf_name[brdf_lambert] = "lambert";
  brdf_name[brdf_phong] = "phong";
  brdf_name[brdf_blinn_phong] = "blinn-phong";
  brdf_name[brdf_ward] = "ward";
  brdf_name[brdf_cook_torrance] = "cook-torrance";

  // couleur néon de chaque fonction BRDF
  brdf_color[brdf_lambert] = ofColor(0, 255, 127);       // vert
  brdf_color[brdf_phong] = ofColor(255, 127, 0);         // orange
  brdf_color[brdf_blinn_phong] = ofColor(0, 127, 255);   // bleu
  brdf_color[brdf_ward] = ofColor(255, 0, 255);          // magenta
  brdf_color[brdf_cook_torrance] = ofColor(255, 0, 127); // rose

  // fonction BRDF par défaut
  brdf_index = brdf_cook_torrance;

  // initialisation de la scène
  reset();
}

void Renderer::update()
{
  // rotation lente de la caméra et mise à jour des deux oscillateurs
  if (isAnimationActive)
  {
    camera_angle = fmod(camera_angle + camera_rotation_speed * ofGetLastFrameTime(), 360.0f);

    animation_time += ofGetLastFrameTime();

    oscillation_theta = oscillate(animation_time, oscillation_amplitude, oscillation_period_theta);
    oscillation_phi = oscillate(animation_time, oscillation_amplitude, oscillation_period_phi);
  }

  // rugosités de Ward, multipliées par le facteur d'échelle
  ward_slope_x = ward_slope_x_base * ward_slope_scale;
  ward_slope_y = ward_slope_y_base * ward_slope_scale;

  // garder les directions dans l'hémisphère au-dessus de la surface
  theta_i_center = ofClamp(theta_i_center, 0.0f, 89.0f);
  theta_o = ofClamp(theta_o, 0.0f, 89.0f);
  phi_o = fmod(phi_o + 360.0f, 360.0f);
  phi_i_center = fmod(phi_i_center + 360.0f, 360.0f);

  // direction du rayon incident, qui balaie l'hémisphère autour de son centre
  theta_i = ofClamp(theta_i_center + oscillation_theta * theta_i_range, 0.0f, 89.0f);
  phi_i = phi_i_center + oscillation_phi * phi_i_range;

  w_i = spherical_to_direction(theta_i, phi_i);
  w_o = spherical_to_direction(theta_o, phi_o);

  // direction de réflexion miroir de ω_i par rapport à la normale (là où se trouve le lobe d'un miroir parfait) :
  // dans l'espace tangent, r = 2 (n • ω_i) n - ω_i se réduit à inverser les composantes x et y de ω_i
  reflection_direction = glm::vec3(-w_i.x, -w_i.y, w_i.z);

  // approximation de l'intégrale sur l'hémisphère avec une somme de Riemann,
  // où l'angle solide d'une case de la grille est dω = sin θ dθ dφ ; l'intégrale calculée est la réflectance directionnelle,
  // la fraction de l'énergie reçue de ω_i qui est reflétée dans tout l'hémisphère, qui doit être inférieure ou égale à 1 :
  //
  //   ∫Ω f(x, ω_i, ω_o) (n • ω_o) dω_o <= 1
  //
  // (on peut aussi intégrer sur ω_i pour un ω_o donné, ce qui revient au même grâce à la bidirectionnalité de la fonction BRDF)
  float d_theta = glm::radians(90.0f) / integral_resolution_theta;
  float d_phi = glm::radians(360.0f) / integral_resolution_phi;

  reflectance = 0.0f;
  brdf_max_sample = 0.0f;

  // somme de Riemann, première somme (Σ sur j) : parcourir les bandes de la grille en θ, du pôle (0°) jusqu'à l'horizon (90°)
  for (int j = 0; j < integral_resolution_theta; ++j)
  {
    // milieu de la case, pour ne jamais évaluer exactement à l'horizon
    float theta = (j + 0.5f) * d_theta;
    float sin_theta = sin(theta);
    float cos_theta = cos(theta);

    // somme de Riemann, deuxième somme (Σ sur k) : parcourir les cases de la bande en φ, sur tout le tour de la normale (0° à 360°)
    for (int k = 0; k < integral_resolution_phi; ++k)
    {
      // milieu de la case en φ
      float phi = (k + 0.5f) * d_phi;

      // direction ω au centre de la case, à partir de ses coordonnées sphériques (θ, φ) dans l'espace tangent
      glm::vec3 w = glm::vec3(sin_theta * cos(phi), sin_theta * sin(phi), cos_theta);

      // évaluation de la fonction BRDF au centre de la case : f(x, ω_i, ω), pour la lumière qui arrive de ω_i et repart vers ω
      float value = brdf(w_i, w);

      // ajouter le terme de la somme de Riemann pour cette case : f (n • ω) dω,
      // où (n • ω) = ω_z = cos θ dans l'espace tangent et dω = sin θ dθ dφ
      reflectance += value * cos_theta * sin_theta * d_theta * d_phi;

      // la même boucle garde aussi la plus grande valeur de f rencontrée (ligne peak de l'interface),
      // pour montrer que f peut dépasser 1 alors que l'intégrale reste <= 1 :
      // f est une densité par unité d'angle solide, et seule son intégrale est une énergie
      if (value > brdf_max_sample)
        brdf_max_sample = value;
    }
  }

  // le lobe est une surface paramétrique S(θ, φ) = rayon * f(x, ω_i, ω) / f max * ω, où ω est la direction de coordonnées sphériques (θ, φ) :
  // elle est définie par la fonction BRDF plutôt que par des points de contrôle, mais elle est approximée comme les surfaces paramétriques
  // du module 8, en évaluant la fonction sur une grille de nœuds en θ et en φ

  // valeur de la fonction BRDF sur la grille du lobe affiché ; la grille tourne avec ω_i (φ commence à φ_i), pour qu'un de ses méridiens
  // passe toujours par le plan d'incidence, où se trouve le pic du lobe (sinon, près de l'horizon, la pointe étroite du lobe tombe
  // tantôt sur un nœud, tantôt entre deux, et le lobe flicke)
  for (int j = 0; j <= lobe_resolution_theta; ++j)
  {
    for (int k = 0; k < lobe_resolution_phi; ++k)
    {
      // direction ω du nœud (j, k) de la grille du lobe, à partir de ses coordonnées sphériques (θ, φ) dans l'espace tangent
      glm::vec3 w = spherical_to_direction(lobe_theta(j), phi_i + 360.0f * k / lobe_resolution_phi);

      // évaluation de la fonction BRDF au nœud (j, k) du lobe : f(x, ω_i, ω), pour la lumière qui arrive de ω_i et repart vers ω
      lobe_value[j][k] = brdf(w_i, w);

      // le maximum est aussi pris sur les nœuds du lobe, parce que les deux grilles ne tombent pas aux mêmes endroits :
      // la grille du lobe tourne avec ω_i et peut toucher un pic étroit que la grille de l'intégrale rate,
      // et sans ce test, ce nœud dépasserait le maximum qui normalise le lobe et sa pointe serait aplatie à l'affichage
      if (lobe_value[j][k] > brdf_max_sample)
        brdf_max_sample = lobe_value[j][k];
    }
  }

  // lisser le maximum dans le temps (constante de temps de 0.2 seconde), pour que la taille du lobe ne saute pas d'une image à l'autre
  float smoothing = 1.0f - exp(-ofGetLastFrameTime() / 0.2f);
  brdf_max = brdf_max > 0.0f ? brdf_max + (brdf_max_sample - brdf_max) * smoothing : brdf_max_sample;

  // équation de rendu de Kajiya pour l'observateur, avec un seul rayon de lumière incident (une lumière directionnelle) :
  // l'intégrale sur l'hémisphère se réduit alors à un seul terme, celui de la direction ω_i
  l_i = 1.0f;
  l_e = 0.0f;

  // évaluation de la fonction BRDF pour les deux directions de la scène : f(x, ω_i, ω_o), le terme f de l'équation de rendu,
  // pour la lumière qui arrive de ω_i et repart vers l'observateur ω_o
  brdf_value = brdf(w_i, w_o);

  // (dans l'espace tangent, le terme (n • ω_i) se réduit à la composante w_i.z)
  l_o = l_e + brdf_value * l_i * w_i.z;

  // surface du lobe : chaque nœud (θ, φ) de la grille est placé à une distance de x proportionnelle à f(x, ω_i, ω),
  // puis la grille est triangulée comme une surface paramétrique du module 8 ; la taille du lobe est normalisée par sa plus grande valeur
  for (int j = 0; j <= lobe_resolution_theta; ++j)
  {
    for (int k = 0; k < lobe_resolution_phi; ++k)
    {
      float value = brdf_max > 0.0f ? std::min(lobe_value[j][k] / brdf_max, 1.0f) : 0.0f;
      glm::vec3 w = spherical_to_direction(lobe_theta(j), phi_i + 360.0f * k / lobe_resolution_phi);
      lobe_position[j][k] = to_screen(w, hemisphere_radius * value);
      lobe_normal[j][k] = glm::vec3(0.0f);
    }
  }

  // normale de chaque nœud : somme des normales des triangles voisins, calculées avec un produit vectoriel
  // et orientées vers l'extérieur du lobe (du même côté que la position, puisque le lobe entoure le point x)
  for (int j = 0; j < lobe_resolution_theta; ++j)
  {
    for (int k = 0; k < lobe_resolution_phi; ++k)
    {
      int k_next = (k + 1) % lobe_resolution_phi;

      int tj[2][3] = {{j, j + 1, j + 1}, {j, j + 1, j}};
      int tk[2][3] = {{k, k, k_next}, {k, k_next, k_next}};

      for (int t = 0; t < 2; ++t)
      {
        glm::vec3 p0 = lobe_position[tj[t][0]][tk[t][0]];
        glm::vec3 p1 = lobe_position[tj[t][1]][tk[t][1]];
        glm::vec3 p2 = lobe_position[tj[t][2]][tk[t][2]];

        glm::vec3 normal = glm::cross(p1 - p0, p2 - p0);

        if (glm::dot(normal, p0 + p1 + p2) < 0.0f)
          normal = -normal;

        for (int v = 0; v < 3; ++v)
          lobe_normal[tj[t][v]][tk[t][v]] += normal;
      }
    }
  }

  // maillage du lobe, éclairé par une lumière directionnelle (réflexion diffuse calculée par sommet) et plus lumineux là où le lobe est plus grand ;
  // cette lumière sert seulement à voir le relief du lobe, elle ne fait pas partie de l'équation de rendu
  //
  // la lumière est fixe par rapport à la caméra plutôt que par rapport à la scène : elle vient d'en haut à gauche, un peu devant l'observateur
  // (direction (-0.4, -0.6, 1.0) dans l'espace de vue, où y pointe vers le bas et z vers l'observateur), pour que le côté visible du lobe
  // soit toujours éclairé pendant que la caméra tourne autour de la scène ; la direction est ramenée dans l'espace de la scène
  // en lui appliquant la rotation inverse de la caméra (inclinaison puis angle autour de l'axe vertical)
  glm::vec3 light_direction = glm::normalize(glm::vec3(
    glm::rotate(glm::radians(camera_angle), glm::vec3(0.0f, 1.0f, 0.0f)) *
    glm::rotate(glm::radians(camera_tilt), glm::vec3(1.0f, 0.0f, 0.0f)) *
    glm::vec4(-0.4f, -0.6f, 1.0f, 0.0f)));
  ofFloatColor color = brdf_color[brdf_index];

  // reconstruire le maillage triangulaire du lobe à chaque image, en fonction de son état courant (positions et normales des nœuds)
  lobe_mesh.clear();
  lobe_mesh.setMode(OF_PRIMITIVE_TRIANGLES);

  for (int j = 0; j <= lobe_resolution_theta; ++j)
  {
    for (int k = 0; k < lobe_resolution_phi; ++k)
    {
      glm::vec3 normal = glm::length(lobe_normal[j][k]) > 0.0f ? glm::normalize(lobe_normal[j][k]) : glm::vec3(0.0f, -1.0f, 0.0f);
      float value = glm::length(lobe_position[j][k]) / hemisphere_radius;
      float shade = (0.2f + 0.8f * std::max(glm::dot(normal, light_direction), 0.0f)) * (0.5f + 0.5f * value);

      lobe_mesh.addVertex(lobe_position[j][k]);
      lobe_mesh.addColor(ofFloatColor(color.r * shade, color.g * shade, color.b * shade, lobe_surface_alpha));
    }
  }

  for (int j = 0; j < lobe_resolution_theta; ++j)
  {
    for (int k = 0; k < lobe_resolution_phi; ++k)
    {
      int k_next = (k + 1) % lobe_resolution_phi;

      int i00 = j * lobe_resolution_phi + k;
      int i10 = (j + 1) * lobe_resolution_phi + k;
      int i11 = (j + 1) * lobe_resolution_phi + k_next;
      int i01 = j * lobe_resolution_phi + k_next;

      lobe_mesh.addTriangle(i00, i10, i11);
      lobe_mesh.addTriangle(i00, i11, i01);
    }
  }
}

void Renderer::draw()
{
  ofPushMatrix();

  // point x au centre de la scène, un peu sous le centre de la fenêtre,
  // vu du dessus avec une rotation lente de la caméra autour de la normale (transformation inverse de la scène)
  ofTranslate(framebuffer_width / 2.0f, framebuffer_height * 0.65f, 0.0f);
  ofRotateXDeg(-camera_tilt);
  ofRotateYDeg(-camera_angle);

  float r = hemisphere_radius;

  // test de profondeur pour la grille, l'hémisphère et le lobe, qui se cachent les uns les autres ;
  // les vecteurs et les étiquettes sont dessinés ensuite sans test de profondeur, pour rester visibles devant le lobe
  ofEnableDepthTest();

  // dessiner la surface sous forme d'une grille de 8x8 cases dans le plan tangent, dont les lignes sont espacées de r / 3 :
  // les lignes ±3 passent par la base des méridiens de l'hémisphère aux 90 degrés (là où ils touchent la surface)
  ofSetColor(63);
  ofSetLineWidth(line_width_outline);
  float grid_size = r * 4.0f / 3.0f;
  for (index = -4; index <= 4; ++index)
  {
    float s = index * r / 3.0f;
    ofDrawLine(glm::vec3(s, 0.0f, -grid_size), glm::vec3(s, 0.0f, grid_size));
    ofDrawLine(glm::vec3(-grid_size, 0.0f, s), glm::vec3(grid_size, 0.0f, s));
  }

  // dessiner l'hémisphère Ω des directions au-dessus du point x, avec des anneaux aux 15 degrés et des méridiens aux 30 degrés
  ofSetColor(47);
  for (int theta = 15; theta <= 90; theta += 15)
  {
    for (int phi = 0; phi < 360; phi += 5)
      ofDrawLine(to_screen(spherical_to_direction(theta, phi), r), to_screen(spherical_to_direction(theta, phi + 5), r));
  }
  for (int phi = 0; phi < 360; phi += 30)
  {
    for (int theta = 0; theta < 90; theta += 5)
      ofDrawLine(to_screen(spherical_to_direction(theta, phi), r), to_screen(spherical_to_direction(theta + 5, phi), r));
  }

  // dessiner la surface semi-transparente du lobe de la fonction BRDF : le test de profondeur reste actif,
  // mais sans écriture dans le buffer de profondeur, pour que l'arrière du lobe reste visible à travers
  glDepthMask(GL_FALSE);
  lobe_mesh.draw();
  glDepthMask(GL_TRUE);

  ofDisableDepthTest();

  // dessiner la base orthonormée de l'espace tangent avec trois vecteurs de même longueur :
  // la tangente t (rouge) et la binormale b (vert), qui orientent l'anisotropie de la fonction de Ward, et la normale n (cyan)
  ofSetLineWidth(line_width_vector);
  ofSetColor(255, 0, 0);
  ofDrawLine(glm::vec3(0.0f), to_screen(glm::vec3(1.0f, 0.0f, 0.0f), r * 0.5f));
  ofSetColor(0, 255, 0);
  ofDrawLine(glm::vec3(0.0f), to_screen(glm::vec3(0.0f, 1.0f, 0.0f), r * 0.5f));
  ofSetColor(0, 255, 255);
  ofDrawLine(glm::vec3(0.0f), to_screen(glm::vec3(0.0f, 0.0f, 1.0f), r * 0.5f));

  // dessiner la direction de réflexion miroir de ω_i
  ofSetColor(127, 127, 0);
  ofSetLineWidth(line_width_vector * 0.75f);
  ofDrawLine(glm::vec3(0.0f), to_screen(reflection_direction, r * 1.1f));

  // dessiner le rayon de lumière incident, de la lumière vers le point x
  ofSetColor(255, 255, 0);
  ofSetLineWidth(line_width_vector);
  ofDrawLine(to_screen(w_i, r * 1.3f), glm::vec3(0.0f));
  ofDrawSphere(to_screen(w_i, r * 1.3f), marker_radius / 2.0f);

  // dessiner la direction de l'observateur, du point x vers l'observateur (même style que le rayon de lumière incident),
  // terminée par une petite pyramide qui représente l'observateur (le frustum de sa caméra) : son sommet est la position
  // de l'observateur et sa base carrée est tournée vers le point x
  glm::vec3 apex = w_o * r * 1.3f;
  glm::vec3 base = w_o * (r * 1.3f - marker_radius * 2.0f);

  // deux axes perpendiculaires à ω_o pour orienter la base de la pyramide (la tangente t quand ω_o est presque parallèle à la normale)
  glm::vec3 axis_u = glm::normalize(glm::cross(w_o, w_o.z < 0.99f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(1.0f, 0.0f, 0.0f)));
  glm::vec3 axis_v = glm::cross(w_o, axis_u);

  glm::vec3 corner[4];
  corner[0] = base + (axis_u + axis_v) * marker_radius;
  corner[1] = base + (axis_u - axis_v) * marker_radius;
  corner[2] = base - (axis_u + axis_v) * marker_radius;
  corner[3] = base - (axis_u - axis_v) * marker_radius;

  ofSetColor(255);
  ofSetLineWidth(line_width_vector);
  ofDrawLine(glm::vec3(0.0f), to_screen(base, 1.0f));

  ofSetLineWidth(line_width_vector / 2.0f);
  for (int i = 0; i < 4; ++i)
  {
    ofDrawLine(to_screen(apex, 1.0f), to_screen(corner[i], 1.0f));
    ofDrawLine(to_screen(corner[i], 1.0f), to_screen(corner[(i + 1) % 4], 1.0f));
  }

  // dessiner un halo blanc là où la direction de l'observateur traverse le lobe, à une distance proportionnelle à f(x, ω_i, ω_o)
  float value = brdf_max > 0.0f ? std::min(brdf_value / brdf_max, 1.0f) : 0.0f;
  ofDrawSphere(to_screen(w_o, r * value), marker_radius * 0.75f);
  ofSetColor(brdf_color[brdf_index]);
  ofDrawSphere(to_screen(w_o, r * value), marker_radius / 2.0f);

  // dessiner le point x, avec un niveau de gris égal à la radiance l_o reflétée vers l'observateur (le résultat de l'équation de rendu,
  // ce que l'observateur voit au point x) ; l_o peut dépasser 1, alors il est ramené entre 0 et 1 avec le mappage tonal de Reinhard
  // (un halo blanc entoure le point, comme le marqueur sur le lobe, pour qu'il reste visible même quand l_o est presque nul)
  ofSetColor(255);
  ofDrawSphere(glm::vec3(0.0f), marker_radius * 0.75f);
  ofSetColor(255 * l_o / (1.0f + l_o));
  ofDrawSphere(glm::vec3(0.0f), marker_radius / 2.0f);

  // dessiner l'étiquette de chaque élément
  ofSetColor(255);
  ofDrawBitmapString("x", marker_radius, marker_radius * 1.5f, 0.0f);
  ofDrawBitmapString("w_o", to_screen(w_o, r * 1.4f));
  ofSetColor(255, 255, 0);
  ofDrawBitmapString("w_i", to_screen(w_i, r * 1.4f));
  ofSetColor(127, 127, 0);
  ofDrawBitmapString("r", to_screen(reflection_direction, r * 1.15f));
  ofSetColor(0, 255, 255);
  ofDrawBitmapString("n", to_screen(glm::vec3(0.0f, 0.0f, 1.0f), r * 0.55f));
  ofSetColor(255, 0, 0);
  ofDrawBitmapString("t", to_screen(glm::vec3(1.0f, 0.0f, 0.0f), r * 0.55f));
  ofSetColor(0, 255, 0);
  ofDrawBitmapString("b", to_screen(glm::vec3(0.0f, 1.0f, 0.0f), r * 0.55f));

  ofPopMatrix();

  // dessiner la fonction BRDF, les directions et les termes de l'équation de rendu
  float x = 16.0f;
  float y = 24.0f;
  float line_height = 16.0f;

  ofSetColor(brdf_color[brdf_index]);
  ofDrawBitmapString("brdf     " + ofToString(brdf_index + 1) + " " + brdf_name[brdf_index] + "  " + brdf_parameter_text(), x, y);

  y += line_height;
  ofSetColor(255, 255, 0);
  ofDrawBitmapString("w_i      theta " + ofToString(theta_i, 1) + "  phi " + ofToString(fmod(phi_i + 360.0f, 360.0f), 1), x, y);

  y += line_height;
  ofSetColor(255);
  ofDrawBitmapString("w_o      theta " + ofToString(theta_o, 1) + "  phi " + ofToString(phi_o, 1), x, y);

  // équation de rendu de Kajiya ; la police bitmap n'a pas le symbole ∫, alors une case vide est laissée à sa place dans le texte
  // (marquée par $) et le symbole est dessiné par-dessus avec une courbe en S
  string equation = "l_o(x, w_o) = l_e(x, w_o) + $ f(x, w_i, w_o) l_i(x, w_i) (n.w_i) dw_i";
  size_t integral_column = equation.find("$");
  equation[integral_column] = ' ';

  y += line_height;
  ofSetColor(127);
  ofDrawBitmapString("render   " + equation, x, y);

  // symbole ∫, centré dans sa case de 8 pixels, du crochet en haut à droite au crochet en bas à gauche
  // (il dépasse un peu la hauteur des lettres, de 11 pixels au-dessus de la ligne de base à 3 pixels en dessous)
  float integral_x = x + (9 + integral_column) * 8.0f + 4.0f;
  float integral_top = y - 11.0f;
  float integral_bottom = y + 3.0f;

  ofPolyline integral_symbol;
  integral_symbol.addVertex(integral_x + 3.0f, integral_top + 2.0f);
  integral_symbol.addVertex(integral_x + 2.0f, integral_top);
  integral_symbol.addVertex(integral_x + 0.5f, integral_top + 1.0f);
  integral_symbol.addVertex(integral_x, integral_top + 4.0f);
  integral_symbol.addVertex(integral_x, integral_bottom - 4.0f);
  integral_symbol.addVertex(integral_x - 0.5f, integral_bottom - 1.0f);
  integral_symbol.addVertex(integral_x - 2.0f, integral_bottom);
  integral_symbol.addVertex(integral_x - 3.0f, integral_bottom - 2.0f);

  ofSetLineWidth(2.0f);
  integral_symbol.draw();

  // valeur courante de chaque terme de l'équation de rendu, sous ce terme (la police bitmap a 8 pixels par caractère) ;
  // avec un seul rayon de lumière incident, l'intégrale se réduit au terme de la direction ω_i
  float column = x + 9 * 8.0f;
  y += line_height;
  ofSetColor(255);
  ofDrawBitmapString(ofToString(l_o, 3), column + equation.find("l_o(") * 8.0f, y);
  ofDrawBitmapString(ofToString(l_e, 3), column + equation.find("l_e(") * 8.0f, y);
  ofDrawBitmapString(ofToString(brdf_value, 3), column + equation.find("f(") * 8.0f, y);
  ofDrawBitmapString(ofToString(l_i, 3), column + equation.find("l_i(") * 8.0f, y);
  ofDrawBitmapString(ofToString(w_i.z, 3), column + equation.find("(n.w_i)") * 8.0f, y);

  // pic du lobe : la plus grande valeur de la fonction BRDF sur l'hémisphère pour ω_i (distance entre x et la pointe du lobe),
  // juste au-dessus de la ligne energy pour comparer les deux : quand le lobe se concentre (touche c) ou que ω_i devient rasant,
  // le pic monte bien au-dessus de 1 alors que l'énergie reste <= 1, parce que f est une densité par unité d'angle solide
  // et non un pourcentage : un pic plus haut est aussi plus étroit
  y += line_height;
  ofDrawBitmapString("peak     f max = " + ofToString(brdf_max_sample, 3), x, y);

  y += line_height;
  ofSetColor(reflectance <= 1.0f ? ofColor(0, 255, 255) : ofColor(255, 0, 0));
  ofDrawBitmapString(
    "energy   integral of f (n.w_o) dw_o = " + ofToString(reflectance, 3) +
    (reflectance <= 1.0f ? "  (<= 1, energy conserved)" : "  (> 1, energy not conserved)"), x, y);

  // coupe du lobe dans le plan d'incidence, en haut à droite
  draw_polar_plot();
}

// fonction qui dessine la coupe du lobe dans le plan d'incidence (le plan qui contient la normale n et la direction ω_i) :
// chaque direction du plan fait un angle α avec la normale, du côté de ω_i (α > 0) ou du côté de la réflexion miroir r (α < 0),
// et la distance entre x et la courbe est proportionnelle à f(x, ω_i, ω), avec la même normalisation que le lobe en 3D
void Renderer::draw_polar_plot()
{
  float plot_radius = framebuffer_height * 0.18f;
  // décalage du graphique à partir du coin supérieur droit de la fenêtre
  float offset = framebuffer_height * 0.02f;

  float center_x = framebuffer_width - offset * 2.0f - plot_radius * 1.1f;
  float center_y = offset + plot_radius * 1.1f;

  // direction de ω_i projetée dans le plan tangent, qui oriente le plan d'incidence
  float phi = glm::radians(phi_i);

  // dessiner le demi-cercle des directions, la surface et la normale
  ofSetLineWidth(line_width_outline * 2.0f);
  ofSetColor(47);
  for (int a = -90; a < 90; a += 5)
  {
    float a0 = glm::radians((float) a);
    float a1 = glm::radians((float) a + 5.0f);
    ofDrawLine(center_x + sin(a0) * plot_radius, center_y - cos(a0) * plot_radius, center_x + sin(a1) * plot_radius, center_y - cos(a1) * plot_radius);
  }
  ofSetColor(95);
  ofDrawLine(center_x - plot_radius * 1.1f, center_y, center_x + plot_radius * 1.1f, center_y);
  ofSetColor(0, 255, 255);
  ofDrawLine(center_x, center_y, center_x, center_y - plot_radius * 0.5f);

  // dessiner la direction ω_i (α = θ_i) et la direction de réflexion miroir r (α = -θ_i)
  float alpha_i = glm::radians(theta_i);
  ofSetColor(255, 255, 0);
  ofDrawLine(center_x, center_y, center_x + sin(alpha_i) * plot_radius * 1.1f, center_y - cos(alpha_i) * plot_radius * 1.1f);
  ofSetColor(127, 127, 0);
  ofDrawLine(center_x, center_y, center_x - sin(alpha_i) * plot_radius * 1.1f, center_y - cos(alpha_i) * plot_radius * 1.1f);

  // points de la courbe de la fonction BRDF dans le plan d'incidence, dans un éventail de triangles autour du point x
  ofMesh polar_mesh;
  polar_mesh.setMode(OF_PRIMITIVE_TRIANGLE_FAN);
  polar_mesh.addVertex(glm::vec3(center_x, center_y, 0.0f));

  for (int i = 0; i <= polar_plot_resolution; ++i)
  {
    float alpha = glm::radians(-90.0f + 180.0f * i / polar_plot_resolution);

    // direction du plan d'incidence dans l'espace tangent : du côté de ω_i quand α > 0 et du côté opposé quand α < 0
    glm::vec3 w = glm::vec3(sin(alpha) * cos(phi), sin(alpha) * sin(phi), cos(alpha));

    // évaluation de la fonction BRDF dans la direction ω du plan d'incidence : f(x, ω_i, ω), normalisée par le maximum comme le lobe 3D
    float value = brdf_max > 0.0f ? std::min(brdf(w_i, w) / brdf_max, 1.0f) : 0.0f;

    polar_mesh.addVertex(glm::vec3(center_x + sin(alpha) * plot_radius * value, center_y - cos(alpha) * plot_radius * value, 0.0f));
  }

  // remplir la coupe du lobe avec la couleur de la fonction BRDF, en semi-transparence
  ofSetColor(brdf_color[brdf_index], 255 * polar_plot_alpha);
  polar_mesh.draw();

  // dessiner le contour de la coupe du lobe (le premier sommet de l'éventail est le point x)
  ofSetColor(brdf_color[brdf_index]);
  ofSetLineWidth(line_width_lobe);
  for (int i = 2; i < (int) polar_mesh.getNumVertices(); ++i)
    ofDrawLine(polar_mesh.getVertex(i - 1), polar_mesh.getVertex(i));
}

void Renderer::reset()
{
  resize();

  // la plus grande valeur lissée repart des paramètres initiaux, sans transition
  brdf_max = 0.0f;

  // paramètres de chaque fonction BRDF
  lambert_albedo = 0.8f;

  phong_spec = 0.8f;
  phong_brightness = 32.0f;

  blinn_phong_spec = 0.8f;
  blinn_phong_brightness = 128.0f;

  // laiton laminé (rolled brass), un des matériaux mesurés par Ward : diff, spec, slope x et slope y
  ward_diff = 0.10f;
  ward_spec = 0.33f;
  ward_slope_x_base = 0.050f;
  ward_slope_y_base = 0.160f;
  ward_slope_scale = 1.0f;

  // aluminium, dont la réflectance à incidence normale f0 est de 0.91 (un métal n'a pas de réflexion diffuse)
  cook_torrance_f0 = 0.91f;
  cook_torrance_roughness = 0.4f;

  // centre et étendue du balayage du rayon incident (en degrés)
  theta_i_center = 40.0f;
  phi_i_center = 180.0f;
  theta_i_range = 70.0f;
  phi_i_range = 180.0f;

  // direction initiale de l'observateur, du côté opposé à la lumière
  theta_o = 45.0f;
  phi_o = 0.0f;

  ofLog() << "<reset>";
}

// fonction qui recalcule les dimensions qui dépendent de la taille de la fenêtre, sans toucher aux autres paramètres
void Renderer::resize()
{
  framebuffer_width = ofGetWidth();
  framebuffer_height = ofGetHeight();

  // rayon de l'hémisphère au-dessus du point x, qui est aussi la taille maximale du lobe
  hemisphere_radius = framebuffer_height * 0.3f;
}

// fonction qui sélectionne une fonction BRDF
void Renderer::select_brdf(int brdf)
{
  brdf_index = brdf;

  // la plus grande valeur lissée repart de la nouvelle fonction BRDF, sans transition depuis l'ancienne
  brdf_max = 0.0f;

  ofLog() << "<select brdf: " << brdf_name[brdf_index] << ">";
}

// fonction qui concentre (facteur > 1) ou dilate (facteur < 1) le lobe de la fonction BRDF sélectionnée, entre deux seuils
void Renderer::concentrate_lobe(float factor)
{
  // la plus grande valeur lissée repart des nouveaux paramètres, sans transition
  brdf_max = 0.0f;

  switch (brdf_index)
  {
    case brdf_lambert:
      // la réflexion diffuse est la même dans toutes les directions, elle n'a pas de lobe à concentrer
      break;

    case brdf_phong:
      phong_brightness = ofClamp(phong_brightness * factor, 1.0f, 512.0f);
      break;

    case brdf_blinn_phong:
      blinn_phong_brightness = ofClamp(blinn_phong_brightness * factor, 1.0f, 1024.0f);
      break;

    case brdf_ward:
      // les deux rugosités changent dans le même rapport, ce qui garde l'anisotropie du matériau
      ward_slope_scale = ofClamp(ward_slope_scale / factor, 0.5f, 3.0f);
      break;

    case brdf_cook_torrance:
      cook_torrance_roughness = ofClamp(cook_torrance_roughness / factor, 0.2f, 1.0f);
      break;

    default:
      break;
  }

  ofLog() << "<" << brdf_name[brdf_index] << ": " << brdf_parameter_text() << ">";
}

// fonction BRDF sélectionnée, évaluée pour une direction incidente ω_i et une direction réfléchie ω_o (dans l'espace tangent)
float Renderer::brdf(const glm::vec3& w_i, const glm::vec3& w_o)
{
  // cosinus des angles avec la normale : dans l'espace tangent, n = (0, 0, 1), alors le produit scalaire
  // n • ω_i = 0 * w_i.x + 0 * w_i.y + 1 * w_i.z se réduit à la composante w_i.z (de même pour ω_o avec w_o.z)
  float cos_theta_i = w_i.z;
  float cos_theta_o = w_o.z;

  // la lumière et l'observateur doivent être du côté visible de la surface
  if (cos_theta_i <= 0.0001f || cos_theta_o <= 0.0001f)
    return 0.0f;

  // demi-vecteur entre ω_i et ω_o
  glm::vec3 h = glm::normalize(w_i + w_o);

  switch (brdf_index)
  {
    case brdf_lambert:
    {
      // réflexion diffuse de Lambert : albedo / π, la même valeur dans toutes les directions ;
      // c'est une vraie fonction BRDF : l'intégrale de (albedo / π) cos θ sur l'hémisphère donne exactement l'albedo,
      // alors l'énergie est conservée tant que l'albedo est inférieur ou égal à 1 (sans le facteur 1 / π, elle ne le serait pas)
      return lambert_albedo / PI;
    }

    case brdf_phong:
    {
      // réflexion spéculaire de Phong, autour de la direction de réflexion miroir r de ω_i ;
      // le modèle original est empirique et ne conserve pas l'énergie : son pic reste à spec quel que soit l'exposant,
      // alors un lobe étroit reflète moins d'énergie et un lobe large peut en refléter plus qu'il en reçoit ;
      // le facteur de normalisation (brightness + 2) / 2π fait monter le pic quand le lobe se concentre, ce qui garde
      // l'énergie reflétée inférieure ou égale à spec (une fonction BRDF plausible, mais sans base physique) ;
      // dans l'espace tangent, r = 2 (n • ω_i) n - ω_i = 2 w_i.z (0, 0, 1) - (w_i.x, w_i.y, w_i.z) = (-w_i.x, -w_i.y, w_i.z)
      glm::vec3 r = glm::vec3(-w_i.x, -w_i.y, w_i.z);
      float cos_alpha = std::max(glm::dot(r, w_o), 0.0f);
      return phong_spec * (phong_brightness + 2.0f) / (2.0f * PI) * pow(cos_alpha, phong_brightness);
    }

    case brdf_blinn_phong:
    {
      // réflexion spéculaire de Blinn-Phong, autour de la normale avec le demi-vecteur h ;
      // comme celui de Phong, le modèle original ne conserve pas l'énergie, et le facteur (brightness + 8) / 8π
      // est une approximation courante de sa normalisation (l'énergie est à peu près conservée, mais pas exactement) ;
      // dans l'espace tangent, n = (0, 0, 1), alors n • h se réduit à la composante h.z
      return blinn_phong_spec * (blinn_phong_brightness + 8.0f) / (8.0f * PI) * pow(std::max(h.z, 0.0f), blinn_phong_brightness);
    }

    case brdf_ward:
    {
      // fonction BRDF de Ward, basée sur des mesures de matériaux réels :
      // sa normalisation n'est exacte que pour des rugosités d'environ 0.2 ou moins (la touche x peut dépasser cette limite,
      // et le lobe reflète alors un peu moins d'énergie qu'il devrait) ;
      // dans l'espace tangent, t = (1, 0, 0), b = (0, 1, 0) et n = (0, 0, 1), alors les produits scalaires h • t, h • b et h • n
      // se réduisent aux composantes h.x, h.y et h.z
      float h_t = h.x / ward_slope_x;
      float h_b = h.y / ward_slope_y;
      float exponent = -2.0f * (h_t * h_t + h_b * h_b) / (1.0f + h.z);
      float normalization = 1.0f / (sqrt(cos_theta_i * cos_theta_o) * 4.0f * PI * ward_slope_x * ward_slope_y);
      return ward_diff / PI + ward_spec * normalization * exp(exponent);
    }

    case brdf_cook_torrance:
    {
      // réflexion spéculaire de Cook-Torrance : d g f / (4 (ω_i • n) (ω_o • n)) ;
      // ce modèle est basé sur la physique des microfacettes et de l'effet de Fresnel, et ne reflète jamais plus d'énergie qu'il en reçoit
      float r = cook_torrance_roughness;

      // d : distribution des microfacettes de Trowbridge-Reitz
      float a = r * r;
      float a2 = a * a;
      // (dans l'espace tangent, n • h se réduit à la composante h.z)
      float ndh = std::max(h.z, 0.0f);
      float den = ndh * ndh * (a2 - 1.0f) + 1.0f;
      float d = a2 / (PI * den * den);

      // g : fonction géométrique de Smith, avec la fonction de Schlick-Beckmann pour l'ombrage (ω_i) et l'occlusion (ω_o)
      float k = (r + 1.0f) * (r + 1.0f) / 8.0f;
      float shadow = cos_theta_i / (cos_theta_i * (1.0f - k) + k);
      float occlusion = cos_theta_o / (cos_theta_o * (1.0f - k) + k);
      float g = shadow * occlusion;

      // f : effet de Fresnel avec l'approximation de Schlick-Fresnel, selon h • ω_o
      float f = cook_torrance_f0 + (1.0f - cook_torrance_f0) * pow(1.0f - std::max(glm::dot(h, w_o), 0.0f), 5.0f);

      // (ω_i • n) et (ω_o • n) sont les composantes w_i.z et w_o.z calculées au début de la fonction
      return d * g * f / (4.0f * cos_theta_i * cos_theta_o);
    }

    default:
      return 0.0f;
  }
}

// fonction qui retourne le texte des paramètres de la fonction BRDF sélectionnée
string Renderer::brdf_parameter_text()
{
  switch (brdf_index)
  {
    case brdf_lambert:
      return "albedo " + ofToString(lambert_albedo, 2);

    case brdf_phong:
      return "spec " + ofToString(phong_spec, 2) + "  brightness " + ofToString(phong_brightness, 0);

    case brdf_blinn_phong:
      return "spec " + ofToString(blinn_phong_spec, 2) + "  brightness " + ofToString(blinn_phong_brightness, 0);

    case brdf_ward:
      return "diff " + ofToString(ward_diff, 2) + "  spec " + ofToString(ward_spec, 2) +
        "  slope x " + ofToString(ward_slope_x, 3) + "  slope y " + ofToString(ward_slope_y, 3) + "  (rolled brass)";

    case brdf_cook_torrance:
      return "f0 " + ofToString(cook_torrance_f0, 2) + "  roughness " + ofToString(cook_torrance_roughness, 2) + "  (aluminum)";

    default:
      return "";
  }
}

// fonction qui retourne l'angle θ (en degrés) d'un anneau de la grille du lobe ; le dernier anneau est placé un demi-intervalle
// sous l'horizon plutôt qu'exactement à 90 degrés, où la fonction BRDF vaut 0 : sinon, ce dernier anneau serait ramené au point x
// et des triangles très minces relieraient le bord du lobe au point x, à plat sur la surface
float Renderer::lobe_theta(int j)
{
  return std::min(90.0f * j / lobe_resolution_theta, 90.0f - 45.0f / lobe_resolution_theta);
}

// fonction qui convertit des coordonnées sphériques (θ et φ en degrés) en une direction normalisée dans l'espace tangent
glm::vec3 Renderer::spherical_to_direction(float theta, float phi)
{
  float t = glm::radians(theta);
  float p = glm::radians(phi);

  return glm::vec3(sin(t) * cos(p), sin(t) * sin(p), cos(t));
}

// fonction qui convertit une direction de l'espace tangent en position dans la scène, à une distance du point x
// (la normale pointe vers le haut de la fenêtre, où l'axe y est négatif, et la binormale vers l'avant de la scène)
glm::vec3 Renderer::to_screen(const glm::vec3& direction, float length)
{
  return glm::vec3(direction.x, -direction.z, direction.y) * length;
}

// fonction d'oscillation x(t) = amplitude * sin(2 * PI * t / période)
float Renderer::oscillate(float time, float amplitude, float period)
{
  return amplitude * sin(2.0 * PI * time / period);
}
