#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>

#define SIZE_PROG (8*256)
#define ADD 0x0680
#define SUB 0x2e80
#define MOV_RDI 0xbf48
#define MOV_RAX 0xb848
#define MOV_ 0x8348
#define _L 0xc6
#define _R 0xee
#define JMP 0xe9
#define SYSCALL 0x050f

static uint8_t prog[SIZE_PROG] = { [0 ... SIZE_PROG - 1] = 0xc3 };

static uint8_t mem[3000] = {0};

static uint8_t* loop_table_fw[64] = {0};
static uint8_t* loop_table_bk[64] = {0};

static inline
void compile(const char* restrict source) {
  uint8_t *prog_ptr = prog
        , **loop_ptr_fw = loop_table_fw
        , **loop_ptr_bk = loop_table_bk
        , arg;
  for (char l; (l = *(source++));) {
    switch (l) {
      case '.':
      case ',':
        *(uint16_t*)prog_ptr = MOV_RDI;
        prog_ptr += 2;
        *(uint64_t*)prog_ptr = (uint64_t) ('.' == l);
        prog_ptr += 8;
        *(uint16_t*)prog_ptr = MOV_RAX;
        prog_ptr += 2;
        *(uint64_t*)prog_ptr = (uint64_t) ('.' == l);
        prog_ptr += 8;
        *(uint16_t*)prog_ptr = SYSCALL;
        prog_ptr += 2;
        continue;
      case '[':
        *(uint32_t*)prog_ptr = 0x0f003e80;
        prog_ptr += 4;
        *(prog_ptr++) = 0x84;
        *(loop_ptr_bk++) = prog_ptr;
        prog_ptr += 4;
        *(loop_ptr_fw++) = prog_ptr;
        continue;
      case ']':
        *(uint32_t*)prog_ptr = 0x0f003e80;
        prog_ptr += 4;
        *(prog_ptr++) = 0x85;
        *(uint32_t*) prog_ptr = (uint32_t) (*--loop_ptr_fw - prog_ptr) - 4;
        prog_ptr += 4;
        ((uint32_t**) loop_ptr_bk)[-1][0] = (uint32_t) (prog_ptr - loop_ptr_bk[-1]) - 4;
        --loop_ptr_bk;
        continue;
      case '+':
        *(uint16_t*)prog_ptr = ADD;
        prog_ptr += 2;
        break;
      case '-':
        *(uint16_t*)prog_ptr = SUB;
        prog_ptr += 2;
        break;
      case '<':
      case '>':
        *(uint16_t*)prog_ptr = MOV_;
        prog_ptr += 2;
        *(prog_ptr++) = _R + 20*('<' - l);
        break;
      default:
        continue;
    }
    for (arg = 1; l == *source; ++source)
      ++arg;
    *(prog_ptr++) = (l >= '<')? 8*arg : arg;
  } 
}

int main(int argc, char *argv[]) {
  if (argc != 2)
    return 1;

  compile(argv[1]);

  const uintptr_t page_start = (uintptr_t)prog & ~(uintptr_t)(4095);
  const size_t page_offset   = (uintptr_t)prog - page_start;
  const size_t page_len      = (page_offset + sizeof(prog) + 4095) & ~(size_t)4095;

  if (mprotect((void*)page_start, page_len, PROT_READ | PROT_WRITE | PROT_EXEC) == -1) {
    perror("mprotect");
    return 1;
  }

  asm volatile (
    "mov %[mem_addr], %%rsi\n\t" "mov $1, %%rdx\n\t" : : [mem_addr] "r" (&mem) : "rsi", "rdx"
  );

 ((void(*)(void)) prog)();

  return 0;
}
