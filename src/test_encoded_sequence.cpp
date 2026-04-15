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

#include <iostream>
#include <string>
#ifdef NDEBUG
#  undef NDEBUG
#endif
#include <cassert>

using namespace std;

string UnknownSymbolsBehavior2string(EncodedSequence::UnknownSymbolsBehavior usb) {
  string res = "???";
  switch (usb) {
  case EncodedSequence::SILENTLY_CONTINUE:
    res = "SILENTLY_CONTINUE";
    break;
  case EncodedSequence::WARN_AND_CONTINUE:
    res = "WARN_AND_CONTINUE";
    break;
  case EncodedSequence::THROW_EXCEPTION:
    res = "THROW_EXCEPTION";
    break;
  case EncodedSequence::WARN_AND_THROW_EXCEPTION:
      res = "WARN_AND_THROW_EXCEPTION";
    break;
  }
  return res;
}

string UnknownSymbolsHandling2string(EncodedSequence::UnknownSymbolsHandling ush) {
  string res = "???";
  switch (ush) {
  case EncodedSequence::SKIP_UNKNOWN_SYMBOLS:
    res = "SKIP_UNKNOWN_SYMBOLS";
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_A:
    res = "REPLACE_UNKNOWN_SYMBOLS_BY_A";
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_C:
    res = "REPLACE_UNKNOWN_SYMBOLS_BY_C";
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_G:
    res = "REPLACE_UNKNOWN_SYMBOLS_BY_G";
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_T: //= EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_U:
    res = "REPLACE_UNKNOWN_SYMBOLS_BY_T/U";
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM:
    res = "REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM";
    break;
  }
  return res;
}

EncodedSequence::UnknownSymbolsBehavior next(EncodedSequence::UnknownSymbolsBehavior usb) {
  EncodedSequence::UnknownSymbolsBehavior res;
  switch (usb) {
  case EncodedSequence::SILENTLY_CONTINUE:
    res = EncodedSequence::WARN_AND_CONTINUE;
    break;
  case EncodedSequence::WARN_AND_CONTINUE:
    res = EncodedSequence::THROW_EXCEPTION;
    break;
  case EncodedSequence::THROW_EXCEPTION:
    res = EncodedSequence::WARN_AND_THROW_EXCEPTION;
    break;
  case EncodedSequence::WARN_AND_THROW_EXCEPTION:
    res = EncodedSequence::SILENTLY_CONTINUE;
    break;
  }
  return res;
}

EncodedSequence::UnknownSymbolsHandling next(EncodedSequence::UnknownSymbolsHandling ush) {
  EncodedSequence::UnknownSymbolsHandling res;
  switch (ush) {
  case EncodedSequence::SKIP_UNKNOWN_SYMBOLS:
    res = EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_A;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_A:
    res = EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_C;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_C:
    res = EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_G;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_G:
    res = EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_T;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_T: //= EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_U:
    res = EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM:
    res = EncodedSequence::SKIP_UNKNOWN_SYMBOLS;
    break;
  }
  return res;
}

enum ComparisonResult {
  LESS_THAN,
  LESS_OR_EQUAL,
  GREATER_THAN,
  GREATER_OR_EQUAL,
  EQUAL,
  DIFFERENT,
  UNKNOWN
};

void testComparison(const EncodedSequence &es, const string &n, const string &s, ComparisonResult expected_result) {
  cout << "Comparison of " << n << " with '" << s << "':" << endl
       << "- " << n << ".compare(s) => " << es.compare(s) << endl
       << "- " << n << " < s => " << (es < s) << endl
       << "- " << n << " <= s => " << (es <= s) << endl
       << "- " << n << " > s => " << (es > s) << endl
       << "- " << n << " >= s => " << (es >= s) << endl
       << "- " << n << " == s => " << (es == s) << endl
       << "- " << n << " != s => " << (es != s) << endl;
  switch (expected_result) {
  case LESS_THAN:
    assert(es < s);
    assert(es <= s);
    assert(!(es > s));
    assert(!(es >= s));
    assert(!(es == s));
    assert(es != s);
    break;
  case LESS_OR_EQUAL:
    assert((es < s) || (es == s));
    assert(es <= s);
    assert(!(es > s));
    break;
  case GREATER_THAN:
    assert(es > s);
    assert(es >= s);
    assert(!(es < s));
    assert(!(es <= s));
    assert(!(es == s));
    assert(es != s);
    break;
  case GREATER_OR_EQUAL:
    assert((es > s) || (es == s));
    assert(es >= s);
    assert(!(es < s));
    break;
  case EQUAL:
    assert(!(es < s));
    assert(!(es > s));
    assert(es == s);
    assert(!(es != s));
    break;
  case DIFFERENT:
    assert((es < s) || (es > s));
    assert(!(es == s));
    assert(es != s);
    break;
  case UNKNOWN:
    break;
  }
}


void testComparison(const EncodedSequence &es1, const string &n1, const EncodedSequence &es2, const string &n2, ComparisonResult expected_result) {
  cout << "Comparison of " << n1 << " and " << n2 << ":" << endl
       << "- " << n1 << ".compare(" << n2 << ") => " << es1.compare(es2) << endl
       << "- " << n2 << ".compare(" << n1 << ") => " << es2.compare(es1) << endl
       << "- " << n1 << " < " << n2 << " => " << (es1 < es2) << endl
       << "- " << n1 << " <= " << n2 << " => " << (es1 <= es2) << endl
       << "- " << n1 << " > " << n2 << " => " << (es1 > es2) << endl
       << "- " << n1 << " >= " << n2 << " => " << (es1 >= es2) << endl
       << "- " << n1 << " == " << n2 << " => " << (es1 == es2) << endl
       << "- " << n1 << " != " << n2 << " => " << (es1 != es2) << endl;
  switch (expected_result) {
  case LESS_THAN:
    assert(es1 < es2);
    assert(es1 <= es2);
    assert(!(es1 > es2));
    assert(!(es1 >= es2));
    assert(!(es1 == es2));
    assert(es1 != es2);
    break;
  case LESS_OR_EQUAL:
    assert((es1 < es2) || (es1 == es2));
    assert(es1 <= es2);
    assert(!(es1 > es2));
    break;
  case GREATER_THAN:
    assert(es1 > es2);
    assert(es1 >= es2);
    assert(!(es1 < es2));
    assert(!(es1 <= es2));
    assert(!(es1 == es2));
    assert(es1 != es2);
    break;
  case GREATER_OR_EQUAL:
    assert((es1 > es2) || (es1 == es2));
    assert(es1 >= es2);
    assert(!(es1 < es2));
    break;
  case EQUAL:
    assert(!(es1 < es2));
    assert(!(es1 > es2));
    assert(es1 == es2);
    assert(!(es1 != es2));
    break;
  case DIFFERENT:
    assert((es1 < es2) || (es1 > es2));
    assert(!(es1 == es2));
    assert(es1 != es2);
    break;
  case UNKNOWN:
    break;
  }
}

void showEncodedSequence(const EncodedSequence &es, const string &name) {
  cout << "Encoded Sequence " << name << ":" << endl
       << "- is empty: " << es.empty() << endl
       << "- length: " << es.length() << endl
       << "- size: " << es.size() << endl
       << "- capacity: " << es.capacity() << endl
       << "- content: '" << es << "'" << endl;
  assert(es.length() == es.size());
  assert(es.length() ^ es.empty());
  assert(es.length() <= es.capacity());
}

void testConstructors() {
  cout << "*** Running " << __FUNCTION__ << " ***" << endl;
  cout << "Settings about unknown symbols:" << endl
       << " - Behavior: " << UnknownSymbolsBehavior2string(EncodedSequence::unknown_symbols_behavior) << endl
       << " - Handling: " << UnknownSymbolsHandling2string(EncodedSequence::unknown_symbols_handling) << endl;
  cout << "Testing the default constructor (empty C string)" << endl;
  const EncodedSequence es1;
  showEncodedSequence(es1, "es1");
  const char *cs = "This is a C string to be encoded";
  cout << "Testing the constructor with the following C string '" << cs << "'" << endl;
  const EncodedSequence es2 = cs;
  showEncodedSequence(es2, "es2");
  const string s = "This is a C++ string to be encoded";;
  cout << "Testing the constructor with the following C++ string '" << s << "'" << endl;
  const EncodedSequence es3 = s;
  showEncodedSequence(es3, "es3");
  assert(es1.empty());
  assert(!es2.empty());
  assert(!es3.empty());
  testComparison(es1, "es1", es2, "es2", LESS_THAN);
  testComparison(es1, "es1", es3, "es3", LESS_THAN);
  ComparisonResult r;
  switch (EncodedSequence::unknown_symbols_handling) {
  case EncodedSequence::SKIP_UNKNOWN_SYMBOLS:
    r = EQUAL;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_A:
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_C:
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_G:
    r = GREATER_THAN;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_T:
    r = LESS_THAN;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM:
    r = DIFFERENT;
    break;
  }
  testComparison(es2, "es2", es3, "es3", r);
  cout << string(80, '=') << endl;
}


void testAccesses() {
  cout << "*** Running " << __FUNCTION__ << " ***" << endl;
  cout << "UnknownSymbols:" << endl
       << " - Behavior: " << UnknownSymbolsBehavior2string(EncodedSequence::unknown_symbols_behavior) << endl
       << " - Handling: " << UnknownSymbolsHandling2string(EncodedSequence::unknown_symbols_handling) << endl;
  EncodedSequence::UnknownSymbolsBehavior usb = EncodedSequence::unknown_symbols_behavior;
  EncodedSequence::UnknownSymbolsHandling ush = EncodedSequence::unknown_symbols_handling;
  EncodedSequence::EncodedSequence::unknown_symbols_behavior = EncodedSequence::SILENTLY_CONTINUE;
  EncodedSequence::EncodedSequence::unknown_symbols_handling = EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM;
  EncodedSequence es1 = "ACGCATCGAGactagcagacatcgaccatcg";
  EncodedSequence::EncodedSequence::unknown_symbols_behavior = usb;
  EncodedSequence::EncodedSequence::unknown_symbols_handling = ush;
  showEncodedSequence(es1, "es1");
  cout << "Creation of empty encoded sequences es2 and es3" << endl;
  EncodedSequence es2, es3;
  showEncodedSequence(es2, "es2");
  showEncodedSequence(es3, "es3");
  cout << "Reserve enough room for copying es1 to es3" << endl;
  es3.reserve(es1.length());
  showEncodedSequence(es3, "es3");
  cout << "Copying es1 to es2 and es3 nucleotides by nucleotides" << endl;
  for (size_t i = 0; i < es1.size(); ++i) {
    cout << "- Copying nucleotide at position " << i << endl;
    es2.push_back(es1.at(i));
    es3 += es1[i];
  }
  showEncodedSequence(es1, "es1");
  showEncodedSequence(es2, "es2");
  showEncodedSequence(es2, "es3");
  cout << "Resizing es2 to its actual length + 10" << endl;
  es2.resize(es2.length()+10);
  showEncodedSequence(es2, "es2");
  if (es3.length() >= 5) {
    cout << "Resizing es3 to its actual length - 5" << endl;
    es3.resize(es3.length() - 5);
    showEncodedSequence(es3, "es3");
  }
  cout << "Clear sequence es1." << endl;
  es1.clear();
  showEncodedSequence(es1, "es1");
  cout << "Shrinking es1, es2 and es3 to fit the minimal memory footprint" << endl;
  es1.shrink_to_fit();
  showEncodedSequence(es1, "es1");
  es2.shrink_to_fit();
  showEncodedSequence(es2, "es2");
  es3.shrink_to_fit();
  showEncodedSequence(es3, "es3");
  cout << "Clearing es3 by successively popping the last nucleotide" << endl;
  while (!es3.empty()) {
    cout << "- Popped nucleotide '" << es3.pop_back() << "'" << endl;
  }
  cout << "Popping the last nucleotide of the empty es3 encoded sequence...";
  char c = es3.pop_back();
  cout << " => '" << c << "' (ASCII code: " << (int) c << ")" << endl;
  showEncodedSequence(es3, "es3");

  cout << "Appending es2 to es1" << endl;
  es1 += es2;
  cout << "Appending es2 as a std::string to es3" << endl;
  es3 += (string) es2;
  showEncodedSequence(es1, "es1");
  showEncodedSequence(es2, "es2");
  showEncodedSequence(es3, "es3");
  testComparison(es1, "es1", es2, "es2", EQUAL);
  testComparison(es1, "es1", es3, "es3", EQUAL);
  testComparison(es2, "es2", es3, "es3", EQUAL);
  cout << "Appending es2 as a C string to es1" << endl;
  es1 += es2.toString().c_str();
  testComparison(es1, "es1", es2, "es2", GREATER_THAN);
  testComparison(es1, "es1", es3, "es3", GREATER_THAN);
  testComparison(es2, "es2", es3, "es3", EQUAL);

  cout << "Setting first symbol of es1 to 'A', first symbol of es2 to 'C' and first symbol of es3 to 'G'" << endl;
  es1.set('A', 0);
  es2.set('C', 0);
  es3.set('g', 0);
  showEncodedSequence(es1, "es1");
  showEncodedSequence(es2, "es2");
  showEncodedSequence(es3, "es3");
  testComparison(es1, "es1", es2, "es2", LESS_THAN);
  testComparison(es1, "es1", es3, "es3", LESS_THAN);
  testComparison(es2, "es2", es3, "es3", LESS_THAN);

  const string cmpstr = "What can we do with so many strange characters?";
  es3 = cmpstr;
  ComparisonResult r1, r2, r3;
  switch (EncodedSequence::unknown_symbols_handling) {
  case EncodedSequence::SKIP_UNKNOWN_SYMBOLS:
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_G:
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_T:
    r1 = r2 = LESS_THAN;
    r3 = GREATER_THAN;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_A:
    r1 = r2 = r3 = GREATER_THAN;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_C:
    r1 = LESS_THAN;
    r2 = r3 = GREATER_THAN;
    break;
  case EncodedSequence::REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM:
    r1 = r2 = r3 = DIFFERENT;
    break;
  }
  cout << UnknownSymbolsHandling2string(EncodedSequence::unknown_symbols_handling) << "+" << UnknownSymbolsBehavior2string(EncodedSequence::unknown_symbols_behavior) << endl;
  testComparison(es1, "es1", cmpstr, r1);
  cout << UnknownSymbolsHandling2string(EncodedSequence::unknown_symbols_handling) << "+" << UnknownSymbolsBehavior2string(EncodedSequence::unknown_symbols_behavior) << endl;
  testComparison(es2, "es2", cmpstr, r2);
  cout << UnknownSymbolsHandling2string(EncodedSequence::unknown_symbols_handling) << "+" << UnknownSymbolsBehavior2string(EncodedSequence::unknown_symbols_behavior) << endl;
  testComparison(es3, "es3", cmpstr, r3);

  cout << "Setting second symbol of es1 to 'X'" << endl;
  es1.set('X', 1);
  showEncodedSequence(es1, "es1");

  cout << "Setting symbol at unbound position of es1 to 'X'" << endl;
  try {
    es1.set(EncodedSequence::npos, 1);
  } catch (const string &m) {
    cout << "The thrown exception with message '" << m << "' has been catched" << endl;
  }
  showEncodedSequence(es1, "es1");

  cout << "Setting es1 = es2 + es3" << endl;
  es1 = es2 + es3;
  showEncodedSequence(es1, "es1");
  cout << "Setting es1 = es2 + 'T'" << endl;
  es1 = es2 + 'T';
  showEncodedSequence(es1, "es1");
  cout << "Setting es1 = es2 + \"TCG\"" << endl;
  es1 = es2 + "TCG";
  showEncodedSequence(es1, "es1");
  cout << "Setting es1 = es2 + std::string(\"act\")" << endl;
  es1 = es2 + string("act");
  showEncodedSequence(es1, "es1");

  size_t factor_length = 5;
  for (size_t i = 0; i < es1.length(); ++i) {
    string factor = es1.substr(i, factor_length);
    cout << "- Suffix starting at position " << i << ": '" << es1.substr(i) << "'" << endl
         << " Factor of length 5 starting at position " << i << ": '" << factor << "'" << endl;
    size_t expected_length = factor_length;
    if (i + factor_length >= es1.length()) {
      expected_length = es1.length() - i;
    }
    assert(factor.length() == expected_length);
  }
  cout << string(80, '=') << endl;
}

void testcopy() {
  EncodedSequence e1 = "ACGATCGACTACGATCAG";
  EncodedSequence e2 = e1;

  e2.setNoCheck('T', 0);
  showEncodedSequence(e1, "e1");
  showEncodedSequence(e2, "e2");
  e1.reserve(100);
  showEncodedSequence(e1, "e1");
  showEncodedSequence(e2, "e2");

}

int main() {

  EncodedSequence::unknown_symbols_behavior = EncodedSequence::SILENTLY_CONTINUE;
  EncodedSequence::unknown_symbols_handling = EncodedSequence::SKIP_UNKNOWN_SYMBOLS;

  testcopy();

  do {
    do {
      try {
        testConstructors();
      } catch (const string &m) {
        cout << "The following exception has been thrown: " << m << endl;
      }
      // try {
      //   testAccesses();
      // } catch (const string &m) {
      //   cout << "The following exception has been thrown: " << m << endl;
      // }
      EncodedSequence::unknown_symbols_handling = next(EncodedSequence::unknown_symbols_handling);
    } while (EncodedSequence::unknown_symbols_handling != EncodedSequence::SKIP_UNKNOWN_SYMBOLS);
    EncodedSequence::unknown_symbols_behavior = next(EncodedSequence::unknown_symbols_behavior);
  } while (EncodedSequence::unknown_symbols_behavior != EncodedSequence::SILENTLY_CONTINUE);

  cout << "That's All, Folks!!!" << endl;
  return 0;

}
