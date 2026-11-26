/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
***************************************************************************************/

#include <ftrace.h>

#ifdef CONFIG_FTRACE
#include <elf.h>
#include <errno.h>

typedef struct {
  vaddr_t start;
  uint64_t size;
  char *name;
  char *elf_name;
} FtraceSymbol;

typedef struct {
  const FtraceSymbol *symbol;
  vaddr_t target;
  vaddr_t return_addr;
} FtraceFrame;

static FtraceSymbol *symbols = NULL;
static size_t nr_symbols = 0;
static size_t symbol_capacity = 0;
static FtraceFrame *call_stack = NULL;
static size_t call_depth = 0;
static size_t stack_capacity = 0;
static bool ftrace_ready = false;
static bool cleanup_registered = false;

static void ftrace_cleanup() {
  for (size_t i = 0; i < nr_symbols; i++) {
    free(symbols[i].name);
    free(symbols[i].elf_name);
  }
  free(symbols);
  free(call_stack);
  symbols = NULL;
  call_stack = NULL;
  nr_symbols = 0;
  symbol_capacity = 0;
  call_depth = 0;
  stack_capacity = 0;
  ftrace_ready = false;
}

static void discard_symbols_from(size_t first) {
  for (size_t i = first; i < nr_symbols; i++) {
    free(symbols[i].name);
    free(symbols[i].elf_name);
  }
  nr_symbols = first;
}

static bool file_range_valid(uint64_t offset, uint64_t length, size_t file_size) {
  return offset <= file_size && length <= file_size - (size_t)offset;
}

static bool table_range_valid(uint64_t offset, uint64_t count,
    uint64_t entry_size, size_t file_size) {
  return entry_size != 0 && count <= UINT64_MAX / entry_size &&
      file_range_valid(offset, count * entry_size, file_size);
}

static const char *path_basename(const char *path) {
  const char *slash = strrchr(path, '/');
  return slash == NULL ? path : slash + 1;
}

static bool add_symbol(uint64_t value, uint64_t size,
    const char *name, size_t name_len, const char *elf_file) {
  vaddr_t start = (vaddr_t)value;
  if ((uint64_t)start != value) {
    return true;
  }

  for (size_t i = 0; i < nr_symbols; i++) {
    if (symbols[i].start == start && strlen(symbols[i].name) == name_len &&
        memcmp(symbols[i].name, name, name_len) == 0 &&
        strcmp(symbols[i].elf_name, path_basename(elf_file)) == 0) {
      return true;
    }
  }

  if (nr_symbols == symbol_capacity) {
    size_t new_capacity = symbol_capacity == 0 ? 64 : symbol_capacity * 2;
    if (new_capacity < symbol_capacity ||
        new_capacity > SIZE_MAX / sizeof(FtraceSymbol)) {
      return false;
    }
    FtraceSymbol *new_symbols = realloc(symbols,
        new_capacity * sizeof(FtraceSymbol));
    if (new_symbols == NULL) {
      return false;
    }
    symbols = new_symbols;
    symbol_capacity = new_capacity;
  }

  char *name_copy = malloc(name_len + 1);
  if (name_copy == NULL) {
    return false;
  }
  memcpy(name_copy, name, name_len);
  name_copy[name_len] = '\0';
  const char *base_name = path_basename(elf_file);
  char *elf_name_copy = strdup(base_name);
  if (elf_name_copy == NULL) {
    free(name_copy);
    return false;
  }
  symbols[nr_symbols++] = (FtraceSymbol) {
    .start = start,
    .size = size,
    .name = name_copy,
    .elf_name = elf_name_copy,
  };
  return true;
}

static int compare_symbols(const void *lhs, const void *rhs) {
  const FtraceSymbol *a = lhs;
  const FtraceSymbol *b = rhs;
  if (a->start < b->start) return -1;
  if (a->start > b->start) return 1;
  if (a->size < b->size) return -1;
  if (a->size > b->size) return 1;
  int by_elf = strcmp(a->elf_name, b->elf_name);
  return by_elf != 0 ? by_elf : strcmp(a->name, b->name);
}

static bool parse_elf32(const uint8_t *file, size_t file_size,
    const char *elf_file) {
  if (file_size < sizeof(Elf32_Ehdr)) {
    Log("Ftrace: ELF32 header is truncated");
    return false;
  }

  Elf32_Ehdr ehdr;
  memcpy(&ehdr, file, sizeof(ehdr));
  if (ehdr.e_ehsize != sizeof(Elf32_Ehdr) ||
      ehdr.e_shentsize != sizeof(Elf32_Shdr) || ehdr.e_shnum == 0) {
    Log("Ftrace: unsupported or malformed ELF32 section header table");
    return false;
  }
  if (!table_range_valid(ehdr.e_shoff, ehdr.e_shnum,
        ehdr.e_shentsize, file_size)) {
    Log("Ftrace: ELF32 section header table is out of file bounds");
    return false;
  }

  bool found_symtab = false;
  for (size_t i = 0; i < ehdr.e_shnum; i++) {
    Elf32_Shdr symtab;
    memcpy(&symtab, file + ehdr.e_shoff + i * ehdr.e_shentsize,
        sizeof(symtab));
    if (symtab.sh_type != SHT_SYMTAB) {
      continue;
    }
    found_symtab = true;
    if (symtab.sh_entsize != sizeof(Elf32_Sym) ||
        symtab.sh_size % symtab.sh_entsize != 0 ||
        !file_range_valid(symtab.sh_offset, symtab.sh_size, file_size) ||
        symtab.sh_link >= ehdr.e_shnum) {
      Log("Ftrace: malformed ELF32 symbol table");
      return false;
    }

    Elf32_Shdr strtab;
    memcpy(&strtab, file + ehdr.e_shoff +
        (size_t)symtab.sh_link * ehdr.e_shentsize, sizeof(strtab));
    if (strtab.sh_type != SHT_STRTAB ||
        !file_range_valid(strtab.sh_offset, strtab.sh_size, file_size)) {
      Log("Ftrace: malformed ELF32 string table linked by symbol table");
      return false;
    }

    size_t count = symtab.sh_size / symtab.sh_entsize;
    for (size_t j = 0; j < count; j++) {
      Elf32_Sym sym;
      memcpy(&sym, file + symtab.sh_offset + j * symtab.sh_entsize,
          sizeof(sym));
      if (ELF32_ST_TYPE(sym.st_info) != STT_FUNC ||
          sym.st_shndx == SHN_UNDEF || sym.st_name >= strtab.sh_size) {
        continue;
      }

      const char *name = (const char *)file + strtab.sh_offset + sym.st_name;
      const char *end = memchr(name, '\0', strtab.sh_size - sym.st_name);
      if (end == NULL) {
        Log("Ftrace: unterminated function name in ELF32 string table");
        return false;
      }
      size_t name_len = end - name;
      if (name_len != 0 && !add_symbol(sym.st_value, sym.st_size,
            name, name_len, elf_file)) {
        Log("Ftrace: out of memory while loading ELF32 symbols");
        return false;
      }
    }
  }

  if (!found_symtab) {
    Log("Ftrace: ELF32 file has no static symbol table");
    return false;
  }
  return true;
}

static bool parse_elf64(const uint8_t *file, size_t file_size,
    const char *elf_file) {
  if (file_size < sizeof(Elf64_Ehdr)) {
    Log("Ftrace: ELF64 header is truncated");
    return false;
  }

  Elf64_Ehdr ehdr;
  memcpy(&ehdr, file, sizeof(ehdr));
  if (ehdr.e_ehsize != sizeof(Elf64_Ehdr) ||
      ehdr.e_shentsize != sizeof(Elf64_Shdr) || ehdr.e_shnum == 0) {
    Log("Ftrace: unsupported or malformed ELF64 section header table");
    return false;
  }
  if (!table_range_valid(ehdr.e_shoff, ehdr.e_shnum,
        ehdr.e_shentsize, file_size)) {
    Log("Ftrace: ELF64 section header table is out of file bounds");
    return false;
  }

  bool found_symtab = false;
  for (size_t i = 0; i < ehdr.e_shnum; i++) {
    Elf64_Shdr symtab;
    memcpy(&symtab, file + ehdr.e_shoff + i * ehdr.e_shentsize,
        sizeof(symtab));
    if (symtab.sh_type != SHT_SYMTAB) {
      continue;
    }
    found_symtab = true;
    if (symtab.sh_entsize != sizeof(Elf64_Sym) ||
        symtab.sh_size % symtab.sh_entsize != 0 ||
        !file_range_valid(symtab.sh_offset, symtab.sh_size, file_size) ||
        symtab.sh_link >= ehdr.e_shnum) {
      Log("Ftrace: malformed ELF64 symbol table");
      return false;
    }

    Elf64_Shdr strtab;
    memcpy(&strtab, file + ehdr.e_shoff +
        (size_t)symtab.sh_link * ehdr.e_shentsize, sizeof(strtab));
    if (strtab.sh_type != SHT_STRTAB ||
        !file_range_valid(strtab.sh_offset, strtab.sh_size, file_size)) {
      Log("Ftrace: malformed ELF64 string table linked by symbol table");
      return false;
    }

    size_t count = symtab.sh_size / symtab.sh_entsize;
    for (size_t j = 0; j < count; j++) {
      Elf64_Sym sym;
      memcpy(&sym, file + symtab.sh_offset + j * symtab.sh_entsize,
          sizeof(sym));
      if (ELF64_ST_TYPE(sym.st_info) != STT_FUNC ||
          sym.st_shndx == SHN_UNDEF || sym.st_name >= strtab.sh_size) {
        continue;
      }

      const char *name = (const char *)file + strtab.sh_offset + sym.st_name;
      const char *end = memchr(name, '\0', strtab.sh_size - sym.st_name);
      if (end == NULL) {
        Log("Ftrace: unterminated function name in ELF64 string table");
        return false;
      }
      size_t name_len = end - name;
      if (name_len != 0 && !add_symbol(sym.st_value, sym.st_size,
            name, name_len, elf_file)) {
        Log("Ftrace: out of memory while loading ELF64 symbols");
        return false;
      }
    }
  }

  if (!found_symtab) {
    Log("Ftrace: ELF64 file has no static symbol table");
    return false;
  }
  return true;
}

static const FtraceSymbol *find_function(vaddr_t addr) {
  const FtraceSymbol *best = NULL;
  bool ambiguous = false;
  for (size_t i = 0; i < nr_symbols; i++) {
    const FtraceSymbol *symbol = &symbols[i];
    bool matches = symbol->start == addr ||
        (symbol->size != 0 && addr >= symbol->start &&
        (uint64_t)(addr - symbol->start) < symbol->size);
    if (!matches) continue;

    bool better = best == NULL || symbol->start > best->start ||
        (symbol->start == best->start && symbol->size != 0 &&
        (best->size == 0 || symbol->size < best->size));
    if (better) {
      best = symbol;
      ambiguous = false;
    }
    else if (best != NULL && symbol->start == best->start &&
        symbol->size == best->size &&
        (strcmp(symbol->elf_name, best->elf_name) != 0 ||
        strcmp(symbol->name, best->name) != 0)) {
      ambiguous = true;
    }
  }
  return ambiguous ? NULL : best;
}

static bool push_frame(const FtraceSymbol *symbol, vaddr_t target,
    vaddr_t return_addr) {
  if (call_depth == stack_capacity) {
    size_t new_capacity = stack_capacity == 0 ? 64 : stack_capacity * 2;
    if (new_capacity < stack_capacity ||
        new_capacity > SIZE_MAX / sizeof(FtraceFrame)) {
      return false;
    }
    FtraceFrame *new_stack = realloc(call_stack,
        new_capacity * sizeof(FtraceFrame));
    if (new_stack == NULL) {
      return false;
    }
    call_stack = new_stack;
    stack_capacity = new_capacity;
  }
  call_stack[call_depth++] = (FtraceFrame) {
    .symbol = symbol,
    .target = target,
    .return_addr = return_addr,
  };
  return true;
}

static int indentation(size_t depth) {
  return depth > 32 ? 64 : (int)(depth * 2);
}

static bool load_ftrace_elf(const char *elf_file) {
  size_t first_symbol = nr_symbols;
  FILE *fp = fopen(elf_file, "rb");
  if (fp == NULL) {
    Log("Ftrace: cannot open ELF file '%s': %s", elf_file, strerror(errno));
    return false;
  }
  if (fseek(fp, 0, SEEK_END) != 0) {
    Log("Ftrace: cannot seek ELF file '%s'", elf_file);
    fclose(fp);
    return false;
  }
  long file_length = ftell(fp);
  if (file_length < 0 || (uintmax_t)file_length > SIZE_MAX ||
      fseek(fp, 0, SEEK_SET) != 0) {
    Log("Ftrace: cannot determine ELF file size for '%s'", elf_file);
    fclose(fp);
    return false;
  }

  size_t file_size = (size_t)file_length;
  uint8_t *file = malloc(file_size == 0 ? 1 : file_size);
  if (file == NULL || (file_size != 0 &&
        fread(file, 1, file_size, fp) != file_size)) {
    Log("Ftrace: cannot read ELF file '%s'", elf_file);
    free(file);
    fclose(fp);
    return false;
  }
  fclose(fp);

  bool valid = file_size >= EI_NIDENT &&
      memcmp(file, ELFMAG, SELFMAG) == 0 &&
      file[EI_DATA] == ELFDATA2LSB && file[EI_VERSION] == EV_CURRENT;
  int expected_class = MUXDEF(CONFIG_ISA64, ELFCLASS64, ELFCLASS32);
  if (!valid || file[EI_CLASS] != expected_class) {
    Log("Ftrace: '%s' is not a compatible little-endian ELF%d file",
        elf_file, expected_class == ELFCLASS64 ? 64 : 32);
    free(file);
    return false;
  }

  uint16_t type;
  uint16_t machine;
  uint32_t version;
  if (expected_class == ELFCLASS32) {
    Elf32_Ehdr ehdr;
    if (file_size < sizeof(ehdr)) {
      Log("Ftrace: ELF32 header is truncated in '%s'", elf_file);
      free(file);
      return false;
    }
    memcpy(&ehdr, file, sizeof(ehdr));
    type = ehdr.e_type;
    machine = ehdr.e_machine;
    version = ehdr.e_version;
  }
  else {
    Elf64_Ehdr ehdr;
    if (file_size < sizeof(ehdr)) {
      Log("Ftrace: ELF64 header is truncated in '%s'", elf_file);
      free(file);
      return false;
    }
    memcpy(&ehdr, file, sizeof(ehdr));
    type = ehdr.e_type;
    machine = ehdr.e_machine;
    version = ehdr.e_version;
  }
  if (type != ET_EXEC || machine != EM_RISCV || version != EV_CURRENT) {
    Log("Ftrace: '%s' has incompatible ELF type, machine, or version", elf_file);
    free(file);
    return false;
  }

  bool parsed = expected_class == ELFCLASS32 ?
      parse_elf32(file, file_size, elf_file) :
      parse_elf64(file, file_size, elf_file);
  free(file);
  if (!parsed || nr_symbols == first_symbol) {
    if (parsed) {
      Log("Ftrace: ELF file '%s' contains no defined function symbols", elf_file);
    }
    discard_symbols_from(first_symbol);
    return false;
  }

  Log("Ftrace: loaded %zu function symbols from %s",
      nr_symbols - first_symbol, elf_file);
  return true;
}

bool init_ftrace(const char *const *elf_files, size_t nr_elf_files) {
  if (!cleanup_registered) {
    atexit(ftrace_cleanup);
    cleanup_registered = true;
  }
  ftrace_cleanup();

  if (nr_elf_files == 0) {
    Log("Ftrace: enabled but no ELF file was provided; use --elf=FILE");
    return false;
  }
  for (size_t i = 0; i < nr_elf_files; i++) {
    if (elf_files[i] == NULL || !load_ftrace_elf(elf_files[i])) {
      ftrace_cleanup();
      return false;
    }
  }

  qsort(symbols, nr_symbols, sizeof(FtraceSymbol), compare_symbols);
  ftrace_ready = true;
  Log("Ftrace: ready with %zu symbols from %zu ELF files",
      nr_symbols, nr_elf_files);
  return true;
}

void ftrace_step(vaddr_t pc, vaddr_t snpc, vaddr_t dnpc, uint32_t inst) {
  if (!ftrace_ready) {
    return;
  }

  uint32_t opcode = inst & 0x7f;
  uint32_t rd = (inst >> 7) & 0x1f;
  uint32_t funct3 = (inst >> 12) & 0x7;
  uint32_t rs1 = (inst >> 15) & 0x1f;
  uint32_t imm12 = inst >> 20;
  bool is_jal = opcode == 0x6f;
  bool is_jalr = opcode == 0x67 && funct3 == 0;
  bool rd_is_link = rd == 1 || rd == 5;
  bool rs1_is_link = rs1 == 1 || rs1 == 5;

  if (is_jalr && rd == 0 && rs1_is_link && imm12 == 0) {
    const FtraceSymbol *symbol = find_function(pc);
    size_t frame = call_depth;
    for (size_t i = call_depth; i > 0; i--) {
      if (call_stack[i - 1].return_addr == dnpc) {
        frame = i - 1;
        break;
      }
    }
    if (frame < call_depth) {
      symbol = call_stack[frame].symbol;
      call_depth = frame;
    }
    else if (call_depth > 0) {
      symbol = call_stack[call_depth - 1].symbol;
      call_depth--;
    }
    log_write("[FTRACE] " FMT_WORD ": %*sret  [%s:%s] -> " FMT_WORD "\n",
        pc, indentation(call_depth), "",
        symbol == NULL ? "?" : symbol->elf_name,
        symbol == NULL ? "<unknown>" : symbol->name, dnpc);
    return;
  }

  if ((is_jal || is_jalr) && rd_is_link) {
    const FtraceSymbol *symbol = find_function(dnpc);
    log_write("[FTRACE] " FMT_WORD ": %*scall [%s:%s@" FMT_WORD "]\n",
        pc, indentation(call_depth), "",
        symbol == NULL ? "?" : symbol->elf_name,
        symbol == NULL ? "<unknown>" : symbol->name, dnpc);
    if (!push_frame(symbol, dnpc, snpc)) {
      Log("Ftrace: call stack allocation failed; tracing disabled");
      ftrace_ready = false;
    }
  }
}
#endif
