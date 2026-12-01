// IFT3100A26_PBR/main.cpp
// Dans cet exemple, différents maillages géométriques sont rendus avec un modèle d'illumination de type PBR.
// La fonction BRDF est celle de Cook-Torrance.
// La fonction de distribution des microfacettes est celle de Trowbridge-Reitz, couramment appelée GGX.
// La fonction géométrique qui permet de calculer l'impact de l'occlusion et de l'ombrage des microfacettes est celle de Schlick-Beckmann, combinée avec la méthode de Smith.
// La fonction qui calcule l'effet de Fresnel est celle de Schlick-Fresnel.
// L'éclairage de la scène provient d'une lumière ponctuelle qui oscille devant la scène (mode animé) ou qui suit la position du curseur (mode manuel), avec la barre d'espacement pour passer d'un mode à l'autre.
// Le matériau utilise 3 textures (source : https://polyhaven.com) :
// - une texture diffuse pour la couleur de base
// - une texture arm qui regroupe l'occlusion ambiante (canal r), la rugosité (canal g) et la métallicité (canal b)
// - une texture de normales pour le normal mapping (touche 6), dont la base TBN est calculée dans le shader de fragments
// Les textures utilisent des mipmaps, puisqu'elles sont réduites à l'écran.
// Le matériau est sélectionné avec les touches 1 à 4, ou avec la touche tab (suivant) et shift + tab (précédent).
// La touche 5 désactive le normal mapping et la touche 7 affiche la scène et les textures du matériau dans une grille de 2x2.
// Les touches w et s changent la rugosité, les touches d et a la métallicité et les touches c et x l'intensité de la lumière.
// Différents attributs du matériau peuvent être configurés à partir d'une interface graphique (ex. couleurs ambiante, diffuse et spéculaire du matériau, facteur de rugosité et métallicité, couleur et intensité de la lumière, paramètres de mappage tonal, correction gamma, etc.).
// Comme dans glTF, les facteurs de métallicité, de rugosité et d'occlusion multiplient les valeurs de la texture arm : à 1, le matériau s'affiche tel qu'il a été créé.

#include "ofMain.h"
#include "application.h"

int main()
{
  ofGLFWWindowSettings window_settings;
  window_settings.setSize(1024, 512);
  window_settings.setGLVersion(3, 3);
  window_settings.numSamples = 4;
  window_settings.doubleBuffering = true;
  ofCreateWindow(window_settings);
  ofRunApp(new Application());
}
