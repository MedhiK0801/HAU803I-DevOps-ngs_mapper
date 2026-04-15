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

#ifndef __SETTINGS_H__
#define __SETTINGS_H__

#include "biological_sequence.h"

#include <iostream>
#include <string>
#include <vector>

/**
 * \brief The program settings.
 *
 * The settings implements the [not thread safe] singleton design
 * pattern.
 */
class Settings {

 public:
  /**
   * \brief The different available levels of verbosity.
   */
  enum VerbosityLevel {
    VERBOSITY_LEVEL_QUIET,   /**< Run silently */
    VERBOSITY_LEVEL_ERROR,   /**< Only show error messages */
    VERBOSITY_LEVEL_WARN,    /**< Display error and warning messages */
    VERBOSITY_LEVEL_INFO,    /**< Display error, warning and information messages */
    VERBOSITY_LEVEL_DEBUG,   /**< Display all messages including debug ones */
  };

 private:

  /**
   * \brief True if and only if the settings were initialized.
   */
  bool _initialized;

  // Remove the possibility to copy the (single!) Setting instance.
  Settings(const Settings &) = delete;

  // Remove the possibility to overwrite the (single!) Setting instance.
  Settings &operator=(const Settings &) = delete;

  /**
   * \brief Builds the single Settings instance with default values.
   */
  Settings();

 public:

    /**
   * \brief The verbosity level.
   */
  VerbosityLevel verbosity;

  /**
   * \brief The name of the file containing the reference sequences.
   */
  std::vector<std::string> reference_filenames;

  /**
   * \brief The name of the file containing the biological sequences
   * to map against the reference sequences.
   */
  std::vector<std::string> query_filenames;

  /**
   * \brief The size of the k-mer (i.e., the value \f$k\f$).
   */
  size_t kmer_length;

  /**
   * \brief The type of biological sequences.
   */
  BiologicalSequence::BiologicalType sequence_type;

  /**
   * \brief The name of the output file.
   */
  std::string output_filename;

  /**
   * \brief If set to false, the output_filename will not be
   * overwritten and the program will abort instead.
   */
  bool force_overwrite;

  /**
   * \brief Get the single (read-only) setting instance.
   *
   * If the settings are not initialized (using processOptions()) then
   * an exception is thrown with an explicit message.
   *
   * \return Returns a reference to the single Settings instance.
   */
  static const Settings &getInstance();

  /**
   * Initialize the settings according to the given command line
   * options.
   *
   * This method has no effect when the Settings are already
   * initialized (*i.e.*, if this method has already been invoked).
   *
   * \param argc The number of given command line arguments.
   *
   * \param argv The command line arguments (the first one is supposed
   * to be the program name).
   */
  static void init(int argc, char** argv);

  /**
   * \brief display the current settings.
   *
   * \param os The output stream where to displa y the current setting
   * instance.
   */
  void print(std::ostream &os = std::cout) const;

};

/**
 * Display the given setting on the given output stream.
 *
 * \see Setting::print()
 *
 * \param os The output stream where to display the given setting.
 *
 * \param s The setting to display.
 *
 * \return Returns the updated output stream.
 */
inline std::ostream &operator<<(std::ostream &os, const Settings &s) {
  s.print(os);
  return os;
}

#endif
/// Local Variables:
/// mode: c++
/// End:
