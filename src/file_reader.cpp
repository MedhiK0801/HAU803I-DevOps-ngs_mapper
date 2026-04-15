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

#include "file_reader.h"

#include <iostream>
#include <limits>
#include <sstream>

using namespace std;

/// SOME HIDDEN STUFF ///

static string _biologicalType2String(BiologicalSequence::BiologicalType type) {
  string s = "INVALID BIOLOGICAL TYPE";
  switch (type) {
  case BiologicalSequence::UNKNOWN:
    s = "Unknown";
    break;
  case BiologicalSequence::STRICT_DNA:
    s = "DNA (ACGT only)";
    break;
  case BiologicalSequence::EXTENDED_DNA:
    s = "DNA";
    break;
  case BiologicalSequence::STRICT_RNA:
    s = "RNA (ACGU only)";
    break;
  case BiologicalSequence::EXTENDED_RNA:
    s = "RNA";
    break;
  case BiologicalSequence::AMINO_ACID:
    s = "Amino Acid";
    break;
  }
  return s;
}

static bool _isSpace(char c) {
  return ((c >= 0) && (c <= ' ')) || (c == '.') || (c == '-');
}

/// END OF HIDDEN STUFF ///

FileReader::State::State():
  _filename(),
  _line((size_t) -1),
  _column((size_t) -1),
  _pos((size_t) -1),
  _nb_sequences((size_t) -1),
  _type(BiologicalSequence::UNKNOWN)
{
}

void FileReader::_errorMessage(const string &msg, bool warn_only) const {
  ostringstream full_msg;
  full_msg << "[" << (warn_only ? "WARNING" : "ERROR") << "]"
           << ":" << filename()
           << "|" << _biologicalType2String(type())
           << ":" << line()
           << ":" << column()
           << ":\n  ";
  size_t n = msg.length();
  for (size_t i = 0; i < n; ++i) {
    full_msg << msg[i];
    if (msg[i] == '\n') {
      full_msg << "  ";
    }
  }
  if (msg[n - 1] != '\n') {
    full_msg << "\n";
  }
  if (warn) {
    cerr << full_msg.str() << flush;
  }
  if (!warn_only) {
    throw full_msg.str().c_str();
  }
}

char FileReader::_nextChar() {
  char c = 0;
  if (_ifs) {
    c = _ifs.peek();
    if (_ifs.eof()) {
      _ifs.clear();
      c = 0;
    }
  }
  return c;
}

char FileReader::_nextVisibleChar() {
  char c = 0;
  while (_ifs && !c) {
    c = _nextChar();
    if (_isSpace(c)) {
      _updateState(_ifs.get());
      c = 0;
    } else {
      if (_isStartOfComment()) {
        // skip chars until the end of line
        _ifs.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        _updateState('\n');
        c = 0;
      }
    }
  }
  if (c && _ifs.eof()) {
    _ifs.clear();
  }
  return c;
}

bool FileReader::_isEndOfSequenceBody() {
  bool res = false;
  if (_ifs) {
    res = _isStartOfSequence();
    if (_ifs.eof()) {
      res = true;
      _ifs.clear();
    }
  }
  return res;
}

size_t FileReader::_gotoStartOfNextSequence() {
  size_t cpt = 0;
  cpt = _gotoEndOfCurrentSequence();
  // Peeking the next character will set the eofbit if the end of file
  // is reached.
  _ifs.peek(); // DON'T USE _nextChar() here!
  return cpt;
}

size_t FileReader::_gotoEndOfCurrentSequence() {
  if (_isStartOfSequence()) return 0;
  size_t cpt = 0;
  BiologicalSequence bs;
  bs.type(type());
  while (_ifs && !_isEndOfSequenceBody()) {
    char c = _nextVisibleChar();
    if ((nbSequences() != (size_t) -1) && bs.isValidSymbol(c)) {
      ++cpt;
    } else {
      if (c) {
        ostringstream msg;
        msg << "Symbol '" << (char) c << "'"  << " ignored";
        _errorMessage(msg.str(), true);
      }
    }
    _updateState(_ifs.get());
  }
  if (_ifs.eof()) {
    _ifs.clear();
  }
  return cpt;
}

string FileReader::_analyzeSequenceDescription(bool store) {
  string d;
  if (_ifs) {
    if (store) {
      _ifs.get(); // consume the current character;
      getline(_ifs, d);
    } else {
      // skip chars until the end of line
      _ifs.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    _updateState('\n');
  }
  return d;
}

void FileReader::_parseSequenceBody(BiologicalSequence &bs) {
  // First, we need to compute the length of the sequence to build
  State backup_state = state();
  size_t length = _gotoEndOfCurrentSequence();
  restore(backup_state);
  // Now we do almost the same steps as _gotoEndOfCurrentSequence()
  // with the following differences:
  // - It uses the input BiologicalSequence instead of using a
  //   temporary fake one.
  // - No warning is emitted if some unknown symbol is encountered.
  // - No input stream verification occurs since it is assumed to
  //  provide at lease length symbols.
  string seq(length, '?');
  size_t i = 0;
  while (i < length) {
    char c = _nextVisibleChar();
    if ((nbSequences() != (size_t) -1) && bs.isValidSymbol(c)) {
      seq[i++] = c;
    }
    _updateState(_ifs.get());
  }
  bs.sequence(seq);
}

BiologicalSequence FileReader::_parseSequence() {
  BiologicalSequence bs;
  bs.type(type());
  // Get the sequence header description
  _parseSequenceDescription(bs);
  // Compute the biological sequence data
  _parseSequenceBody(bs);
  // Compute the biological sequence quality
  _parseSequenceQuality(bs);
  if (type() == BiologicalSequence::UNKNOWN) {
    bs.autoDetectBiologicalType();
    _state._type = bs.type();
  }
  return bs;
}

void FileReader::_updateState(char c) {
  if (c == '\n') {
    ++_state._line;
    _state._column = 0;
  } else {
    ++_state._column;
  }
  _state._pos = _ifs.tellg();
}

FileReader::FileReader(bool warn):
  _ifs(),
  _state(),
  warn(warn) {
}

void FileReader::open(const string &filename, BiologicalSequence::BiologicalType type) {
  _ifs.close();
  _ifs.open(filename.c_str());
  if (_ifs) {
    _state._filename = filename;
    _state._type = type;
    _state._line = _state._column = 0;
    _state._pos = _ifs.tellg();
    _state._nb_sequences = (size_t) -1;
  }
}

void FileReader::close() {
  _ifs.close();
  _state = State();
}

void FileReader::restore(const FileReader::State &s) {
  if (_state.filename() != s.filename()) {
    close();
    open(s.filename(), s.type());
  }
  _state = s;
  if (!_state.filename().empty()) {
    _ifs.clear();
    _ifs.seekg(_state._pos);
  }
}

size_t FileReader::computeTotalNumberOfSequences() {
  size_t nb = nbSequences();
  if (_ifs) {
    // Backup the current file state
    State backup = state();
    // Read the sequences until the end of file is reached
    while (_ifs) {
      _gotoStartOfNextSequence();
      if (_ifs) {
        _analyzeSequenceDescription(false);
        ++_state._nb_sequences;
      }
    }
    nb = nbSequences();
    // Restore file to its initial state
    restore(backup);
  }
  return nb;
}

BiologicalSequence FileReader::nextSequence() {
  BiologicalSequence bs;
  if (_ifs) {
    _gotoStartOfNextSequence();
    ++_state._nb_sequences;
    if (_ifs) {
      bs = _parseSequence();
    }
  }
  return bs;
}


bool FileReader::isValidFormat() {
  if (!_ifs) return false;
  State s = state();
  open(filename()); // close+open the file => reset the reading
                    // position to the beginning of the file
  _nextVisibleChar(); // This skip blanks and comments.
  bool res = _isStartOfSequence();
  restore(s); // Restore the file to its previous state
  return res;
}
