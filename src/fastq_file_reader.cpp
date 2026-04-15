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

#include "fastq_file_reader.h"

#include <limits>
#include <string>
#include <sstream>

using namespace std;

bool FastqFileReader::_isStartOfSequence() {
  return ((_nextVisibleChar() == '@') && (column() == 1));
  // Order matter since the _nextVisibleChar() might update the file
  // state (and especially the column number)
}

bool FastqFileReader::_isEndOfSequenceBody() {
  return ((_nextVisibleChar() == '+') && (column() == 1));
  // Order matter since the _nextVisibleChar() might update the file
  // state (and especially the column number)
}

size_t FastqFileReader::_gotoEndOfCurrentSequence() {
  if (_isStartOfSequence()) return 0;
  size_t cpt = FileReader::_gotoEndOfCurrentSequence();
  _ifs.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  _updateState('\n');
  size_t nb = cpt;
  while (nb) {
    char c = _ifs.get();
    if (c >= 127) {
      ostringstream msg;
      msg << "Symbol '" << (char) c << "'"  << " ignored";
      _errorMessage(msg.str(), true);
    } else {
      nb -= (c > 32);
    }
    _updateState(c);
  }
  if (_ifs) {
    _nextVisibleChar();
    _ifs.clear();
  }
  return cpt;
}


void FastqFileReader::_parseSequenceQuality(BiologicalSequence &bs) {
  string d;
  _isEndOfSequenceBody(); // To be sure that we are on the '+' delimiter
  _ifs.get(); // consume the '+' character;
  getline(_ifs, d);
  d = trim(d);
  if (!d.empty() && d != bs.description()) {
    _updateState('+');
    ostringstream msg;
    msg << "The current quality description doesn't match the sequence description:\n"
        << "expected description: '" << bs.description() << "'\n"
        << "current description:  '" << d << "'";
    _errorMessage(msg.str(), true);
  }
  _updateState('\n');
  size_t i = 0, nb = bs.length();
  string q(nb, ' ');
  while (i < nb) {
    char c = _ifs.get();
    if ((c > 32) && (c < 127)) {
      q[i++] = c;
    }
    _updateState(c);
  }
  bs.quality(q);
}


FastqFileReader::FastqFileReader(bool warn): FileReader(warn) {
}
