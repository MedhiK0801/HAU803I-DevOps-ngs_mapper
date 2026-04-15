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

#include "suffix_array.h"

#include <algorithm>

using namespace std;

static int _compareStrings(const string &s1, size_t p1,
                           const string &s2, size_t p2) {
  int cmp = 0;
  int lcp = 1;
  size_t n1 = s1.length();
  size_t n2 = s2.length();
  while (!cmp && (p1 < n1) && (p2 < n2)) {
    if (s1[p1] < s2[p2]) {
      cmp = -lcp;
    } else {
      if (s1[p1] > s2[p2]) {
        cmp = lcp;
      } else {
        ++p1;
        ++p2;
        ++lcp;
      }
    }
  }
  if (!cmp) {
    if (p1 < n1) {
      cmp = lcp;
    } else {
      if (p2 < n2) {
        cmp = -lcp;
      }
    }
  }
  return cmp;
}

// Structure cachée permettant de comparer les deux suffixes à deux
// positions données d'un même texte de référence.
struct SuffixComparator {
  const string &ref;
  const size_t n;
  SuffixComparator(const string &ref):
    ref(ref), n(ref.size())
  {
  }

  bool operator()(size_t i, size_t j) const {
    return _compareStrings(ref, i, ref, j) < 0;
  }
};

size_t SuffixArray::_findOccurrence(const string &query) const {
  size_t res = (size_t) -1;
  size_t start = 0;
  size_t end = _sa.size();
  size_t m = query.length();
  while ((res == (size_t) -1) && (start < end)) {
    size_t p = (start + end) / 2;
    int cmp = _compareStrings(_ref, _sa[p], query, 0);
    size_t len = (cmp < 0 ? -cmp : cmp) - 1;
    if (!cmp || (len >= m)) {
      res = p;
    } else {
      if (cmp < 0) {
        start = p + 1;
      } else {
        end = p;
      }
    }
  }
  return res;
}

size_t SuffixArray::_findFirstOccurrence(size_t pos, size_t len) const {
  while ((pos > 0) && (_lcp[pos - 1] >= len)) {
    --pos;
  }
  return pos;
}

size_t SuffixArray::_findLastOccurrence(size_t pos, size_t len) const {
  while ((pos < _lcp.size()) && (_lcp[pos] >= len)) {
    ++pos;
  }
  return pos;
}

SuffixArray::SuffixArray(const string &ref):
  _ref(ref), _sa(), _lcp() {
  size_t n = _ref.length();
  _sa.reserve(n + 1);
  for (size_t i = 0; i <= n; ++i) {
    _sa.push_back(i);
  }
  SuffixComparator comp(_ref);
  sort(_sa.begin(), _sa.end(), comp);
  _lcp.reserve(n + 1);
  for (size_t i = 0; i < n; ++i) {
    int cmp = _compareStrings(_ref, _sa[i], _ref, _sa[i + 1]);
    if (cmp < 0) {
      cmp = -cmp;
    }
    _lcp.push_back(--cmp);
  }
  _lcp.push_back(0);
}

void SuffixArray::print(ostream &os) const {
  size_t n = _sa.size();
  os << "Indexed string: '" << _ref << "':" << endl;
  for (size_t i = 0; i < n; ++i) {
    os << "  - "
         << i
         << "[SA: " << _sa[i]
         << " / "
         << "LCP: " << _lcp[i]
         << "]: '";
    printSuffix(_sa[i]);
    os << "'" << endl;
  }
  os << endl;
}

void SuffixArray::printSuffix(size_t pos, ostream &os) const {
  size_t n = _ref.length();
  while (pos < n) {
    os << _ref[pos++];
  }
}

size_t SuffixArray::nbOccurrences(const string &query) const {
  size_t p = _findOccurrence(query);
  size_t res = 0;
  if (p != (size_t) -1) {
    size_t m = query.length();
    size_t first = _findFirstOccurrence(p, m);
    size_t last = _findLastOccurrence(p, m);
    res = last - first + 1;
  }
  return res;
}

vector<size_t> SuffixArray::occurrences(const string &query) const {
  size_t p = _findOccurrence(query);
  vector<size_t> res;
  if (p != (size_t) -1) {
    size_t m = query.length();
    size_t first = _findFirstOccurrence(p, m);
    size_t last = _findLastOccurrence(p, m);
    res.resize(last - first + 1);
    copy(_sa.begin() + first, _sa.begin() + last + 1, res.begin());
  }
  return res;
}
