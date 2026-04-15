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

#ifndef __FASTA_FILE_READER_H__
#define __FASTA_FILE_READER_H__

#include <string>

#include "file_reader.h"

/**
 * \brief A FastaFileReader is a FileReader that can read Fasta
 * formatted files.
 *
 * In Fasta format, each sequence block has a header line then a
 * sequence body. The header is identified by either the '>' or the
 * ';' character on the first column of the first line of the block,
 * until then end of this line. The sequence body is followed by the
 * IUPAC biological sequence.
 *
 * Any characters following a ';' which is not on the first column of
 * some line denotes the start of some comment that run though the end
 * of line.
 *
 * Any invisible character (included space) is discarded, and any ASCII
 * character which is not in the IUPAC coding standard is simply
 * ignored.
 */
class FastaFileReader: public FileReader {

private:

  /**
   * \copydoc FileReader::_isStartOfComment()
   * In Fasta files, a comment starts from the character ';' not in
   * first column until the end of the line.
   */
  virtual bool _isStartOfComment();

  /**
   * \copydoc FileReader::_isStartOfSequence()
   * In Fasta files, a start of sequence is denoted by a '>' or a ';'
   * character located at the beginning of a new line.
   */
  virtual bool _isStartOfSequence();

public:

  /**
   * \brief Builds a FastaFileReader with warning enabled (default) or
   * disabled.
   *
   * \param warn When true, warnings will be printed on standard error
   * channel when some problem occurs while parsing the file.
   */
  FastaFileReader(bool warn = true);

};

#endif
/// Local Variables:
/// mode: c++
/// End:
