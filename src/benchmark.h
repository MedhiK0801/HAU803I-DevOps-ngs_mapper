#ifndef __BENCHMARK_H__
#define __BENCHMARK_H__

#include <iosfwd>
#include <string>
#include <vector>

struct BenchmarkPhase {
  std::string name;
  double wall_seconds;
  // Mémoire instantanée à la fin de la phase (VmRSS, lue depuis
  // /proc/self/status). Contrairement à ru_maxrss qui donne le pic
  // historique (jamais décroissant), VmRSS peut baisser entre deux
  // phases si des objets ont été libérés.
  long rss_end_kb;
  // Pic historique cumulé à la fin de la phase (VmHWM).
  long hwm_end_kb;
  // Delta de RSS observé pendant la phase (rss_end - rss_start).
  // Peut être négatif si la phase libère plus qu'elle n'alloue.
  long rss_delta_kb;
  BenchmarkPhase(const std::string &phase_name = std::string(),
                 double elapsed = 0.0,
                 long rss_end = 0,
                 long hwm_end = 0,
                 long delta = 0)
    : name(phase_name), wall_seconds(elapsed),
      rss_end_kb(rss_end), hwm_end_kb(hwm_end), rss_delta_kb(delta)
  {}
};

class BenchmarkRecorder {
 private:
  std::vector<BenchmarkPhase> _phases;
  double _total_start;
  double _phase_start;
  long _phase_start_rss;  // VmRSS au début de la phase courante
  bool _running;

  static double _now();
  // Lit /proc/self/status et retourne le champ demandé en kB
  // (ex. "VmRSS" pour la mémoire instantanée, "VmHWM" pour le pic
  // historique). Retourne 0 si la lecture échoue.
  static long _readProcStatus(const char *field);
  static long _currentRssKb();
  static long _currentHwmKb();

 public:
  BenchmarkRecorder();

  void start();
  void startPhase();
  void stopPhase(const std::string &name);

  const std::vector<BenchmarkPhase> &phases() const;
  double totalWallSeconds() const;
  // Pic historique de mémoire mesuré à la fin de la dernière phase.
  long peakHwmKb() const;

  void writeTSV(std::ostream &os) const;
  void printSummary(std::ostream &os) const;
};

#endif
