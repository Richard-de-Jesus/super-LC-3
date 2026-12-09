// boring but necessary stuff
struct termios original_tio;

typedef unsigned long long u64;
// bencchmark information, data is meansured in words (16 bits)
typedef struct BenchInfo {
  u64 loaded_data, loaded_code, stored_data;
  u64 opcodes_executed;
} BenchInfo;

BenchInfo bench;

void disable_input_buffering() {
  tcgetattr(STDIN_FILENO, &original_tio);
  struct termios new_tio = original_tio;
  new_tio.c_lflag &= ~ICANON & ~ECHO;
  tcsetattr(STDIN_FILENO, TCSANOW, &new_tio);
}

void restore_input_buffering() {
  tcsetattr(STDIN_FILENO, TCSANOW, &original_tio);
}

u16 check_key() {
  fd_set readfds;
  FD_ZERO(&readfds);
  FD_SET(STDIN_FILENO, &readfds);

  struct timeval timeout = {.tv_sec = 0, .tv_usec = 0};
  return select(1, &readfds, NULL, NULL, &timeout) != 0;
}
void handle_interrupt(int signal) {
  restore_input_buffering();
  printf("\n");
  exit(-2);
}
u16 sign_extend(u16 x, int bit_count) {
  if ((x >> (bit_count - 1)) & 1) {
    x |= (0xFFFF << bit_count);
  }
  return x;
}
u16 swap16(u16 x) { return (x << 8) | (x >> 8); }

void update_flags(u16 r) {
  if (reg[r] == 0) {
    reg[R_COND] = FL_ZRO;
  } else if (reg[r] >> 15) // a 1 in the left-most bit indicates negative
  {
    reg[R_COND] = FL_NEG;
  } else {
    reg[R_COND] = FL_POS;
  }
}
void read_image_file(FILE *file) {
  // the origin tells us where in memory to place the image
  u16 origin;
  fread(&origin, sizeof(origin), 1, file);
  origin = swap16(origin);

  // we know the maximum file size so we only need one fread
  u16 max_read = MEMORY_MAX - origin;
  u16 *p = memory + origin;
  size_t read = fread(p, sizeof(u16), max_read, file);

  // swap to little endian
  while (read-- > 0) {
    *p = swap16(*p);
    ++p;
  }
}
int read_image(const char *image_path) {
  FILE *file = fopen(image_path, "rb");
  if (!file) {
    return 0;
  };
  read_image_file(file);
  fclose(file);
  return 1;
}
void mem_write(u16 address, u16 val) { memory[address] = val; bench.stored_data++; }

u16 mem_read(u16 address) {
  if (address == MR_KBSR) {
    if (check_key()) {
      memory[MR_KBSR] = (1 << 15);
      memory[MR_KBDR] = getchar();
    } else {
      memory[MR_KBSR] = 0;
    }
  }
  bench.loaded_data++;
  return memory[address];
}
