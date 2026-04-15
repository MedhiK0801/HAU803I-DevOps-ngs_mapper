/*****************************************************************************
* Copyright 2025-2026 -- Alban Mancheron                                     *
*                                                                            *
* Author: Alban Mancheron <alban.mancheron@umontpellier.fr>                  *
*                                                                            *
******************************************************************************
*                                                                            *
* Ce logiciel est un programme informatique servant à illustrer les concepts *
* de DevOps vus dans le cadre de l'UE HAU803I.                               *
*                                                                            *
* Ce logiciel est régi par la licence CeCILL soumise au droit français et    *
* respectant les principes de diffusion des logiciels libres. Vous pouvez    *
* utiliser, modifier et/ou redistribuer ce programme sous les conditions     *
* de la licence CeCILL telle que diffusée par le CEA, le CNRS et l'INRIA     *
* sur le site "http://www.cecill.info".                                      *
*                                                                            *
* En contrepartie de l'accessibilité au code source et des droits de copie,  *
* de modification et de redistribution accordés par cette licence, il n'est  *
* offert aux utilisateurs qu'une garantie limitée.  Pour les mêmes raisons,  *
* seule une responsabilité restreinte pèse sur l'auteur du programme,  le    *
* titulaire des droits patrimoniaux et les concédants successifs.            *
*                                                                            *
* A cet égard  l'attention de l'utilisateur est attirée sur les risques      *
* associés au chargement,  à l'utilisation,  à la modification et/ou au      *
* développement et à la reproduction du logiciel par l'utilisateur étant     *
* donné sa spécificité de logiciel libre, qui peut le rendre complexe à      *
* manipuler et qui le réserve donc à des développeurs et des professionnels  *
* avertis possédant  des  connaissances  informatiques approfondies.  Les    *
* utilisateurs sont donc invités à charger  et  tester  l'adéquation  du     *
* logiciel à leurs besoins dans des conditions permettant d'assurer la       *
* sécurité de leurs systèmes et ou de leurs données et, plus généralement,   *
* à l'utiliser et l'exploiter dans les mêmes conditions de sécurité.         *
*                                                                            *
* Le fait que vous puissiez accéder à cet en-tête signifie que vous avez     *
* pris connaissance de la licence CeCILL, et que vous en avez accepté les    *
* termes.                                                                    *
*                                                                            *
*****************************************************************************/

#include <iostream>
#include <libgen.h>

#include "suffix_array.h"

using namespace std;

int main(int argc, char **argv) {

  if (argc <= 1) {
    cerr << "usage: " << basename(argv[0])
         << " <word> [query1 query2 ...]"
         << endl;
    return 1;
  }

  const string ref(argv[1]);
  SuffixArray sa(ref);

  cout << sa << endl;
  
  for (int i = 2; i < argc; ++i) {
    cout << "Query string: '" << argv[i] << "'" << endl
         << " - has occurrence(s): " << sa.contains(argv[i]) << endl
         << " - nb occurrences: " << sa.nbOccurrences(argv[i]) << endl
         << " - list of occurrences: ";
    vector<size_t> positions = sa.occurrences(argv[i]);
    if (positions.empty()) {
      cout << "<empty>";
    }
    cout << endl;
    for (size_t i = 0; i < positions.size(); ++i) {
      cout << "   - " << i << " = REF[" << positions[i] << "..*]  = '";
      sa.printSuffix(positions[i]);
      cout << "'" << endl;
    }
    cout << endl;
  }

  cout << "That's All, Folks!!!" << endl;

  return 0;
}
