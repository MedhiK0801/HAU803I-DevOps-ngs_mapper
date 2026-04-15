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

#include "biological_sequence.h"

#include <exception>
#include <cmath>

using namespace std;

string trim(const string &s) {
  string res = "";
  size_t n = s.length();
  size_t deb = 0;
  // On cherche le premier symbole visible (qui ne soit pas un espace).
  while ((deb < n) && (s[deb] <= ' ')) {
    ++deb;
  }
  if (deb < n) {
    // Il existe au moins un caractère visible sinon on aurait (deb == n)
    // Et donc on a également n > 0 (et par conséquent n - 1 >= 0)
    // On cherche le dernier symbole visible (qui ne soit pas un espace).
    while (s[n - 1] <= ' ') {
      --n;
    }
    res = s.substr(deb, n - deb);
  }
  return res;
}

string BiologicalSequence::description() const {
  return _description;
}

void BiologicalSequence::description(const string &desc) {
  _description = trim(desc);
}

string BiologicalSequence::sequence() const {
  return _data;
}

size_t BiologicalSequence::length() const {
  return _data.length();
}

void BiologicalSequence::sequence(const string &seq) {
  _quality.clear();
  _data = seq;
  type(_type); // This throw an exception if sequence doesn't fit the
               // existing type requirements.
}

char BiologicalSequence::getSymbolAt(size_t p) const {
  return _data[p];
}

string BiologicalSequence::operator()(size_t first, size_t last) const {
  string res(last - first + 1, '?');
  for (size_t i = first; i <= last; ++i) {
    res[i - first] = _data[i];
  }
  return res;
}

void BiologicalSequence::quality(const string &qual) {
  size_t n = _data.length();
  size_t m = qual.length();
  size_t nb = ((n < m) ? n : m); // The minimum between n and m
  _quality.resize(nb);
  for (size_t i = 0; i < nb; ++i) {
    char c = qual[i];
    if ((c > 32) && (c < 127)) {
      _quality[i] = c;
    } else {
      std::terminate();
    }
  }

}

double BiologicalSequence::getProbabilityOfIncorrectSymbolAt(size_t p) const {
  double q = -1.0;
  if (p < _quality.length()) {
    q = _quality[p] - 33;
    q /= 10.;
    q = std::pow(10, -q);
  }
  return q;
}

BiologicalSequence::BiologicalType BiologicalSequence::type() const {
  return _type;
}

void BiologicalSequence::type(BiologicalSequence::BiologicalType type) {
  bool valid;
  switch (type) {
  case UNKNOWN:
    valid = true;
    break;
  case STRICT_DNA:
    valid = _isStrictDNA();
    break;
  case EXTENDED_DNA:
    valid = _isExtendedDNA();
    break;
  case STRICT_RNA:
    valid = _isStrictRNA();
    break;
  case EXTENDED_RNA:
    valid = _isExtendedRNA();
    break;
  case AMINO_ACID:
    valid = _isAminoAcid();
    break;
  }
  if (!valid) {
    throw "Type isn't compatible withto the current biological sequence";
  }
  _type = type;
}


BiologicalSequence::BiologicalType _nextType(BiologicalSequence::BiologicalType type) {
  switch (type) {
  case BiologicalSequence::UNKNOWN:
    type = BiologicalSequence::STRICT_DNA;
    break;
  case BiologicalSequence::STRICT_DNA:
    type = BiologicalSequence::EXTENDED_DNA;
    break;
  case BiologicalSequence::EXTENDED_DNA:
    type = BiologicalSequence::STRICT_RNA;
    break;
  case BiologicalSequence::STRICT_RNA:
    type = BiologicalSequence::EXTENDED_RNA;
    break;
  case BiologicalSequence::EXTENDED_RNA:
    type = BiologicalSequence::AMINO_ACID;
    break;
  case BiologicalSequence::AMINO_ACID:
    type = BiologicalSequence::UNKNOWN;
    break;
  }
  return type;
}

void BiologicalSequence::autoDetectBiologicalType() {
  bool ok;
  BiologicalType type = UNKNOWN;
  do {
    ok = true;
    type = _nextType(type);
    try {
      this->type(type);
    } catch (...) {
      ok = false;
    }
  } while (!ok);
}

bool BiologicalSequence::_isFromAlphabet(char c, const string &alphabet) const {
  // Force c to uppercase
  if (c >= 'a') {
    c -= 'a' - 'A';
  }
  return (alphabet.find(c) != string::npos);
}

bool BiologicalSequence::_isFromAlphabet(const string &alphabet) const {
  bool ok = true;
  size_t i = 0, n = _data.length();
  while (ok && (i < n)) {
    ok = _isFromAlphabet(_data[i++], alphabet);
  }
  return ok;
}

#define STRICT_DNA_ALPHABET "ACGT"
#define EXTENDED_DNA_ALPHABET "ACGTWSRYMKBDHVN"
#define STRICT_RNA_ALPHABET "ACGU"
#define EXTENDED_RNA_ALPHABET "ACGUWSRYMKBDHVN"
#define AMINO_ACID_ALPHABET "ABCDEFGHIKLMNPQRSTUVWXYZ"

bool BiologicalSequence::_isStrictDNA() const {
  return _isFromAlphabet(STRICT_DNA_ALPHABET);
}

bool BiologicalSequence::_isExtendedDNA() const {
  return _isFromAlphabet(EXTENDED_DNA_ALPHABET);
}

bool BiologicalSequence::_isStrictRNA() const {
  return _isFromAlphabet(STRICT_DNA_ALPHABET);
}

bool BiologicalSequence::_isExtendedRNA() const {
  return _isFromAlphabet(EXTENDED_DNA_ALPHABET);
}

bool BiologicalSequence::_isAminoAcid() const {
  return _isFromAlphabet(AMINO_ACID_ALPHABET);
}

bool BiologicalSequence::isValidSymbol(char c) const {
  bool ok;
  switch (_type) {
  case BiologicalSequence::UNKNOWN:
    ok = true;
    break;
  case BiologicalSequence::STRICT_DNA:
    ok = _isFromAlphabet(c, STRICT_DNA_ALPHABET);
    break;
  case BiologicalSequence::EXTENDED_DNA:
    ok = _isFromAlphabet(c, EXTENDED_DNA_ALPHABET);
    break;
  case BiologicalSequence::STRICT_RNA:
    ok = _isFromAlphabet(c, STRICT_RNA_ALPHABET);
    break;
  case BiologicalSequence::EXTENDED_RNA:
    ok = _isFromAlphabet(c, EXTENDED_RNA_ALPHABET);
    break;
  case BiologicalSequence::AMINO_ACID:
    ok = _isFromAlphabet(c, AMINO_ACID_ALPHABET);
    break;
  }
  return ok;
}


// -----------------------------------------------------------------------------
// Complémentaire inversé (ajout projet).
//
// La complémentation ignore la casse en entrée et renvoie des symboles
// en majuscules. Les symboles IUPAC dégénérés sont complémentés selon
// leur définition standard (R<->Y, K<->M, S<->S, W<->W, B<->V, D<->H, N<->N).
// Les bases d'ARN U sont complémentées en A (comme T).
// Pour les séquences ambigues ou amino-acides, on lève une exception.
// -----------------------------------------------------------------------------
static char _complementSymbol(char c) {
  switch (c) {
    case 'A': case 'a': return 'T';
    case 'T': case 't': return 'A';
    case 'U': case 'u': return 'A';
    case 'C': case 'c': return 'G';
    case 'G': case 'g': return 'C';
    // IUPAC dégénérés
    case 'R': case 'r': return 'Y';  // A/G <-> T/C
    case 'Y': case 'y': return 'R';
    case 'S': case 's': return 'S';  // C/G
    case 'W': case 'w': return 'W';  // A/T
    case 'K': case 'k': return 'M';  // G/T <-> C/A
    case 'M': case 'm': return 'K';
    case 'B': case 'b': return 'V';
    case 'V': case 'v': return 'B';
    case 'D': case 'd': return 'H';
    case 'H': case 'h': return 'D';
    case 'N': case 'n': return 'N';
    default:
      // caractère inconnu : on renvoie 'N' pour rester tolérant.
      return 'N';
  }
}

BiologicalSequence BiologicalSequence::reverseComplement() const {
  if (_type == AMINO_ACID) {
    std::terminate(); // pas de reverse complement pour une protéine
  }
  BiologicalSequence res;
  // Nouvelle description, pour garder la traçabilité.
  res.description(_description + " [revcomp]");
  // Séquence biologique inversée et complémentée.
  string rc(_data.size(), '?');
  size_t n = _data.size();
  for (size_t i = 0; i < n; ++i) {
    rc[i] = _complementSymbol(_data[n - 1 - i]);
  }
  res._data = rc;
  res._type = _type;
  // Qualité : si elle existe, elle doit être inversée aussi (pas complémentée
  // évidemment, puisque c'est une valeur numérique liée à la base).
  if (!_quality.empty()) {
    string q(_quality.size(), ' ');
    size_t m = _quality.size();
    for (size_t i = 0; i < m; ++i) {
      q[i] = _quality[m - 1 - i];
    }
    res._quality = q;
  }
  return res;
}
