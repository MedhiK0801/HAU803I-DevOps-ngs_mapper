/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*****************************************************************************/

#include "read_cleaner.h"

using namespace std;

ReadCleaner::ReadCleaner(const ReadCleanerSettings &settings):
  _settings(settings)
{
}

bool ReadCleaner::_containsAnyN(const string &s) const {
  for (size_t i = 0; i < s.size(); ++i) {
    if ((s[i] == 'N') || (s[i] == 'n')) return true;
  }
  return false;
}

bool ReadCleaner::apply(BiologicalSequence &seq) const {
  string body = seq.sequence();

  // 1. Suppression adapter 5'
  if (!_settings.adapter_5p.empty()
      && body.size() >= _settings.adapter_5p.size()
      && body.compare(0, _settings.adapter_5p.size(),
                      _settings.adapter_5p) == 0) {
    body.erase(0, _settings.adapter_5p.size());
  }

  // 2. Suppression adapter 3'
  if (!_settings.adapter_3p.empty()
      && body.size() >= _settings.adapter_3p.size()) {
    size_t off = body.size() - _settings.adapter_3p.size();
    if (body.compare(off, _settings.adapter_3p.size(),
                     _settings.adapter_3p) == 0) {
      body.resize(off);
    }
  }

  // 3. Rejet si N (règle métier du projet)
  if (_containsAnyN(body)) return false;

  // 4. Filtre longueur minimale
  if (body.size() < _settings.min_length) return false;

  // Écriture finale. BiologicalSequence::sequence(...) remet à zéro la
  // qualité ; pour un read qui va au mapping c'est acceptable.
  seq.sequence(body);
  return true;
}
