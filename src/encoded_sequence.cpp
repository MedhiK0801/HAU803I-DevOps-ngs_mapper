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

#include "encoded_sequence.h"

#include <cassert>
#include <cstdlib>
#include <cstring>
#include <sstream>

using namespace std;

size_t _getByte(size_t pos) {
  return pos >> 2;
}

size_t _getByteShift(size_t pos) {
  return (3 - (pos & 3)) << 1;
}

static const char _nucleotides[] = "ACGT";

char _nucl2char(EncodedSequence::word_t w, size_t pos) {
  return _nucleotides[(w >> _getByteShift(pos)) & 3];
}

EncodedSequence::word_t _char2nucl(char c) {
  EncodedSequence::word_t w;
  char C = toupper(c);
  // Handling unknown symbols
  switch (C) {
  case 'A':
  case 'C':
  case 'G':
  case 'T':
  case 'U':
    break;
  default:
    stringstream msg;
    msg << "Unknown nucleotide symbol '" << c << "'";
    if ((EncodedSequence::unknown_symbols_behavior == EncodedSequence::WARN_AND_CONTINUE)
        || (EncodedSequence::unknown_symbols_behavior == EncodedSequence::WARN_AND_THROW_EXCEPTION)) {
      cerr << msg.str() << endl;
    }
    if ((EncodedSequence::unknown_symbols_behavior == EncodedSequence::THROW_EXCEPTION)
        || (EncodedSequence::unknown_symbols_behavior == EncodedSequence::WARN_AND_THROW_EXCEPTION)) {
      throw msg.str();
    }
    switch (EncodedSequence::unknown_symbols_handling) {
    case EncodedSequence::SKIP_UNKNOWN_SYMBOLS:
      C = '?';
      break;
    case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_A:
      C = 'A';
      break;
    case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_C:
      C = 'C';
      break;
    case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_G:
      C = 'G';
      break;
    case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_T: // = REPLACE_UNKNOWN_SYMBOLS_BY_U
      C = 'T';
      break;
    case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM:
      C = _nucleotides[rand() & 3];
      break;
    }
  }
  switch (C) {
  case 'A':
    w = 0;
    break;
  case 'C':
    w = 1;
    break;
  case 'G':
    w = 2;
    break;
  case 'T':
  case 'U':
    w = 3;
    break;
  default:
    w = EncodedSequence::word_t(-1);
  }
  return w;
}

const size_t EncodedSequence::npos = (size_t) -1;

EncodedSequence::UnknownSymbolsBehavior EncodedSequence::unknown_symbols_behavior = EncodedSequence::SILENTLY_CONTINUE;

EncodedSequence::UnknownSymbolsHandling EncodedSequence::unknown_symbols_handling = EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM;

EncodedSequence::EncodedSequence(const char *raw_sequence):
  _length(raw_sequence ? strlen(raw_sequence) : 0),
  _raw_size(_getByte(_length ? _length - 1 : 0) + 1),
  _data(new word_t[_raw_size]) {
  for (size_t i = 0; i < _raw_size; ++i) {
    _data[i] = 0;
  }
  size_t nb_skipped = 0;
  for (size_t i = 0; i < _length; ++i) {
    nb_skipped += !setNoCheck(raw_sequence[i], i - nb_skipped);
  }
  assert(nb_skipped <= _length);
  _length -= nb_skipped;
}

EncodedSequence::EncodedSequence(const string &raw_sequence):
  _length(raw_sequence.length()),
  _raw_size(_getByte(_length ? _length - 1 : 0) + 1),
  _data(new word_t[_raw_size]) {
  for (size_t i = 0; i < _raw_size; ++i) {
    _data[i] = 0;
  }
  size_t nb_skipped = 0;
  for (size_t i = 0; i < _length; ++i) {
    nb_skipped += !setNoCheck(raw_sequence[i], i - nb_skipped);
  }
  assert(nb_skipped <= _length);
  _length -= nb_skipped;
}

EncodedSequence::EncodedSequence(const EncodedSequence &es):
  _length(es._length),
  _raw_size(_getByte(_length ? _length - 1 : 0) + 1),
  _data(new word_t[_raw_size]) {
  assert(_raw_size <= es._raw_size);
  for (size_t i = 0; i < _raw_size; ++i) {
    _data[i] = es._data[i];
  }
}

EncodedSequence::~EncodedSequence() {
  delete [] _data;
}

EncodedSequence &EncodedSequence::operator=(const EncodedSequence &es) {
  if (this != &es) {
    resize(es._length);
    assert(_length == es._length);
    assert(_length <= es._raw_size);
    size_t n = _getByte(_length ? _length - 1 : 0) + 1;
    for (size_t i = 0; i <= n; ++i) {
      _data[i] = es._data[i];
    }
  }
  return *this;
}

char EncodedSequence::at(size_t pos) const {
  if (pos >= _length) {
    stringstream msg;
    msg << "Error in method " << __FUNCTION__ << ": "
        << "The given position (" << pos << ")"
        << " is out of bound (encoded sequence has length " << _length << ")";
    throw msg.str();
  }
  return operator[](pos);
}

char EncodedSequence::operator[](size_t pos) const {
  return _nucl2char(_data[_getByte(pos)], pos);
}

bool EncodedSequence::setNoCheck(char nucl, size_t pos) {
  EncodedSequence::word_t w = _char2nucl(nucl);
  if (w == word_t(-1)) return false;
  // Get the byte to update
  word_t &byte = _data[_getByte(pos)];
  // Clear the two destination bits
  size_t p = _getByteShift(pos);
  word_t mask = ~(3 << p);
  byte &= mask;
  // Set the new value for these two bits
  byte |= (w << p);
  return true;
}

bool EncodedSequence::set(char nucl, size_t pos) {
  if (pos >= _length) {
    stringstream msg;
    msg << "Error in method " << __FUNCTION__ << ": "
        << "The given position (" << pos << ")"
        << " is out of bound (encoded sequence has length " << _length << ")";
    throw msg.str();
  }
  return setNoCheck(nucl, pos);
}

void EncodedSequence::reserve(size_t n) {
  if (n > capacity()) {
    size_t new_raw_size = _getByte(n - 1) + 1;
    word_t *new_data = new word_t[new_raw_size];
    for (size_t i = 0; i < _raw_size; ++i) {
      new_data[i] = _data[i];
    }
    for (size_t i = _raw_size; i < new_raw_size; ++i) {
      new_data[i] = 0;
    }
    _raw_size = new_raw_size;
    delete [] _data;
    _data = new_data;
  }
}

void EncodedSequence::resize(size_t n, char nucl) {
  if (n == 0) {
    clear();
  } else {
    if (n >= _length) {
      reserve(n);
      size_t i = _length;
      while (i < n) {
        if (setNoCheck(nucl, i)) {
          ++i;
        } else {
          --n;
        }
      }
    } else {
      // We need to clear the bits between:
      // - The position of the last byte in use after resizing
      size_t start = _getByte(n - 1);
      // - The position of the last byte in use before resizing
      size_t end = _getByte(_length - 1);
      // Now, let us clear the unused bits of the last used byte.
      word_t mask = word_t(-1) << _getByteShift(n - 1);
      _data[start] &= mask;
      // Finally, let us clear the remaing bytes.
      for (size_t i = start + 1; i < end; ++i) {
        _data[i] = 0;
      }
    }
    _length = n;
  }
}

void EncodedSequence::shrink_to_fit() {
  size_t new_raw_size = _length ? _getByte(_length - 1) + 1 : 1;
  if (_raw_size != new_raw_size) {
    assert(new_raw_size < _raw_size);
    word_t *new_data = new word_t[new_raw_size];
    for (size_t i = 0; i < new_raw_size; ++i) {
      new_data[i] = _data[i];
    }
    _raw_size = new_raw_size;
    delete [] _data;
    _data = new_data;
  }
  assert(_length <= capacity());
  assert((!empty() && (capacity() - _length <= 3)) || (empty() && (capacity() == 4)));
}

void EncodedSequence::clear() {
  size_t n = _length ? _getByte(_length - 1) : 0;
  for (size_t i = 0; i <= n; ++i) {
    _data[i] = 0;
  }
  _length = 0;
}

void EncodedSequence::push_back(char nucl) {
  if (_length == capacity()) {
    assert(capacity());
    reserve(2 * capacity());
  }
  assert(_length < capacity());
  _length += setNoCheck(nucl, _length);
}

char EncodedSequence::pop_back() {
  char nucl = '\0';
  if (!empty()) {
    nucl = operator[](--_length);
    setNoCheck('A', _length); // This will clear the two bits (since 'A' is 0)
  }
  return nucl;
}

EncodedSequence &EncodedSequence::append(const char *s) {
  size_t nb = strlen(s);
  if (nb) {
    reserve(_length + nb);

    size_t nb_skipped = 0;
    for (size_t i = 0; i < nb; ++i) {
      nb_skipped += !setNoCheck(s[i], _length + i - nb_skipped);
    }
    assert(nb_skipped <= nb);
    _length += nb - nb_skipped;
  }
  return *this;
}

EncodedSequence &EncodedSequence::append(const EncodedSequence &es) {
  if (!es.empty()) {
    reserve(_length + es._length);
    size_t n1 = _length ? _getByte(_length - 1) : 0;
    size_t n2 = es._length ? _getByte(es._length - 1) : 0;
    if (_length & 3) {
      // since the last symbol of this encoded sequence is not at the
      // end of the last used byte, we need to perform some shifting
      // operations to copy the content of the given encoded sequence
      // raw data.
      assert(_length > 0);
      size_t left_shift = _getByteShift(_length - 1);
      assert((left_shift == 2) || (left_shift == 4) || (left_shift == 6));
      size_t right_shift = 8 - left_shift;
      assert((right_shift == 2) || (right_shift == 4) || (right_shift == 6));
      for (size_t i = 0; i < n2; ++i) {
        assert(n1 + i + 1 < _raw_size);
        _data[n1 + i] |= es._data[i] >> right_shift;
        _data[n1 + i + 1] |= es._data[i] << left_shift;
      }
    } else {
      // since the last symbol of this encoded sequence is at the end of
      // the last used byte, we only need to copy the content of the
      // given encoded sequence raw data with no shift.
      n1 += !empty();
      for (size_t i = 0; i < n2; ++i) {
        assert(n1 + i < _raw_size);
        _data[n1 + i] = es._data[i];
      }
    }
    _length += es._length;
  }
  return *this;
}


EncodedSequence EncodedSequence::operator+(const char nucl) const {
  EncodedSequence res(*this);
  res += nucl;
  return res;
}

EncodedSequence EncodedSequence::operator+(const char *s) const {
  EncodedSequence res(*this);
  res += s;
  return res;
}

EncodedSequence EncodedSequence::operator+(const string &s) const {
  EncodedSequence res(*this);
  res += s;
  return res;
}

EncodedSequence EncodedSequence::operator+(const EncodedSequence &es) const {
  EncodedSequence res(*this);
  res += es;
  return res;
}

int EncodedSequence::compare(const char *s, size_t count) const {
  if (!s) return empty() ? 0 : 1;
  assert(s != NULL);
  int res = 0;
  size_t i = 0;
  while (!res && (i < count) && (i < _length) && (s[i] != '\0')) {
    const char C1 = operator[](i);
    const char C2 = _nucl2char(_char2nucl(*s), 3); // This simple trick handles unknown symbols.
    ++i;
    if (C1 < C2) {
      res = -i;
    } else {
      if (C1 > C2) {
        res = i;
      }
    }
  }
  if (!res && (i < count)) {
    if (i < _length) {
      assert(s[i] == '\0');
      res = -(i + 1);
    } else {
      assert(i == _length);
      assert(s[i] != '\0');
      res = i + 1;
    }
  }
  return res;
}


int EncodedSequence::compare(const EncodedSequence &es, size_t count) const {
  int res = 0;
  size_t i = 0, p = 0;
  while (!res && (i < count) && (i < _length) && (i < es._length)) {
    if (_data[p] < es._data[p]) {
      res = -1;
    } else {
      if (_data[p] > es._data[p]) {
        res = 1;
      } else {
        i += 4;
        ++p;
      }
    }
  }
  if (res) {
    // need to check the last byte to determine where the difference occurs.
    while (operator[](i) == es[i]) {
      ++i;
    }
    res *= i + 1;
  } else {
    if (i < count) {
      if (i < _length) {
        assert(i >= es._length);
        res = es._length + 1;
      } else {
        if (i < es._length) {
          res = -(_length + 1);
        }
      }
    }
  }
  return res;
}

EncodedSequence EncodedSequence::substr(size_t pos, size_t count) const {
  EncodedSequence res;
  if (pos >= _length) {
    stringstream msg;
    msg << "Error in method " << __FUNCTION__ << ": "
        << "The given position (" << pos << ")"
        << " is out of bound (encoded sequence has length " << _length << ")";
    throw msg.str();
  }
  if (!count) return res;
  size_t n = _length - pos;
  if (n > count) {
    n = count;
  }
  assert(n > 0);
  res.reserve(n);
  size_t start = _getByte(pos);
  size_t end = _getByte(pos + n - 1);
  assert(start < _raw_size);
  assert(end < _raw_size);
  assert(start < end);
  if (pos & 3) {
    // since the starting position of this encoded sequence is not at
    // the beginning of the first byte to copy, we need to perform
    // some shifting operations to copy the content of this encoded
    // sequence raw data.
    size_t right_shift = _getByteShift(pos);
    assert((right_shift == 2) || (right_shift == 4) || (right_shift == 6));
    size_t left_shift = 8 - right_shift;
    assert((left_shift == 2) || (left_shift == 4) || (left_shift == 6));
    for (size_t i = start; i < end; ++i) {
      assert(i + 1 < _raw_size);
      assert(i - start < res._raw_size);
      res._data[i - start] |= _data[i] << left_shift;
      res._data[i - start] |= _data[i + 1] >> right_shift;
    }
  } else {
    // since the starting position of this encoded sequence is at the
    // beginning of the first byte to copy, we only need to copy the
    // content of this encoded sequence raw data with no shift.
    for (size_t i = start; i <= end; ++i) {
      res._data[i - start] = _data[i];
    }
  }
  res._length = n;
  return res;
}

string EncodedSequence::toString() const {
  string res;
  res.reserve(_length);
  for (size_t i = 0; i < _length; ++i) {
    res.push_back(operator[](i));
  }
  return res;
}

void EncodedSequence::print(ostream &os) const {
  for (size_t i = 0; i < _length; ++i) {
    os << operator[](i);
  }
}
