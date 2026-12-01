// IFT3100A26_BRDF/main.cpp
// Exemple de visualisation de fonctions BRDF sous forme de lobes au-dessus d'un
// point x d'une surface. Pour un rayon de lumière incident ω_i qui balaie
// l'hémisphère, le lobe montre la quantité de lumière reflétée dans chaque
// direction ω_o. La direction ω_o de l'observateur, le résultat de l'équation
// de rendu de Kajiya et la conservation d'énergie sont affichés à l'écran.
//
// Une fonction BRDF f(x, ω_i, ω_o) donne le ratio entre la radiance reflétée en
// direction de ω_o et l'irradiance reçue de la direction ω_i.
//
// Cette fonction BRDF est insérée dans l'équation de rendu de Kajiya :
// l_o(x, ω_o) = l_e(x, ω_o) + ∫Ω f(x, ω_i, ω_o) l_i(x, ω_i) (n • ω_i) dω_i
//
// Dans cet exemple, la fonction BRDF est évaluée pour toutes les directions ω_o
// de l'hémisphère Ω au-dessus du point x, avec un seul rayon de lumière incident ω_i :
// la distance entre x et le lobe dans une direction est proportionnelle à f(x, ω_i, ω_o).
//
// Toutes les directions sont exprimées dans l'espace tangent de la surface,
// où la tangente t est l'axe x, la binormale b est l'axe y et la normale n = (0, 0, 1) est l'axe z.
//
// Dans cet espace, le produit scalaire d'une direction normalisée ω (ex. ω_i ou ω_o)
// avec un axe de la base se réduit à une de ses composantes :
// n • ω = 0 * ω_x + 0 * ω_y + 1 * ω_z = ω_z = cos θ, où θ est l'angle entre ω et la normale.
//
// Dans le code, n • ω_i s'écrit donc simplement w_i.z, sans appel à glm::dot
// (de même, t • h = h.x et b • h = h.y dans la fonction de Ward).

#include "ofMain.h"
#include "application.h"

int main()
{
  ofSetupOpenGL(1920/2.0f, 1080/2.0f, OF_WINDOW);
  ofRunApp(new Application());
}
