#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 4 ]; then
  echo "Usage: $0 <ngs_mapper> <reference.fasta> <reads_dir> <outdir> [k1 k2 ...]" >&2
  exit 1
fi

NGS_MAPPER="$1"
REFERENCE="$2"
READS_DIR="$3"
OUTDIR="$4"
shift 4

if [ "$#" -gt 0 ]; then
  K_VALUES=("$@")
else
  K_VALUES=(21 17 15 13 11 10)
fi

WITH_BOWTIE2="${WITH_BOWTIE2:-0}"
WITH_BWA="${WITH_BWA:-0}"
THREADS="${THREADS:-1}"
RUNS_STR="${RUNS:-run1.fastq run2.fastq run3.fastq run4.fastq run5.fastq run6.fastq run7.fastq}"
# shellcheck disable=SC2206
RUNS=( ${RUNS_STR} )

mkdir -p "$OUTDIR/mapping" "$OUTDIR/bench" "$OUTDIR/logs" "$OUTDIR/aligners"

SUMMARY="$OUTDIR/summary.tsv"
printf 'method\trun\tk\treads_read\trejected_N\tmapped\tunique_exact\tvariation\tpartial\tunmapped\tbench_total_s\tbench_total_rss_kb\n' > "$SUMMARY"

require_file() {
  local f="$1"
  if [ ! -f "$f" ]; then
    echo "Missing file: $f" >&2
    exit 1
  fi
}

extract_stat_from_log() {
  local logfile="$1"
  local label="$2"
  local value
  # -i pour ignorer la casse : ngs_mapper écrit son résumé en
  # minuscules ("reads read", "mapped", ...) alors qu'on passe
  # historiquement des labels capitalisés. -i rend le matching robuste.
  value=$(grep -iE "$label" "$logfile" | tail -n 1 | sed -E 's/.*: *([0-9]+).*/\1/' || true)
  if [ -z "$value" ]; then
    value="NA"
  fi
  printf '%s' "$value"
}

extract_bench_value() {
  local benchfile="$1"
  local phase="$2"
  local column="$3"
  local line value
  line=$(grep -E "^${phase}[[:space:]]" "$benchfile" | tail -n 1 || true)
  if [ -z "$line" ]; then
    printf 'NA'
    return
  fi
  if [ "$column" = "time" ]; then
    value=$(printf '%s\n' "$line" | tr '\t' ' ' | cut -d' ' -f2)
  else
    value=$(printf '%s\n' "$line" | tr '\t' ' ' | cut -d' ' -f3)
  fi
  if [ -z "$value" ]; then
    value="NA"
  fi
  printf '%s' "$value"
}

count_mapped_in_sam() {
  local samfile="$1"
  grep -v '^@' "$samfile" | cut -f2 | while read -r flag; do
    if [ $(( (flag / 4) % 2 )) -eq 0 ]; then
      echo 1
    fi
  done | wc -l | tr -d ' '
}

count_total_alignments_in_sam() {
  local samfile="$1"
  grep -vc '^@' "$samfile"
}

# Parse le fichier produit par `/usr/bin/time -v -o <file>` et renvoie
# la valeur pour le champ demandé. Les champs disponibles sont :
#   - wall    : temps wall-clock en secondes (converti depuis hh:mm:ss ou mm:ss.ss)
#   - user    : temps CPU user en secondes
#   - system  : temps CPU system en secondes
#   - rss_kb  : pic de Maximum resident set size en kB
# Renvoie "NA" si le champ est introuvable.
extract_time_value() {
  local timefile="$1"
  local field="$2"
  if [ ! -f "$timefile" ]; then printf 'NA'; return; fi
  local line value
  case "$field" in
    wall)
      line=$(grep -E "Elapsed \(wall clock\) time" "$timefile" | tail -n 1 || true)
      if [ -z "$line" ]; then printf 'NA'; return; fi
      # Format : "0:43.22" (m:ss.cc) ou "1:02:03" (h:mm:ss)
      # On extrait le dernier mot de la ligne (après le dernier espace).
      # awk ne peut pas produire de regex gourmand ici, mais la valeur
      # est toujours le dernier champ non-vide après les deux-points du
      # libellé. On utilise awk pour récupérer $NF.
      local raw
      raw=$(printf '%s\n' "$line" | awk '{print $NF}')
      # Convertit en secondes (forcer la base 10 avec +0)
      printf '%s' "$raw" | awk -F: '{
        if (NF == 3) { printf "%.2f\n", ($1+0)*3600 + ($2+0)*60 + ($3+0) }
        else if (NF == 2) { printf "%.2f\n", ($1+0)*60 + ($2+0) }
        else { printf "%.2f\n", $1+0 }
      }'
      return
      ;;
    user)
      line=$(grep -E "User time \(seconds\)" "$timefile" | tail -n 1 || true)
      ;;
    system)
      line=$(grep -E "System time \(seconds\)" "$timefile" | tail -n 1 || true)
      ;;
    rss_kb)
      line=$(grep -E "Maximum resident set size" "$timefile" | tail -n 1 || true)
      ;;
    *)
      printf 'NA'; return
      ;;
  esac
  if [ -z "$line" ]; then printf 'NA'; return; fi
  value=$(printf '%s' "$line" | sed -E 's/.*: *([0-9.]+).*/\1/')
  if [ -z "$value" ]; then value="NA"; fi
  printf '%s' "$value"
}

for runfile in "${RUNS[@]}"; do
  require_file "$READS_DIR/$runfile"
  runname="${runfile%.fastq}"

  for method in sa hash; do
    for k in "${K_VALUES[@]}"; do
      echo "[custom] method=${method} run=${runname} k=${k}"

      map_out="$OUTDIR/mapping/${method}_${runname}_k${k}.tsv"
      bench_out="$OUTDIR/bench/${method}_${runname}_k${k}.tsv"
      log_out="$OUTDIR/logs/${method}_${runname}_k${k}.log"

      extra_args=()
      if [ "$method" = "hash" ]; then
        extra_args+=(--hash-index)
      fi

      "$NGS_MAPPER" \
        "${extra_args[@]}" \
        --benchmark \
        --benchmark-file "$bench_out" \
        -k "$k" \
        -O "$map_out" \
        -f "$REFERENCE" \
        "$READS_DIR/$runfile" \
        > /dev/null 2> "$log_out"

      reads_read=$(extract_stat_from_log "$log_out" '^[[:space:]]*reads read')
      rejected_N=$(extract_stat_from_log "$log_out" '^[[:space:]]*rejected \(N\)')
      mapped=$(extract_stat_from_log "$log_out" '^[[:space:]]*mapped[[:space:]]*:')
      unique_exact=$(extract_stat_from_log "$log_out" '^[[:space:]]*unique exact')
      variation=$(extract_stat_from_log "$log_out" '^[[:space:]]*variation')
      partial=$(extract_stat_from_log "$log_out" '^[[:space:]]*partial')
      unmapped=$(extract_stat_from_log "$log_out" '^[[:space:]]*unmapped')
      bench_total_s=$(extract_bench_value "$bench_out" 'TOTAL' 'time')
      bench_total_rss_kb=$(extract_bench_value "$bench_out" 'TOTAL' 'rss')

      printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
        "$method" "$runname" "$k" "$reads_read" "$rejected_N" "$mapped" \
        "$unique_exact" "$variation" "$partial" "$unmapped" \
        "$bench_total_s" "$bench_total_rss_kb" >> "$SUMMARY"
    done
  done
done

ALIGN_SUMMARY="$OUTDIR/aligners/summary.tsv"
printf 'tool\trun\tthreads\ttotal_alignments\tmapped_alignments\twall_seconds\tuser_seconds\tsystem_seconds\tmax_rss_kb\n' > "$ALIGN_SUMMARY"

if [ "$WITH_BOWTIE2" = "1" ]; then
  echo "[bowtie2] building index"
  bowtie2-build "$REFERENCE" "$OUTDIR/aligners/bowtie2_index" > "$OUTDIR/aligners/bowtie2_build.log" 2>&1

  for runfile in "${RUNS[@]}"; do
    runname="${runfile%.fastq}"
    samfile="$OUTDIR/aligners/${runname}_bowtie2.sam"
    logfile="$OUTDIR/aligners/${runname}_bowtie2.log"
    timefile="$OUTDIR/aligners/${runname}_bowtie2.time"

    echo "[bowtie2] run=${runname}"
    /usr/bin/time -v -o "$timefile" \
      bowtie2 -x "$OUTDIR/aligners/bowtie2_index" -U "$READS_DIR/$runfile" -p "$THREADS" -S "$samfile" > /dev/null 2> "$logfile"

    total=$(count_total_alignments_in_sam "$samfile")
    mapped=$(count_mapped_in_sam "$samfile")
    wall=$(extract_time_value "$timefile" 'wall')
    user=$(extract_time_value "$timefile" 'user')
    sys=$(extract_time_value "$timefile" 'system')
    rss=$(extract_time_value "$timefile" 'rss_kb')
    printf 'bowtie2\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
      "$runname" "$THREADS" "$total" "$mapped" "$wall" "$user" "$sys" "$rss" >> "$ALIGN_SUMMARY"
  done
fi

if [ "$WITH_BWA" = "1" ]; then
  echo "[bwa] building index"
  cp "$REFERENCE" "$OUTDIR/aligners/reference_for_bwa.fasta"
  bwa index "$OUTDIR/aligners/reference_for_bwa.fasta" > "$OUTDIR/aligners/bwa_build.log" 2>&1

  for runfile in "${RUNS[@]}"; do
    runname="${runfile%.fastq}"
    samfile="$OUTDIR/aligners/${runname}_bwa.sam"
    logfile="$OUTDIR/aligners/${runname}_bwa.log"
    timefile="$OUTDIR/aligners/${runname}_bwa.time"

    echo "[bwa] run=${runname}"
    /usr/bin/time -v -o "$timefile" \
      bwa mem -t "$THREADS" "$OUTDIR/aligners/reference_for_bwa.fasta" "$READS_DIR/$runfile" > "$samfile" 2> "$logfile"

    total=$(count_total_alignments_in_sam "$samfile")
    mapped=$(count_mapped_in_sam "$samfile")
    wall=$(extract_time_value "$timefile" 'wall')
    user=$(extract_time_value "$timefile" 'user')
    sys=$(extract_time_value "$timefile" 'system')
    rss=$(extract_time_value "$timefile" 'rss_kb')
    printf 'bwa\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
      "$runname" "$THREADS" "$total" "$mapped" "$wall" "$user" "$sys" "$rss" >> "$ALIGN_SUMMARY"
  done
fi

echo "Done."
echo "Custom summary: $SUMMARY"
echo "Aligner summary: $ALIGN_SUMMARY"
