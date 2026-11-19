#ifndef MESSIAH_PLAY_FRAME_STATS_H
#define MESSIAH_PLAY_FRAME_STATS_H
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#ifdef __linux__
#include <sys/resource.h>
#endif

typedef struct {
  double ms[300];
  size_t count;
} PlayFrameStats;

static inline int play_frame_compare(const void *a,const void *b) {
  double x=*(const double *)a,y=*(const double *)b;
  return (x>y)-(x<y);
}

/* Sample wall time before the gameplay accumulator clamps dt. Includes
 * presentation waits. Zero is a valid interval on a coarse timer. */
static inline void play_frame_record(PlayFrameStats *stats,double elapsed,FILE *log) {
  if (!log || !isfinite(elapsed) || elapsed<0) return;
  stats->ms[stats->count++]=elapsed*1000;
  if (stats->count<sizeof stats->ms/sizeof stats->ms[0]) return;
  qsort(stats->ms,stats->count,sizeof stats->ms[0],play_frame_compare);
  double sum=0;
  for (size_t i=0;i<stats->count;++i) sum+=stats->ms[i];
  fprintf(log,"frame_window frames=%zu fps=%.2f mean_ms=%.3f p95_ms=%.3f max_ms=%.3f",
      stats->count,sum>0?1000*stats->count/sum:0,sum/stats->count,
      stats->ms[(stats->count*95+99)/100-1],stats->ms[stats->count-1]);
#ifdef __linux__
  struct rusage usage;
  if (!getrusage(RUSAGE_SELF,&usage)) fprintf(log," peak_rss_kib=%ld",usage.ru_maxrss);
#endif
  fputc('\n',log);
  stats->count=0;
}
#endif
