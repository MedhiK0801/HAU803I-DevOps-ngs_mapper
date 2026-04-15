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

#include "biological_sequence.h"
#include "file_reader.h"
#include "fasta_file_reader.h"
#include "fastq_file_reader.h"

using namespace std;

FileReader *initializeReader(const string &filename) {
  FileReader *reader = new FastaFileReader();
  reader->open(filename, BiologicalSequence::EXTENDED_DNA);
  if (reader->isValidFormat()) {
    cerr << "File '" << reader->filename() << "' is Fasta formatted" << endl;
  } else {
    delete reader;
    reader = new FastqFileReader();
    reader->open(filename, BiologicalSequence::EXTENDED_DNA);
    if (reader->isValidFormat()) {
      cerr << "File '" << reader->filename() << "' is Fastq formatted" << endl;
    } else {
      cerr << "File format not handled for '" << reader->filename() << "'" << endl;
      delete reader;
      reader = NULL;
    }
  }
  return reader;
}

size_t computeNbOfSequences(FileReader &reader) {
  cout << "Compute the number of sequences (warnings are "
       << (reader.warn ? "enabled" : "disabled")
       << ")" << endl;
  size_t nb = reader.computeTotalNumberOfSequences();
  cout << "Found " << nb << " sequences in file "
       << "'" << reader.filename() << "'" << endl;
  return nb;
}

void processSequences(FileReader &reader, size_t nb) {
  cout << "Parsing sequences (warnings are "
       << (reader.warn ? "enabled" : "disabled")
       << ")" << endl;

  for (size_t i = 1; i <= nb; ++i) {
    cout << "Processing sequence " << i << "/" << nb << "..." << endl;
    BiologicalSequence bs = reader.nextSequence();
    cout << "Sequence " << i << "/" << nb << ":" << endl
         << "- description: '" << bs.description() << "'" << endl
         << "- length: '" << bs.length() << "'" << endl
         << "- content: '" << bs.sequence() << "'" << endl;
    size_t p = 0;
    while (p < bs.length()) {
      // char c = bs.getSymbolAt(p);
      // char c = bs.operator[](p);
      char c = bs[p];
      double q = bs.getProbabilityOfIncorrectSymbolAt(p);
      if (q >= 0) {
        cout << "  - Probability of being an incorrect symbol '" << c << "'"
             << " at position " << (p + 1)
             << " is " << q << endl;
        if ((++p == 5) && (bs.length() > 10)) {
          cout << "  - ..." << endl
               << "  - ..." << endl;
          p = bs.length() - 5;
        }
      } else {
        p = bs.length();
      }
    }
    size_t k = 5;
    cout << "- " << k << "-mers: " << endl;
    for (size_t i = 0; i + k < bs.length() + 1; ++i) {
      cout << "  - '" << bs(i, i + k - 1) << "'" << endl;
    }
  }
}

int main(int argc, char **argv) {

  if (argc != 2) {
    cerr << "usage: " << argv[0] << " <file>" << endl;
    return 1;
  }

  FileReader *reader_ptr = initializeReader(argv[1]);
  if (!reader_ptr) {
    return 2;
  }

  reader_ptr->warn = false;
  size_t nb = computeNbOfSequences(*reader_ptr);

  reader_ptr->warn = true;
  processSequences(*reader_ptr, nb);

  delete reader_ptr;
  cout << "That's All, Folks!!!" << endl;
  return 0;
}

