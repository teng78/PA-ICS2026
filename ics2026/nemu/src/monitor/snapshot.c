#include <snapshot.h>
#include <isa.h>
#include <cpu/cpu.h>
#include <cpu/difftest.h>
#include <memory/paddr.h>

typedef struct {
  char magic[8];
  uint32_t version;
  uint32_t cpu_size;
  uint64_t mbase;
  uint64_t msize;
  uint64_t checksum;
} SnapshotHeader;

static uint64_t checksum_update(uint64_t hash, const void *data, size_t size) {
  const uint8_t *bytes = data;
  for (size_t i = 0; i < size; i++) {
    hash ^= bytes[i];
    hash *= 1099511628211ull;
  }
  return hash;
}

static uint64_t snapshot_checksum(const CPU_state *state, const void *memory) {
  uint64_t hash = 1469598103934665603ull;
  hash = checksum_update(hash, state, sizeof(*state));
  return checksum_update(hash, memory, CONFIG_MSIZE);
}

bool snapshot_save(const char *path) {
  if (path == NULL || *path == '\0') return false;
  FILE *fp = fopen(path, "wb");
  if (fp == NULL) { perror("save"); return false; }
  void *memory = guest_to_host(CONFIG_MBASE);
  SnapshotHeader header = {
    .magic = {'N', 'E', 'M', 'U', 'R', 'V', '3', '2'},
    .version = 1,
    .cpu_size = sizeof(cpu),
    .mbase = CONFIG_MBASE,
    .msize = CONFIG_MSIZE,
    .checksum = snapshot_checksum(&cpu, memory),
  };
  bool ok = fwrite(&header, sizeof(header), 1, fp) == 1 &&
      fwrite(&cpu, sizeof(cpu), 1, fp) == 1 &&
      fwrite(memory, CONFIG_MSIZE, 1, fp) == 1 && fflush(fp) == 0;
  if (fclose(fp) != 0) ok = false;
  if (!ok) perror("save");
  return ok;
}

bool snapshot_load(const char *path) {
  if (path == NULL || *path == '\0') return false;
  FILE *fp = fopen(path, "rb");
  if (fp == NULL) { perror("load"); return false; }
  SnapshotHeader header;
  CPU_state saved_cpu;
  uint8_t *saved_memory = malloc(CONFIG_MSIZE);
  if (saved_memory == NULL) { fclose(fp); return false; }
  bool ok = fread(&header, sizeof(header), 1, fp) == 1 &&
      memcmp(header.magic, "NEMURV32", 8) == 0 && header.version == 1 &&
      header.cpu_size == sizeof(cpu) && header.mbase == CONFIG_MBASE &&
      header.msize == CONFIG_MSIZE &&
      fread(&saved_cpu, sizeof(saved_cpu), 1, fp) == 1 &&
      fread(saved_memory, CONFIG_MSIZE, 1, fp) == 1 &&
      snapshot_checksum(&saved_cpu, saved_memory) == header.checksum;
  fclose(fp);
  if (ok) {
    bool reattach = difftest_is_enabled();
    if (reattach) difftest_detach();
    cpu = saved_cpu;
    memcpy(guest_to_host(CONFIG_MBASE), saved_memory, CONFIG_MSIZE);
    nemu_state.state = NEMU_STOP;
    if (reattach) difftest_attach();
  }
  else {
    fprintf(stderr, "Invalid or corrupted RV32 NEMU snapshot: %s\n", path);
  }
  free(saved_memory);
  return ok;
}
