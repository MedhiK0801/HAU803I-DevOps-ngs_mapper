/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*****************************************************************************/

#include "hash_index.h"

using namespace std;

HashIndex::HashIndex(const string &ref, size_t k):
  _ref(ref), _k(k), _table()
{
  if (ref.size() < k) {
    // Texte trop court pour indexer quoi que ce soit.
    return;
  }
  size_t nb_kmers = ref.size() - k + 1;
  for (size_t i = 0; i < nb_kmers; ++i) {
    // substr alloue, c'est plus simple pour rester sur std::map<string,...>
    // qui n'accepte pas de string_view en -ansi. L'impact performance
    // est discuté dans le rapport §6.
    string kmer = ref.substr(i, k);
    _table[kmer].push_back(i);
  }
}

void HashIndex::print(ostream &os) const {
  os << "HashIndex (k=" << _k << ", text_length=" << _ref.size()
     << ", distinct_kmers=" << _table.size() << "):" << endl;
  // On affiche en ordre lexicographique (c'est l'ordre naturel de std::map).
  for (map<string, vector<size_t> >::const_iterator it = _table.begin();
       it != _table.end(); ++it) {
    os << "  '" << it->first << "' -> [";
    for (size_t i = 0; i < it->second.size(); ++i) {
      if (i > 0) os << ", ";
      os << it->second[i];
    }
    os << "]" << endl;
  }
}

void HashIndex::printSuffix(size_t pos, ostream &os) const {
  if (pos + _k <= _ref.size()) {
    os << _ref.substr(pos, _k);
  }
}

bool HashIndex::contains(const string &query) const {
  if (query.size() != _k) return false;
  return _table.find(query) != _table.end();
}

size_t HashIndex::nbOccurrences(const string &query) const {
  if (query.size() != _k) return 0;
  map<string, vector<size_t> >::const_iterator it = _table.find(query);
  if (it == _table.end()) return 0;
  return it->second.size();
}

vector<size_t> HashIndex::occurrences(const string &query) const {
  if (query.size() != _k) return vector<size_t>();
  map<string, vector<size_t> >::const_iterator it = _table.find(query);
  if (it == _table.end()) return vector<size_t>();
  return it->second;
}
