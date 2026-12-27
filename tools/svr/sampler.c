// sampler PID SECONDS OUT: 1 kHz user-mode samples of every thread of PID: "ms tid ip" a line, and OUT.maps, OUT.threads.
#define _GNU_SOURCE
#include <dirent.h>
#include <linux/perf_event.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include <stdint.h>
#define MAXT 256
#define PAGES 64
int main(int c, char** v) {
  if (c < 4) return 2;
  char p[256], cmd[512]; int n = 0, fds[MAXT]; char* maps[MAXT];
  snprintf(cmd, sizeof cmd, "cp -f --no-preserve=mode /proc/%s/maps %s.maps; grep -H . /proc/%s/task/*/comm > %s.threads", v[1], v[3], v[1], v[3]);
  if (system(cmd)) return 3;
  snprintf(p, sizeof p, "/proc/%s/task", v[1]);
  DIR* d = opendir(p); struct dirent* e; if (!d) return 1;
  while ((e = readdir(d)) && n < MAXT) {
    if (e->d_name[0] == '.') continue;
    struct perf_event_attr a; memset(&a, 0, sizeof a);
    a.size = sizeof a; a.type = PERF_TYPE_SOFTWARE; a.config = PERF_COUNT_SW_TASK_CLOCK; a.sample_period = 1000000;
    a.sample_type = PERF_SAMPLE_IP | PERF_SAMPLE_TID | PERF_SAMPLE_TIME; a.exclude_kernel = 1; a.exclude_hv = 1;
    int fd = syscall(SYS_perf_event_open, &a, atoi(e->d_name), -1, -1, 0);
    if (fd < 0) { perror("open"); continue; }
    char* m = mmap(0, (1 + PAGES) * 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (m == MAP_FAILED) { perror("mmap"); close(fd); continue; }
    fds[n] = fd; maps[n++] = m;
  }
  FILE* f = fopen(v[3], "w"); uint64_t t0 = 0; int loops = atoi(v[2]) * 50;
  while (loops--) {
    usleep(20000);
    for (int i = 0; i < n; ++i) {
      struct perf_event_mmap_page* h = (void*)maps[i]; char* data = maps[i] + 4096; uint64_t size = PAGES * 4096;
      uint64_t head = __atomic_load_n(&h->data_head, __ATOMIC_ACQUIRE), tail = h->data_tail;
      while (tail < head) {
        char b[256]; struct perf_event_header hd;
        for (unsigned k = 0; k < sizeof hd; ++k) ((char*)&hd)[k] = data[(tail + k) % size];
        for (unsigned k = 0; k < hd.size && k < sizeof b; ++k) b[k] = data[(tail + k) % size];
        if (hd.type == PERF_RECORD_SAMPLE) {
          uint64_t ip = *(uint64_t*)(b + 8), t = *(uint64_t*)(b + 24); uint32_t tid = *(uint32_t*)(b + 20);
          if (!t0) t0 = t;
          fprintf(f, "%lld %u %llx\n", ((long long)t - (long long)t0) / 1000000, tid, (unsigned long long)ip);
        }
        tail += hd.size;
      }
      __atomic_store_n(&h->data_tail, tail, __ATOMIC_RELEASE);
    }
  }
  fclose(f); printf("%d threads\n", n); return 0;
}
