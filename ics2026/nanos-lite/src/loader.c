#include <proc.h>
#include <fs.h>
#include <elf.h>
#include <stdint.h>

#ifdef __LP64__
# define Elf_Ehdr Elf64_Ehdr
# define Elf_Phdr Elf64_Phdr
#else
# define Elf_Ehdr Elf32_Ehdr
# define Elf_Phdr Elf32_Phdr
#endif

#if defined(__ISA_RISCV32__)
# define EXPECTED_ELF_MACHINE EM_RISCV
# define EXPECTED_ELF_MACHINE_NAME "RISC-V"
#elif defined(__ISA_AM_NATIVE__) && defined(__x86_64__)
# define EXPECTED_ELF_MACHINE EM_X86_64
# define EXPECTED_ELF_MACHINE_NAME "x86-64"
#else
# error Unsupported ISA for the ELF loader
#endif

static void check_file_range(size_t offset, size_t len, size_t file_size,
    const char *what) {
  if (offset > file_size || len > file_size - offset) {
    panic("ELF %s is outside file: offset=%u, size=%u, file=%u",
        what, (unsigned int)offset, (unsigned int)len,
        (unsigned int)file_size);
  }
}

static uintptr_t loader(PCB *pcb, const char *filename) {
  pcb->max_brk = 0;
  assert(filename != NULL);

  int fd = fs_open(filename, 0, 0);
  const size_t file_size = fs_filesz(fd);
  Elf_Ehdr ehdr;

  check_file_range(0, sizeof(ehdr), file_size, "header");
  if (fs_read(fd, &ehdr, sizeof(ehdr)) != sizeof(ehdr)) {
    panic("Failed to read ELF header from %s", filename);
  }

  if (ehdr.e_ident[EI_MAG0] != ELFMAG0 ||
      ehdr.e_ident[EI_MAG1] != ELFMAG1 ||
      ehdr.e_ident[EI_MAG2] != ELFMAG2 ||
      ehdr.e_ident[EI_MAG3] != ELFMAG3) {
    panic("Invalid ELF magic in %s", filename);
  }
  if (ehdr.e_ident[EI_CLASS] != (sizeof(uintptr_t) == 8 ? ELFCLASS64 : ELFCLASS32)) {
    panic("ELF class does not match loader word size");
  }
  if (ehdr.e_ident[EI_DATA] != ELFDATA2LSB ||
      ehdr.e_ident[EI_VERSION] != EV_CURRENT || ehdr.e_version != EV_CURRENT) {
    panic("Unsupported ELF byte order or version");
  }
  if (ehdr.e_type != ET_EXEC) {
    panic("ELF is not an executable: e_type=%u", (unsigned int)ehdr.e_type);
  }
  if (ehdr.e_machine != EXPECTED_ELF_MACHINE) {
    panic("ELF ISA mismatch: expected %s (e_machine=%u), got %u",
        EXPECTED_ELF_MACHINE_NAME, (unsigned int)EXPECTED_ELF_MACHINE,
        (unsigned int)ehdr.e_machine);
  }
  if (ehdr.e_ehsize != sizeof(Elf_Ehdr) ||
      ehdr.e_phentsize != sizeof(Elf_Phdr) || ehdr.e_phnum == 0) {
    panic("Invalid ELF header or program header size");
  }

  if ((uint64_t)ehdr.e_phoff > SIZE_MAX) {
    panic("ELF program header offset is too large");
  }
  size_t phoff = (size_t)ehdr.e_phoff;
  if (phoff > file_size ||
      ehdr.e_phnum > (file_size - phoff) / sizeof(Elf_Phdr)) {
    panic("ELF program header table is outside ramdisk");
  }
  check_file_range(phoff, (size_t)ehdr.e_phnum * sizeof(Elf_Phdr),
      file_size, "program header table");

  if ((uint64_t)ehdr.e_entry > UINTPTR_MAX) {
    panic("ELF entry does not fit the loader word size");
  }
  uintptr_t entry = (uintptr_t)ehdr.e_entry;
  int load_count = 0;
  bool entry_in_load_segment = false;
  for (size_t i = 0; i < ehdr.e_phnum; i++) {
    Elf_Phdr phdr;
    size_t phdr_offset = phoff + i * sizeof(phdr);
    if (fs_lseek(fd, phdr_offset, SEEK_SET) != phdr_offset ||
        fs_read(fd, &phdr, sizeof(phdr)) != sizeof(phdr)) {
      panic("Failed to read ELF program header %u", (unsigned int)i);
    }
    if (phdr.p_type != PT_LOAD) continue;

    if (phdr.p_memsz < phdr.p_filesz) {
      panic("ELF segment %u has p_memsz < p_filesz", (unsigned int)i);
    }
    if ((uint64_t)phdr.p_offset > SIZE_MAX ||
        (uint64_t)phdr.p_filesz > SIZE_MAX ||
        (uint64_t)phdr.p_memsz > SIZE_MAX ||
        (uint64_t)phdr.p_vaddr > UINTPTR_MAX) {
      panic("ELF segment %u does not fit the loader word size",
          (unsigned int)i);
    }

    size_t offset = (size_t)phdr.p_offset;
    size_t filesz = (size_t)phdr.p_filesz;
    size_t memsz = (size_t)phdr.p_memsz;
    uintptr_t vaddr = (uintptr_t)phdr.p_vaddr;
    check_file_range(offset, filesz, file_size, "load segment");
    if (memsz > UINTPTR_MAX - vaddr) {
      panic("ELF segment %u address range overflows", (unsigned int)i);
    }
    if (entry >= vaddr && entry - vaddr < memsz) {
      entry_in_load_segment = true;
    }

    if (memsz == 0) continue;
    uintptr_t end = vaddr + memsz;
    assert(vaddr >= (uintptr_t)pcb->as.area.start &&
        end <= (uintptr_t)pcb->as.area.end - STACK_SIZE);
    uintptr_t first = ROUNDDOWN(vaddr, PGSIZE);
    size_t pages = (ROUNDUP(end, PGSIZE) - first) / PGSIZE;
    char *physical = new_page(pages);
    memset(physical, 0, pages * PGSIZE);
    for (size_t page = 0; page < pages; page++)
      map(&pcb->as, (void *)(first + page * PGSIZE), physical + page * PGSIZE,
          MMAP_READ | MMAP_WRITE);
    if (fs_lseek(fd, offset, SEEK_SET) != offset ||
        fs_read(fd, physical + (vaddr - first), filesz) != filesz) {
      panic("Failed to load ELF segment %u", (unsigned int)i);
    }
    if (end > pcb->max_brk) pcb->max_brk = end;
    Log("Loaded segment %u: vaddr=0x%x, filesz=%u, memsz=%u",
        (unsigned int)i, (unsigned int)vaddr,
        (unsigned int)filesz, (unsigned int)memsz);
    load_count++;
  }

  if (load_count == 0) {
    panic("ELF contains no loadable segment");
  }
  if (!entry_in_load_segment) {
    panic("ELF entry is outside all loadable segments");
  }
  fs_close(fd);
  return entry;
}

void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = 0x%x", (unsigned int)entry);
  ((void(*)())entry) ();
}

void context_uload(PCB *pcb, const char *filename,
    char *const argv[], char *const envp[]) {
  protect(&pcb->as);
  // Copy arguments before loading: execve's strings may be in the old ELF.
  char path[256];
  assert(filename != NULL && strlen(filename) < sizeof(path));
  strcpy(path, filename);
  size_t argc = 0, envc = 0, strings = 0;
  if (argv) while (argv[argc]) { strings += strlen(argv[argc]) + 1; argc++; }
  if (envp) while (envp[envc]) { strings += strlen(envp[envc]) + 1; envc++; }
  size_t words = argc + envc + 3;
  assert(strings < STACK_SIZE && words * sizeof(uintptr_t) + 16 < STACK_SIZE - strings);
  char *stack = new_page(STACK_SIZE / PGSIZE);
  memset(stack, 0, STACK_SIZE);
  uintptr_t stack_va = (uintptr_t)pcb->as.area.end - STACK_SIZE;
  for (size_t off = 0; off < STACK_SIZE; off += PGSIZE)
    map(&pcb->as, (void *)(stack_va + off), stack + off, MMAP_READ | MMAP_WRITE);
  char *str = stack + STACK_SIZE - strings;
  uintptr_t *args = (uintptr_t *)((uintptr_t)(str - words * sizeof(uintptr_t)) & ~(uintptr_t)15);
  uintptr_t *next = args;
  *next++ = argc;
  for (size_t i = 0; i < argc; i++) {
    *next++ = stack_va + (str - stack);
    size_t n = strlen(argv[i]) + 1;
    memcpy(str, argv[i], n); str += n;
  }
  *next++ = 0;
  for (size_t i = 0; i < envc; i++) {
    *next++ = stack_va + (str - stack);
    size_t n = strlen(envp[i]) + 1;
    memcpy(str, envp[i], n); str += n;
  }
  *next = 0;
  uintptr_t entry = loader(pcb, path);
  pcb->cp = ucontext(&pcb->as, (Area){pcb->stack, pcb + 1}, (void *)entry);
  pcb->cp->GPRx = stack_va + ((char *)args - stack);
}
